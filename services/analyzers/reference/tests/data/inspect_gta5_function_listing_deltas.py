"""Capture exact-three Ghidra Listing state and program events at selected GTA5 addresses."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
import time
from pathlib import Path


def load_oracle_helpers(repo_root: Path):
    """Load the canonical analyzer-name and parameter configuration routine.

    @param repo_root Backend repository containing the shared Ghidra oracle runner.
    @return Imported runner module used to apply the exact selected analyzer set.
    @raises RuntimeError If the runner cannot be loaded from the repository.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def function_listing_count(program, function) -> int:
    """Count Listing instructions whose starts are members of a function body.

    @param program Analyzed Ghidra program owning Listing and FunctionManager.
    @param function Function body used by the oracle export's instruction-count query.
    @return Number of instruction starts returned by Listing.getInstructions(body, true).
    """
    instructions = program.getListing().getInstructions(function.getBody(), True)
    count = 0
    while instructions.hasNext():
        instructions.next()
        count += 1
    return count


def reference_rows(program, address):
    """Collect incoming reference identity and source-instruction facts for one address.

    @param program Program whose ReferenceManager and Listing are inspected after analysis.
    @param address Exact function-entry address being compared.
    @return JSON-safe references with source instruction flow and operand metadata when available.
    """
    listing = program.getListing()
    references = program.getReferenceManager().getReferencesTo(address)
    rows = []
    while references.hasNext():
        reference = references.next()
        source = reference.getFromAddress()
        instruction = listing.getInstructionAt(source)
        rows.append(
            {
                "source": f"0x{int(source.getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "source_kind": str(reference.getSource()),
                "operand_index": int(reference.getOperandIndex()),
                "source_instruction": str(instruction) if instruction is not None else None,
                "source_flow": str(instruction.getFlowType()) if instruction is not None else None,
                "source_flows": [f"0x{int(target.getOffset()):X}" for target in instruction.getFlows()]
                if instruction is not None
                else [],
            }
        )
    return rows


def address_state(program, address):
    """Return bounded function, Listing, byte, and incoming-reference state for one address.

    @param program Imported or analyzed Ghidra program being sampled.
    @param address Function entry whose analyzer-produced Listing state is under investigation.
    @return Stable JSON fields that explain whether an instruction is present in the function's body.
    """
    manager = program.getFunctionManager()
    listing = program.getListing()
    function = manager.getFunctionAt(address)
    containing_function = manager.getFunctionContaining(address)
    instruction = listing.getInstructionAt(address)
    unit = listing.getCodeUnitContaining(address)
    memory = program.getMemory()
    symbol = program.getSymbolTable().getPrimarySymbol(address)
    address_table_bookmark = program.getBookmarkManager().getBookmark(address, "Analysis", "Address Table")
    try:
        first_byte = f"0x{memory.getByte(address) & 0xFF:02X}"
    except Exception:
        first_byte = None
    return {
        "address": f"0x{int(address.getOffset()):X}",
        "function_present": function is not None,
        "function_body_bytes": int(function.getBody().getNumAddresses()) if function is not None else 0,
        "function_listing_instruction_count": function_listing_count(program, function) if function is not None else 0,
        "containing_function_entry": (
            f"0x{int(containing_function.getEntryPoint().getOffset()):X}"
            if containing_function is not None
            else None
        ),
        "instruction": str(instruction) if instruction is not None else None,
        "instruction_end": f"0x{int(instruction.getMaxAddress().getOffset()):X}" if instruction is not None else None,
        "code_unit_type": str(unit.getClass().getName()) if unit is not None else None,
        "primary_symbol": str(symbol) if symbol is not None else None,
        "external_entry_point": bool(program.getSymbolTable().isExternalEntryPoint(address)),
        "address_table_bookmark": str(address_table_bookmark.getComment())
        if address_table_bookmark is not None
        else None,
        "first_byte": first_byte,
        "incoming_references": reference_rows(program, address),
    }


