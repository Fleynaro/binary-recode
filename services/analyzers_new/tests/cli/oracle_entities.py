"""Export complete selected entity inventories before and after instrumented Ghidra analysis.

Launch only with scripts/run_ghidra_python.bat. The selected Ghidra installation
must contain the verified instrumented JARs. This oracle never feeds discovered
entities into the native implementation; JSONL artifacts are comparison inputs.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile
import time
import traceback


def start_memory_diagnostics(output: Path) -> None:
    """Capture retained Java classes before analysis and after a bounded diagnostic interval.

    @param output Fresh task-owned oracle artifact directory; only class counts and JFR metadata are written.
    This diagnostic profile forces two full-GC histograms and therefore must not be used as process-parity evidence.
    """
    import subprocess
    import threading
    from java.lang import System

    jcmd = Path(str(System.getProperty("java.home"))) / "bin" / ("jcmd.exe" if os.name == "nt" else "jcmd")
    if not jcmd.is_file():
        raise RuntimeError("JVM memory diagnosis requires the selected JDK's jcmd executable.")

    def capture(label: str) -> None:
        """Record one live-class histogram without retaining Java objects in Python.

        @param label Fixed snapshot category used only for a task-owned diagnostic filename.
        """
        with (output / f"{label}-classes.log").open("w", encoding="utf-8") as log:
            result = subprocess.run([str(jcmd), str(os.getpid()), "GC.class_histogram"],
                                    stdout=log, stderr=subprocess.STDOUT, timeout=60, check=False)
        if result.returncode:
            raise RuntimeError(f"JVM class histogram failed: {label}; inspect its diagnostic log.")

    capture("analysis-start")

    def delayed_capture() -> None:
        """Take one scheduled allocation-retention snapshot and flush the bounded JFR recording."""
        try:
            threading.Event().wait(180)
            capture("analysis-180s")
            with (output / "jfr-dump.log").open("w", encoding="utf-8") as log:
                subprocess.run([str(jcmd), str(os.getpid()), "JFR.dump", f"filename={output / 'oracle-memory.jfr'}"],
                               stdout=log, stderr=subprocess.STDOUT, timeout=60, check=True)
        except Exception as error:
            (output / "memory-diagnostic-error.txt").write_text(str(error) + "\n", encoding="utf-8")

    threading.Thread(target=delayed_capture, name="oracle-memory-diagnostic", daemon=True).start()


# Exact Java names: the x86 subclass supplies the requested Constant Propagation analysis.
ANALYZERS = (
    "Disassemble Entry Points", "Subroutine References", "Function Start Search",
    "Create Address Tables", "Reference", "Data Reference", "x86 Constant Reference Analyzer",
    "ASCII Strings", "Call-Fixup Installer", "Shared Return Calls",
)


def address(value: object) -> str | None:
    """Preserve space identity and every offset bit, including signed stack offsets.

    @param value Ghidra Address or Java null.
    @return space-qualified 64-bit hexadecimal address, or null without a sentinel collision.
    """
    if value is None:
        return None
    return f"{value.getAddressSpace().getName()}:{int(value.getOffset()) & ((1 << 64) - 1):016x}"


def ranges(value: object) -> list[list[str]]:
    """Retain complete ordered inclusive ranges rather than a min/max envelope.

    @param value Ghidra AddressSetView, including discontiguous function bodies.
    @return every inclusive range in the original forward address ordering.
    """
    return [[address(item.getMinAddress()), address(item.getMaxAddress())] for item in value.getAddressRanges()]


def emit(path: Path, rows: object) -> dict:
    """Stream every entity to JSONL without retaining a whole GTA V inventory in Python.

    @param path unique build-tree artifact file for one category and phase.
    @param rows iterator of complete category records; exceptions fail the export.
    @return exact record count and full-file SHA-256 for provenance/integrity checks.
    """
    count = 0
    digest = hashlib.sha256()
    with path.open("wb") as stream:
        for row in rows:
            encoded = (json.dumps(row, sort_keys=True, ensure_ascii=True, separators=(",", ":")) + "\n").encode("utf-8")
            stream.write(encoded)
            digest.update(encoded)
            count += 1
    return {"count": count, "sha256": digest.hexdigest(), "file": path.name}


def functions(program: object) -> object:
    """Export every local and external function with full body and flow-repair attributes.

    @param program imported or fully analyzed Ghidra Program.
    @return records retaining exact entries, bodies, names, sources, fixups and thunk targets.
    """
    manager = program.getFunctionManager()
    for iterator in (manager.getFunctions(True), manager.getExternalFunctions()):
        for function in iterator:
            target = function.getThunkedFunction(False) if function.isThunk() else None
            yield {"entry": address(function.getEntryPoint()), "body": ranges(function.getBody()),
                   "name": str(function.getName()), "path": [str(part) for part in function.getSymbol().getPath()],
                   "source": str(function.getSymbol().getSource()), "external": bool(function.isExternal()),
                   "no_return": bool(function.hasNoReturn()), "inline": bool(function.isInline()),
                   "call_fixup": None if function.getCallFixup() is None else str(function.getCallFixup()),
                   "calling_convention": None if function.getCallingConventionName() is None else str(function.getCallingConventionName()),
                   "signature": str(function.getSignature()),
                   "thunk_target": None if target is None else address(target.getEntryPoint())}


def instructions(program: object) -> object:
    """Export the entire Listing instruction inventory with flow overrides and original bytes.

    @param program Program whose disassembled instruction boundaries are observed.
    @return exact instruction starts, parsed/effective lengths, bytes and outgoing flow targets.
    """
    for instruction in program.getListing().getInstructions(True):
        yield {"address": address(instruction.getMinAddress()), "length": int(instruction.getLength()),
               "parsed_length": int(instruction.getParsedLength()),
               "bytes": bytes(instruction.getBytes()).hex(), "flow_type": str(instruction.getFlowType().getName()),
               "override": str(instruction.getFlowOverride()), "fallthrough": address(instruction.getFallThrough()),
               "default_fallthrough": address(instruction.getDefaultFallThrough()),
               "flows": [address(item) for item in instruction.getFlows()]}


def references(program: object) -> object:
    """Export all source-indexed references with operand, type, provenance and association identity.

    @param program Program owning the reference and symbol managers.
    @return complete reference records, including offset/shifted and non-memory destinations.
    """
    manager = program.getReferenceManager()
    symbols = program.getSymbolTable()
    # The global start iterator covers source spaces in address order, including non-memory entries.
    for source in manager.getReferenceSourceIterator(program.getAddressFactory().getAddressSet(), True):
        for reference in manager.getReferencesFrom(source):
            associated = symbols.getSymbol(reference)
            record = {"from": address(reference.getFromAddress()), "to": address(reference.getToAddress()),
                      "operand": int(reference.getOperandIndex()), "type": int(reference.getReferenceType().getValue()),
                      "source": str(reference.getSource()), "primary": bool(reference.isPrimary()),
                      "symbol_path": None if associated is None else [str(part) for part in associated.getPath()]}
            if reference.isOffsetReference():
                # The stored base and displacement distinguish a real offset reference from a plain edge.
                record.update(base=address(reference.getBaseAddress()), offset=int(reference.getOffset()))
            if reference.isShiftedReference():
                record.update(shift=int(reference.getShift()), value=int(reference.getValue()))
            yield record


def data_units(program: object) -> object:
    """Export every defined top-level data unit; strings retain their decoded Unicode value.

    @param program Program whose Listing supplies defined data in address order.
    @return exact ranges, data-type paths and complete string values without preview truncation.
    """
    from ghidra.program.model.data import StringDataInstance

    for data in program.getListing().getDefinedData(True):
        value = None
        if data.hasStringValue():
            instance = StringDataInstance.getStringDataInstance(data)
            value = None if instance.getStringValue() is None else str(instance.getStringValue())
        yield {"address": address(data.getMinAddress()), "end": address(data.getMaxAddress()),
               "length": int(data.getLength()), "datatype": str(data.getDataType().getPathName()),
               "string": bool(data.hasStringValue()), "string_value": value}


def symbols(program: object) -> object:
    """Export static and dynamic symbols without unstable database record IDs.

    @param program Program whose symbol namespace and provenance are observed.
    @return symbol identity, exact namespace path, category, source and primary/entry flags.
    """
    for symbol in program.getSymbolTable().getAllSymbols(True):
        yield {"address": address(symbol.getAddress()), "path": [str(part) for part in symbol.getPath()],
               "type": str(symbol.getSymbolType()), "source": str(symbol.getSource()),
               "primary": bool(symbol.isPrimary()), "external_entry": bool(symbol.isExternalEntryPoint()),
               "dynamic": bool(symbol.isDynamic())}


def contexts(program: object) -> object:
    """Export every explicit register-value range, retaining value masks in the original encoding.

    @param program Program whose context controls disassembly and constant propagation.
    @return register names, inclusive ranges and the complete RegisterValue value/mask byte encoding.
    """
    context = program.getProgramContext()
    for register in context.getRegistersWithValues():
        for item in context.getRegisterValueAddressRanges(register):
            value = context.getNonDefaultValue(register, item.getMinAddress())
            yield {"register": str(register.getName()), "range": [address(item.getMinAddress()), address(item.getMaxAddress())],
                   "masked_value": None if value is None else bytes(value.getBytes()).hex()}


def bookmarks(program: object) -> object:
    """Retain every bookmark category and message that a selected analyzer creates.

    @param program Program owning the bookmark manager.
    @return complete bookmark identity and text, including rejected-code diagnostics.
    """
    for bookmark in program.getBookmarkManager().getBookmarksIterator():
        yield {"address": address(bookmark.getAddress()), "type": str(bookmark.getTypeString()),
               "category": str(bookmark.getCategory()), "comment": str(bookmark.getComment())}


def relocations(program: object) -> object:
    """Retain loader relocation evidence used to reject code and guide pointer creation.

    @param program Program whose relocation table is consumed by Entry Points and Reference.
    @return exact addresses, status, type, values, original bytes and associated symbol names.
    """
    for relocation in program.getRelocationTable().getRelocations():
        original = relocation.getBytes()
        values = relocation.getValues()
        yield {"address": address(relocation.getAddress()), "status": str(relocation.getStatus()),
               "type": int(relocation.getType()), "values": None if values is None else [int(value) for value in values],
               "bytes": None if original is None else bytes(original).hex(),
               "symbol": None if relocation.getSymbolName() is None else str(relocation.getSymbolName())}


def memory_blocks(program: object) -> object:
    """Hash exact initialized block bytes while retaining layout and every analysis permission.

    @param program Program whose import-created memory is checked before any analyzer runs.
    @return block layout, flags and byte hash; uninitialized memory has a null hash.
    """
    import jpype

    buffer = jpype.JArray(jpype.JByte)(1 << 20)
    for block in program.getMemory().getBlocks():
        digest = None
        if block.isInitialized():
            digest = hashlib.sha256()
            consumed = 0
            while consumed < int(block.getSize()):
                count = min(len(buffer), int(block.getSize()) - consumed)
                read = int(program.getMemory().getBytes(block.getStart().add(consumed), buffer, 0, count))
                if read != count:
                    raise RuntimeError("Could not read complete initialized memory block for oracle hashing.")
                digest.update(memoryview(buffer)[:count].tobytes())
                consumed += count
        yield {"name": str(block.getName()), "start": address(block.getStart()), "end": address(block.getEnd()),
               "initialized": bool(block.isInitialized()), "read": bool(block.isRead()), "write": bool(block.isWrite()),
               "execute": bool(block.isExecute()), "volatile": bool(block.isVolatile()), "artificial": bool(block.isArtificial()),
               "overlay": bool(block.isOverlay()), "loaded": bool(block.isLoaded()),
               "bytes_sha256": None if digest is None else digest.hexdigest()}


def export(program: object, destination: Path) -> dict:
    """Capture all currently supported categories, failing rather than silently dropping a broken export.

    @param program Program at an import-only or drained-queue boundary.
    @param destination unique phase artifact directory.
    @return integrity manifest and category counts, not an analyzer parity verdict.
    """
    destination.mkdir(parents=True)
    categories = {"memory": memory_blocks, "functions": functions, "instructions": instructions,
                  "references": references, "data": data_units, "symbols": symbols,
                  "context": contexts, "bookmarks": bookmarks, "relocations": relocations}
    result = {}
    for name, iterator in categories.items():
        print(f"Exporting {destination.name}/{name}", flush=True)
        result[name] = emit(destination / f"{name}.jsonl", iterator(program))
    return result


def main() -> int:
    """Run the exact ten-name Java profile and retain initial/final complete entity inventories.

    @return zero only after analysis and every requested export completes; failures retain progress.json.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--constant-threads", type=int, default=2)
    parser.add_argument("--heap-mib", type=int, default=0,
                        help="Explicit Java maximum heap in MiB; zero retains the launcher default.")
    parser.add_argument("--jvm-diagnostics", action="store_true",
                        help="Diagnostic-only full-GC histograms and bounded JFR recording; changes runtime timing.")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    if (output / "progress.json").exists():
        parser.error("Use a fresh output directory; an existing oracle must not be overwritten.")
    state = {"status": "starting", "phase": "startup", "input_sha256": hashlib.file_digest(args.input.open("rb"), "sha256").hexdigest()}
    script_bytes = Path(__file__).read_bytes()
    (output / "oracle-exporter.py").write_bytes(script_bytes)
    state.update(exporter_sha256=hashlib.sha256(script_bytes).hexdigest(),
                 diagnostic_profile=bool(args.jvm_diagnostics))
    started = time.perf_counter()

    def progress(phase: str) -> None:
        """Atomically retain the current phase without inventing runtime counters.

        @param phase actual lifecycle boundary about to execute.
        """
        state.update(phase=phase, elapsed_seconds=round(time.perf_counter() - started, 3))
        temporary = output / "progress.json.tmp"
        temporary.write_text(json.dumps(state, indent=2) + "\n", encoding="utf-8")
        os.replace(temporary, output / "progress.json")
        print(f"Phase: {phase}", flush=True)

    temporary_project = Path(tempfile.mkdtemp(prefix="analyzers_new_oracle_"))
    project = None
    acquired = False
    telemetry = None
    primary_error = False
    try:
        progress("ghidra_startup")
        import pyghidra
        if args.heap_mib < 0:
            raise ValueError("--heap-mib must be nonnegative.")
        launcher = pyghidra.HeadlessPyGhidraLauncher()
        if args.heap_mib:
            launcher.add_vmargs(f"-Xmx{args.heap_mib}m")
        if args.jvm_diagnostics:
            launcher.add_vmargs(f"-XX:StartFlightRecording=filename={output / 'oracle-memory.jfr'},settings=profile,dumponexit=true,maxsize=256m")
        launcher.start()
        from ghidra.app.plugin.core.analysis import AnalyzerTelemetry
        from ghidra.app.script import GhidraScriptUtil
        from ghidra.base.project import GhidraProject
        from ghidra.framework.options import OptionType
        from ghidra.framework import Application
        from java.io import File
        from java.util import ArrayList
        from java.lang import Runtime

        state["jvm_max_heap_mib"] = int(Runtime.getRuntime().maxMemory()) // (1024 * 1024)

        telemetry = AnalyzerTelemetry
        telemetry.configureDifferentialTrace(str(output / "ghidra-trace.jsonl"), ArrayList())
        GhidraScriptUtil.acquireBundleHostReference()
        acquired = True
        project = GhidraProject.createProject(str(temporary_project), "oracle", False)
        progress("import")
        imported = project.importProgram(File(str(args.input.resolve())))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the requested executable.")
        project.saveAs(imported, "/", args.input.name, True)
        project.close(imported)
        program = project.openProgram("/", args.input.name, False)
        options = project.getAnalysisOptions(program)
        available = {str(name) for name in options.getOptionNames()
                     if "." not in str(name) and options.getType(name) == OptionType.BOOLEAN_TYPE}
        missing = set(ANALYZERS) - available
        if missing:
            raise RuntimeError("Requested analyzers are unavailable: " + ", ".join(sorted(missing)))
        for name in available:
            options.setBoolean(name, name in ANALYZERS)
        if args.constant_threads < 1:
            raise ValueError("--constant-threads must be positive.")
        options.getOptions("x86 Constant Reference Analyzer").setInt("Max Threads", args.constant_threads)
        state.update(language_id=str(program.getLanguageID()), compiler_spec=str(program.getCompilerSpec().getCompilerSpecID()),
                     ghidra_version=str(Application.getApplicationVersion()), executable_format=str(program.getExecutableFormat()),
                     analyzers=list(ANALYZERS), constant_threads=args.constant_threads,
                     create_thunks_early="original default retained")
        state["effective_options"] = {
            name: {str(option): str(options.getOptions(name).getValueAsString(option))
                   for option in options.getOptions(name).getOptionNames()}
            for name in ANALYZERS
        }
        progress("initial_export")
        state["initial"] = export(program, output / "initial")
        progress("analysis")
        if args.jvm_diagnostics:
            start_memory_diagnostics(output)
        analysis_started = time.perf_counter()
        project.analyze(program)
        state["analysis_seconds"] = round(time.perf_counter() - analysis_started, 3)
        progress("final_export")
        state["final"] = export(program, output / "final")
        state["status"] = "completed"
        progress("completed")
        return 0
    except Exception as error:
        primary_error = True
        state.update(status="failed", error=str(error))
        progress("failed")
        if "java.lang.OutOfMemoryError" in str(error):
            # A fatal JVM allocation failure can leave DB buffers locked and JPype shutdown waiting forever.
            # Preserve the failed artifact and temporary project, then end only this oracle process promptly.
            state["temporary_project_retained"] = True
            progress("failed_jvm_memory")
            traceback.print_exc()
            os._exit(1)
        raise
    finally:
        cleanup_errors = []
        project_closed = project is None
        try:
            if telemetry is not None:
                telemetry.closeDifferentialTrace()
            if project is not None:
                project.close()
                project_closed = True
            if acquired:
                GhidraScriptUtil.releaseBundleHostReference()
        except Exception as error:
            # A failed DB checkpoint after OOM must not replace the actual analysis failure.
            cleanup_errors.append(str(error))
        # This directory is created and owned solely by this invocation; no user project is removed.
        resolved_project = temporary_project.resolve()
        if resolved_project.parent != Path(tempfile.gettempdir()).resolve() or not resolved_project.name.startswith("analyzers_new_oracle_"):
            raise RuntimeError("Refusing to remove an oracle project outside this invocation's temporary namespace.")
        if project_closed:
            shutil.rmtree(resolved_project)
        else:
            state["temporary_project_retained"] = True
        if cleanup_errors:
            state.update(status="failed", cleanup_errors=cleanup_errors)
            progress("failed_cleanup")
            if not primary_error:
                raise RuntimeError("Oracle project cleanup failed; inspect progress.json for the original diagnostics.")


if __name__ == "__main__":
    raise SystemExit(main())
