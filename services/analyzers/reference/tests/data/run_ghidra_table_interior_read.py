"""Capture Ghidra's Reference behavior when a CTA code target reads the table's string target internally."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
import time
from pathlib import Path


def load_oracle_helpers(repo_root: Path):
    """Load the shared analyzer-selection helper used by matched Ghidra oracle runs.

    Args:
        repo_root: Repository root containing the generic Ghidra oracle runner.

    Returns:
        Module exposing configure_analysis.

    Raises:
        RuntimeError: When the shared runner cannot be imported.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra oracle helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def export_address(program: object, name: str) -> object:
    """Resolve one exported fixture symbol in the imported Ghidra program.

    Args:
        program: Imported and analyzed Ghidra program.
        name: Exact exported symbol to resolve.

    Returns:
        Ghidra address of the export.

    Raises:
        RuntimeError: If the fixture export is missing.
    """
    symbols = program.getSymbolTable().getSymbols(name)
    if not symbols.hasNext():
        raise RuntimeError(f"Missing expected fixture export {name}")
    return symbols.next().getAddress()


def listing_row(program: object, address: object) -> dict[str, object]:
    """Describe the Listing unit that owns one address.

    Args:
        program: Program whose Listing is inspected.
        address: Address at the start of a candidate string.

    Returns:
        Bounded data-unit type, extent, and value metadata, or an explicit missing-unit row.
    """
    unit = program.getListing().getCodeUnitContaining(address)
    if unit is None:
        return {"unit": None}
    row: dict[str, object] = {
        "unit": type(unit).__name__,
        "start": f"0x{int(unit.getMinAddress().getOffset()):X}",
        "end": f"0x{int(unit.getMaxAddress().getOffset()):X}",
    }
    data = program.getListing().getDataAt(address)
    if data is not None:
        row.update(
            {
                "data_type": str(data.getDataType().getName()),
                "length": int(data.getLength()),
                "defined": bool(data.isDefined()),
                "value": str(data.getValue()),
            }
        )
    return row