def address_table_origins(program, addresses):
    """Find Create Address Tables bookmarks whose pointer entries target sampled code addresses.

    @param program Analyzed Ghidra program whose Analysis bookmarks identify accepted address tables.
    @param addresses Sampled code starts whose seed origin is being traced.
    @return Per-address table starts, entry indexes, and resolved pointer targets.
    """
    from ghidra.program.model.listing import Data
    import re

    wanted = {int(address.getOffset()): f"0x{int(address.getOffset()):X}" for address in addresses}
    matches = {rendered: [] for rendered in wanted.values()}
    iterator = program.getBookmarkManager().getBookmarksIterator("Analysis")
    pointer_size = int(program.getDefaultPointerSize())
    while iterator.hasNext():
        bookmark = iterator.next()
        if str(bookmark.getCategory()) != "Address Table":
            continue
        match = re.search(r"Address table\[(\d+)\] created", str(bookmark.getComment()))
        if match is None:
            continue
        count = int(match.group(1))
        start = bookmark.getAddress()
        for index in range(count):
            cell = start.add(index * pointer_size)
            data = program.getListing().getDataAt(cell)
            if data is None or not isinstance(data, Data) or not data.isPointer():
                continue
            target = data.getValue()
            if target is None:
                continue
            target_value = int(target.getOffset())
            if target_value in wanted:
                matches[wanted[target_value]].append(
                    {
                        "table_start": f"0x{int(start.getOffset()):X}",
                        "table_bookmark": str(bookmark.getComment()),
                        "cell": f"0x{int(cell.getOffset()):X}",
                        "entry_index": index,
                        "target": f"0x{target_value:X}",
                        "cell_type": str(data.getDataType().getName()),
                        "references_to_target": reference_rows(program, target),
                    }
                )
    return matches


def main() -> int:
    """Run exact-three analysis and capture code-unit events at requested addresses.

    Optional positional addresses are parsed as Python-style hexadecimal or decimal integers; the original two
    function-count samples are used when no address list is provided.

    @return Zero after writing bounded before/after Listing evidence and event records.
    @raises RuntimeError If command arguments, analyzer selection, or program setup are invalid.
    """
    if len(sys.argv) < 4:
        raise RuntimeError(
        "Usage: inspect_gta5_function_listing_deltas.py <input.exe> <repository-root> <output.json> "
            "[<hex-or-decimal-address> ...]"
        )
    import pyghidra

    pyghidra.start()
    import jpype
    from ghidra.base.project import GhidraProject
    from ghidra.framework.model import DomainObjectListener
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_function_listing_delta_"))
    project = None
    started = time.perf_counter()
    try:
        addresses = [int(value, 0) for value in sys.argv[4:]] or [0x140001D14, 0x140003004]
    except ValueError as error:
        raise RuntimeError(f"Invalid sampled address: {error}") from error
    if any(address < 0 or address > 0xFFFFFFFFFFFFFFFF for address in addresses):
        raise RuntimeError("Sampled addresses must fit an unsigned 64-bit address")
    changed_ranges = []
    changed_types = set()
    counters = {"callbacks": 0, "records": 0, "dropped_events": 0}
    try:
        project = GhidraProject.createProject(str(temporary_project), "function_listing_delta", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the input executable")
        space = program.getAddressFactory().getDefaultAddressSpace()
        targets = [space.getAddress(address) for address in addresses]
        before = [address_state(program, address) for address in targets]
        enabled, _, parameters, _, _ = helpers.configure_analysis(
            project, program, "Create Address Tables,Reference,ASCII Strings", [], None
        )
        if enabled != ["ASCII Strings", "Create Address Tables", "Reference"]:
            raise RuntimeError(f"Unexpected analyzer set: {enabled}")

        class Recorder:
            """Retain only Ghidra program-change records overlapping the sampled entry bytes."""

            def domainObjectChanged(self, event):
                """Record event type, bounded changed range, and overlapping sampled addresses."""
                counters["callbacks"] += 1
                for record in event:
                    counters["records"] += 1
                    changed_types.add(str(record.getEventType()))
                    if not hasattr(record, "getStart"):
                        continue
                    start = record.getStart()
                    end = record.getEnd()
                    if start is None or end is None:
                        continue
                    first = int(start.getOffset())
                    last = int(end.getOffset())
                    affected = [value for value in addresses if first <= value <= last]
                    if not affected:
                        continue
                    if len(changed_ranges) >= 4096:
                        counters["dropped_events"] += 1
                        continue
                    changed_object = record.getObject()
                    changed_ranges.append(
                        {
                            "event": str(record.getEventType()),
                            "start": f"0x{first:X}",
                            "end": f"0x{last:X}",
                            "sampled_addresses": [f"0x{value:X}" for value in affected],
                            "object_type": str(changed_object.getClass().getName())
                            if changed_object is not None
                            else None,
                        }
                    )

        recorder = Recorder()
        listener = jpype.JProxy(DomainObjectListener, inst=recorder)
        program.addListener(listener)
        project.analyze(program)
        program.flushEvents()
        program.removeListener(listener)
        after = [address_state(program, address) for address in targets]
        output = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "analyzer_parameters": parameters,
            "elapsed_seconds": round(time.perf_counter() - started, 3),
            "before_analysis": before,
            "after_analysis": after,
            "address_table_origins": address_table_origins(program, targets),
            "program_change_counters": counters,
            "program_change_types": sorted(changed_types),
            "sampled_code_unit_events": changed_ranges,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(output, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(output, indent=2))
        project.close()
        project = None
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
