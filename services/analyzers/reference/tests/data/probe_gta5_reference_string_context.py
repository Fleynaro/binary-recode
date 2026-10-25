"""Capture Ghidra's reference and Listing decisions for one GTA5 string mismatch."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


REFERENCE_ANALYZERS = (
    "Create Address Tables",
    "Data Reference",
    "Disassemble Entry Points",
    "Function Start Search",
    "Subroutine References",
    "Reference",
    "x86 Constant Reference Analyzer",
)
ASCII_ANALYZERS = ("ASCII Strings",)
STRING_ADDRESS = 0x14184E4E8
STRING_LENGTH = 36


def load_oracle_helpers(repo_root: Path):
    """Load the repository helper that applies Ghidra's exact analyzer options.

    @param repo_root Backend repository containing `tests/ghidra_analysis_oracle/data/run_ghidra.py`.
    @return Imported module exposing `configure_analysis`.
    @raises RuntimeError If the shared helper cannot be loaded from the repository.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load the Ghidra oracle helper from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def listing_state(program, address) -> dict[str, object]:
    """Describe the exact Listing code unit and value at the candidate's start.

    @param program Ghidra Program whose current Listing is being inspected.
    @param address Program address at the first byte of the GTA5 string candidate.
    @return JSON-compatible code-unit description or an explicit missing-unit result.
    """
    from ghidra.program.model.listing import Data

    unit = program.getListing().getCodeUnitContaining(address)
    if unit is None:
        return {"address": f"0x{int(address.getOffset()):X}", "unit": None}
    result: dict[str, object] = {
        "address": f"0x{int(address.getOffset()):X}",
        "unit": type(unit).__name__,
        "start": f"0x{int(unit.getAddress().getOffset()):X}",
        "end": f"0x{int(unit.getMaxAddress().getOffset()):X}",
    }
    if isinstance(unit, Data):
        result["defined"] = bool(unit.isDefined())
        result["data_type"] = str(unit.getDataType().getName())
        result["length"] = int(unit.getLength())
        result["value"] = str(unit.getValue()) if unit.isDefined() else None
    return result


def incoming_references(program, start, length: int) -> list[dict[str, object]]:
    """Collect all incoming relations to the string extent with source instruction context.

    @param program Ghidra Program whose reference manager and Listing are queried.
    @param start Address at the first byte of the candidate string.
    @param length Number of bytes to inspect, including the expected aligned extent.
    @return Ordered reference rows with exact targets, source instructions, and owning function names.
    """
    listing = program.getListing()
    function_manager = program.getFunctionManager()
    rows: list[dict[str, object]] = []
    for offset in range(length):
        target = start.add(offset)
        iterator = program.getReferenceManager().getReferencesTo(target)
        while iterator.hasNext():
            reference = iterator.next()
            source = reference.getFromAddress()
            instruction = listing.getInstructionAt(source)
            function = function_manager.getFunctionContaining(source)
            rows.append(
                {
                    "source": f"0x{int(source.getOffset()):X}",
                    "target": f"0x{int(target.getOffset()):X}",
                    "reference_type": str(reference.getReferenceType()),
                    "source_type": str(reference.getSource()),
                    "instruction": str(instruction) if instruction is not None else None,
                    "function_entry": f"0x{int(function.getEntryPoint().getOffset()):X}"
                    if function is not None
                    else None,
                    "function_name": str(function.getName()) if function is not None else None,
                }
            )
    return rows


def main() -> int:
    """Run the matched Reference producers, inspect their Listing, then run ASCII Strings.

    @return Zero after the phase snapshots and bounded reference inventory are written.
    @raises RuntimeError If Ghidra cannot import or analyze the requested GTA5 executable.
    """
    if len(sys.argv) != 4:
        raise RuntimeError(
            "Usage: probe_gta5_reference_string_context.py <input.exe> <repo-root> <output.json>"
        )
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_gta5_reference_string_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "gta5_reference_string_context", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the imported GTA5 program")

        address = program.getAddressFactory().getDefaultAddressSpace().getAddress(STRING_ADDRESS)
        phases: list[dict[str, object]] = []
        before = listing_state(program, address)
        enabled, unavailable, parameters, _, _ = helpers.configure_analysis(
            project, program, ",".join(REFERENCE_ANALYZERS), [], None
        )
        if set(enabled) != set(REFERENCE_ANALYZERS) or set(unavailable) - {"Constant Propagation"}:
            raise RuntimeError(f"Unexpected Reference producer selection: {enabled}; unavailable={unavailable}")
        project.analyze(program)
        phases.append(
            {
                "phase": "Reference producers",
                "requested_analyzers": list(REFERENCE_ANALYZERS) + ["Constant Propagation"],
                "enabled_analyzers": enabled,
                "unavailable_analyzers": unavailable,
                "parameters": parameters,
                "listing": listing_state(program, address),
                "incoming_references": incoming_references(program, address, STRING_LENGTH),
            }
        )

        ascii_enabled, ascii_unavailable, ascii_parameters, _, _ = helpers.configure_analysis(
            project, program, ",".join(ASCII_ANALYZERS), [], None
        )
        if ascii_enabled != list(ASCII_ANALYZERS):
            raise RuntimeError(f"Unexpected ASCII analyzer selection: {ascii_enabled}; unavailable={ascii_unavailable}")
        project.analyze(program)
        phases.append(
            {
                "phase": "ASCII Strings",
                "enabled_analyzers": ascii_enabled,
                "parameters": ascii_parameters,
                "listing": listing_state(program, address),
                "incoming_references": incoming_references(program, address, STRING_LENGTH),
            }
        )

        result = {
            "input": str(executable),
            "string_address": f"0x{STRING_ADDRESS:X}",
            "expected_oracle_length": STRING_LENGTH,
            "before_analysis": before,
            "phases": phases,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
