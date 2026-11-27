"""Record the Ghidra Reference/x86 Reference/ASCII extent for a padded literal."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


REFERENCE_ANALYZERS = "Disassemble Entry Points,Reference,x86 Constant Reference Analyzer"
REFERENCE_ONLY_ANALYZERS = "Disassemble Entry Points,Reference"
X86_ANALYZERS = "x86 Constant Reference Analyzer"
ASCII_ANALYZERS = "ASCII Strings"
EXPECTED_VALUE = "The quick brown fox jumps over the lazy dog."
SAME_BATCH_LENGTH = 45
LATE_X86_LENGTH = 48
STRING_SYMBOL = "reference_ascii_alignment_text"


def load_oracle_helpers(repo_root: Path):
    """Load the repository's canonical Ghidra analyzer-selection helper.

    @param repo_root Backend repository containing the oracle runner.
    @return Imported helper module exposing `configure_analysis`.
    @raises RuntimeError If the helper cannot be imported from the provided repository root.
    """
    runner = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra oracle helpers from {runner}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    """Compare same-batch and late x86 reference scheduling against ASCII Strings.

    @return Zero when Ghidra produces the expected extent for the selected callback order.
    @raises RuntimeError If import fails, the analyzer selection differs, or the output extent changes.
    """
    if len(sys.argv) not in (4, 5):
        raise RuntimeError(
            "Usage: run_ghidra_reference_ascii_alignment.py <input.exe> <repo-root> <output.json> [same-batch|late-x86]"
        )
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    mode = sys.argv[4] if len(sys.argv) == 5 else "same-batch"
    if mode not in ("same-batch", "late-x86"):
        raise RuntimeError(f"Unsupported callback-order probe mode: {mode}")
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_ascii_alignment_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_ascii_alignment", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the reference/ASCII alignment fixture")

        symbols = list(program.getSymbolTable().getGlobalSymbols(STRING_SYMBOL))
        if not symbols:
            raise RuntimeError(f"The fixture does not export {STRING_SYMBOL}")
        symbol = symbols[0]
        address = symbol.getAddress()
        listing = program.getListing()
        before_data = listing.getDataAt(address)
        before = {
            "defined": bool(before_data is not None and before_data.isDefined()),
            "length": int(before_data.getLength()) if before_data is not None else None,
        }
        selected_reference_analyzers = REFERENCE_ANALYZERS if mode == "same-batch" else REFERENCE_ONLY_ANALYZERS
        reference_enabled, _, reference_parameters, _, _ = helpers.configure_analysis(
            project, program, selected_reference_analyzers, [], None
        )
        expected_reference_analyzers = selected_reference_analyzers.split(",")
        if reference_enabled != expected_reference_analyzers:
            raise RuntimeError(f"Unexpected Reference phase analyzer set: {reference_enabled}")
        project.analyze(program)

        data = listing.getDataAt(address)
        reference_phase = {
            "datatype": str(data.getDataType().getName()) if data is not None and data.isDefined() else None,
            "length": int(data.getLength()) if data is not None and data.isDefined() else None,
            "value": str(data.getValue()) if data is not None and data.isDefined() else None,
        }
        analyzer_phases = [
            {
                "callback_order": mode,
                "enabled_analyzers": reference_enabled,
                "parameters": reference_parameters,
                "after_analysis": reference_phase,
            }
        ]
        expected_length = SAME_BATCH_LENGTH
        if mode == "same-batch":
            if reference_phase["datatype"] != "string" or reference_phase["length"] != SAME_BATCH_LENGTH:
                raise RuntimeError(f"Unexpected Ghidra same-batch Reference result: {reference_phase}")
        else:
            if reference_phase["datatype"] is not None:
                raise RuntimeError(f"Reference should leave this LEA-only target undefined before the late x86 pass: "
                                   f"{reference_phase}")
            x86_enabled, _, x86_parameters, _, _ = helpers.configure_analysis(project, program, X86_ANALYZERS, [], None)
            if x86_enabled != ["x86 Constant Reference Analyzer"]:
                raise RuntimeError(f"Unexpected late x86 analyzer set: {x86_enabled}")
            project.analyze(program)
            x86_reference_sources = []
            reference_iterator = program.getReferenceManager().getReferencesTo(address)
            while reference_iterator.hasNext():
                reference = reference_iterator.next()
                source = reference.getFromAddress()
                instruction = listing.getInstructionAt(source)
                if instruction is not None and str(instruction.getMnemonicString()) == "LEA":
                    x86_reference_sources.append(f"0x{int(source.getOffset()):X}")
            if not x86_reference_sources:
                raise RuntimeError("The late x86 pass did not create a DATA reference from the fixture LEA")
            analyzer_phases.append(
                {
                    "callback_order": "late-x86",
                    "enabled_analyzers": x86_enabled,
                    "parameters": x86_parameters,
                    "reference_sources_to_string": x86_reference_sources,
                }
            )
            expected_length = LATE_X86_LENGTH
        enabled, _, parameters, _, _ = helpers.configure_analysis(project, program, ASCII_ANALYZERS, [], None)
        if enabled != ["ASCII Strings"]:
            raise RuntimeError(f"Unexpected ASCII phase analyzer set: {enabled}")
        project.analyze(program)
        analyzer_phases.append({"enabled_analyzers": enabled, "parameters": parameters})

        data = listing.getDataAt(address)
        data_type = str(data.getDataType().getName()) if data is not None and data.isDefined() else None
        value = str(data.getValue()) if data_type is not None else None
        references = []
        reference_iterator = program.getReferenceManager().getReferencesTo(address)
        while reference_iterator.hasNext() and len(references) < 8:
            reference = reference_iterator.next()
            source = reference.getFromAddress()
            instruction = listing.getInstructionAt(source)
            references.append(
                {
                    "source": f"0x{int(source.getOffset()):X}",
                    "kind": str(reference.getReferenceType()),
                    "source_kind": str(reference.getSource()),
                    "instruction": str(instruction) if instruction is not None else None,
                }
            )
        result = {
            "input": str(executable),
            "analyzer_phases": analyzer_phases,
            "string_address": f"0x{int(address.getOffset()):X}",
            "before_analysis": before,
            "after_analysis": {
                "datatype": data_type,
                "length": int(data.getLength()) if data_type is not None else None,
                "end": f"0x{int(data.getMaxAddress().getOffset()):X}" if data_type is not None else None,
                "value": value,
                "references": references,
            },
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        if data_type != "string" or value != EXPECTED_VALUE or data.getLength() != expected_length:
            raise RuntimeError(f"Unexpected Ghidra Listing string result: {result['after_analysis']}")
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