def references_to(program: object, target: object) -> list[dict[str, str]]:
    """Collect every incoming relation to one exact target byte.

    Args:
        program: Program whose ReferenceManager is queried.
        target: Exact byte address to inspect.

    Returns:
        Source, destination, reference type, and source-kind rows in address-manager order.
    """
    incoming = []
    iterator = program.getReferenceManager().getReferencesTo(target)
    while iterator.hasNext():
        reference = iterator.next()
        incoming.append(
            {
                "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                "target": f"0x{int(target.getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "source_kind": str(reference.getSource()),
            }
        )
    return incoming


def instruction_rows(program: object, start: object, limit: int = 24) -> list[dict[str, str]]:
    """Export a bounded instruction sequence beginning at the code target.

    Args:
        program: Program whose Listing is inspected.
        start: Target address that Reference should decode from the CTA callback.
        limit: Maximum number of sequential instructions returned.

    Returns:
        Address, decoded text, and inclusive end address rows.
    """
    listing = program.getListing()
    instruction = listing.getInstructionAt(start)
    rows = []
    while instruction is not None and len(rows) < limit:
        rows.append(
            {
                "address": f"0x{int(instruction.getMinAddress().getOffset()):X}",
                "instruction": str(instruction),
                "end_address": f"0x{int(instruction.getMaxAddress().getOffset()):X}",
            }
        )
        instruction = listing.getInstructionAfter(instruction.getMaxAddress())
    return rows


def phase_snapshot(program: object, table: object, code: object, string: object, interior: object) -> dict[str, object]:
    """Capture the table, reader-code, and string Listing after one selected Ghidra analyzer phase.

    Args:
        program: Program whose Listing and ReferenceManager reflect the just-completed phase.
        table: Address of the fixture's mixed CTA table.
        code: Address of the fixture's reader code target.
        string: Address of the fixture's string base.
        interior: Address of the fixture's interior string read.

    Returns:
        Bounded Listing rows, references, and decoded instructions for phase comparison.
    """
    return {
        "table_listing": listing_row(program, table),
        "code_listing": listing_row(program, code),
        "string_listing": listing_row(program, string),
        "interior_listing": listing_row(program, interior),
        "base_references": references_to(program, string),
        "interior_references": references_to(program, interior),
        "code_instructions": instruction_rows(program, code),
    }


def main() -> int:
    """Run the matched Ghidra callback schedule and save exact candidate Listing/reference facts.

    The default mode lets CTA discover the mixed table and schedule Reference for its sources. The optional
    ``preseed_code_target`` mode first creates the code-target Listing instructions, then runs CTA, Reference, and
    ASCII Strings so existing interior reads can be compared against native's fixture result. The
    ``isolated_phases`` mode runs CTA, then replays the exact ``codeDefined(tableRange)`` notification emitted by
    AddressTableAnalyzer after enabling Reference, so its instruction-analyzer callback runs without ASCII Strings.

    Returns:
        Zero after the selected diagnostic schedule is written to JSON.

    Raises:
        RuntimeError: If the fixture, imports, analyzer setup, or output path is invalid.
    """
    if len(sys.argv) not in (4, 5):
        raise RuntimeError(
            "Usage: run_ghidra_table_interior_read.py <input.exe> <repository-root> <output.json> "
            "[preseed_code_target]"
        )
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    callback_mode = sys.argv[4].strip().lower() if len(sys.argv) == 5 else "scheduled_code_target"
    if callback_mode not in {"scheduled_code_target", "preseed_code_target", "isolated_phases"}:
        raise RuntimeError(
            f"Unsupported callback mode {callback_mode!r}; use scheduled_code_target, preseed_code_target, "
            "or isolated_phases"
        )
    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_table_interior_read_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_table_interior_read", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the imported fixture")

        selection = (
            "Create Address Tables"
            if callback_mode == "isolated_phases"
            else "Create Address Tables,Reference,ASCII Strings"
            if callback_mode == "preseed_code_target"
            else "Create Address Tables,Reference"
        )
        enabled, _, parameters, _, _ = helpers.configure_analysis(project, program, selection, [], None)
        table = export_address(program, "reference_table_interior_mixed_table")
        code = export_address(program, "reference_table_interior_code_target")
        string = export_address(program, "reference_table_interior_string")
        interior = string.add(10)
        preseeded_instructions = []
        if callback_mode == "preseed_code_target":
            from ghidra.program.disassemble import Disassembler
            from ghidra.program.model.address import AddressSet
            from ghidra.util.task import TaskMonitor

            # Model Ghidra having already listed the two code reads before CTA schedules Reference on the table cells.
            disassembler = Disassembler.getDisassembler(program, TaskMonitor.DUMMY, None)
            disassembler.disassemble(code, AddressSet(code, code.add(0x20)), False)
            preseeded_instructions = instruction_rows(program, code)
        pre_analysis = {
            "table_listing": listing_row(program, table),
            "code_listing": listing_row(program, code),
            "string_listing": listing_row(program, string),
            "interior_listing": listing_row(program, interior),
            "base_references": references_to(program, string),
            "interior_references": references_to(program, interior),
        }
        isolated_phase_snapshots = None
        if callback_mode == "isolated_phases":
            cta_started = time.perf_counter()
            project.analyze(program)
            cta_seconds = time.perf_counter() - cta_started
            after_cta = phase_snapshot(program, table, code, string, interior)
            reference_enabled, _, reference_parameters, _, _ = helpers.configure_analysis(
                project, program, "Reference", [], None
            )
            from ghidra.app.plugin.core.analysis import AutoAnalysisManager
            from ghidra.program.model.address import AddressSet
            from ghidra.util.task import TaskMonitor

            manager = AutoAnalysisManager.getAnalysisManager(program)
            scheduled_range = AddressSet(table, table.add(0x20))
            reference_started = time.perf_counter()
            # AddressTableAnalyzer's makeTable() emits codeDefined(tableRange). Replaying that exact notification
            # schedules instruction analyzers even when CTA did not itself define code in this pointer table.
            manager.initializeOptions()
            manager.codeDefined(scheduled_range)
            manager.startAnalysis(TaskMonitor.DUMMY)
            reference_seconds = time.perf_counter() - reference_started
            after_reference = phase_snapshot(program, table, code, string, interior)
            enabled = sorted(set(enabled) | set(reference_enabled))
            parameters.update(reference_parameters)
            isolated_phase_snapshots = {
                "Create Address Tables": {
                    "elapsed_seconds": round(cta_seconds, 3),
                    "state": after_cta,
                },
                "Reference": {
                    "elapsed_seconds": round(reference_seconds, 3),
                    "scheduled_range": {
                        "start": f"0x{int(table.getOffset()):X}",
                        "end": f"0x{int(table.add(0x20).getOffset()):X}",
                    },
                    "state": after_reference,
                },
            }
        else:
            project.analyze(program)
        result = {
            "input": str(executable),
            "callback_mode": callback_mode,
            "enabled_analyzers": enabled,
            "analyzer_parameters": parameters,
            "preseeded_code_instructions": preseeded_instructions,
            "table_address": f"0x{int(table.getOffset()):X}",
            "code_target": f"0x{int(code.getOffset()):X}",
            "string_target": f"0x{int(string.getOffset()):X}",
            "interior_target": f"0x{int(interior.getOffset()):X}",
            "pre_analysis": pre_analysis,
            "isolated_phase_snapshots": isolated_phase_snapshots,
            "code_target_instructions": instruction_rows(program, code),
            "string_listing": listing_row(program, string),
            "interior_listing": listing_row(program, interior),
            "base_references": references_to(program, string),
            "interior_references": references_to(program, interior),
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        project.close()
        project = None
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
