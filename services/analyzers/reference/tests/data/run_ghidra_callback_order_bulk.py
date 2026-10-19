"""Capture exact-three Ghidra results for separately scheduled Reference address-table callbacks."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_oracle_helpers(repo_root: Path):
    """Load shared analyzer-selection helpers from the repository's canonical Ghidra runner.

    @param repo_root Backend repository containing the oracle runner module.
    @return Imported helper module used to select exactly the requested analyzer set.
    @raises RuntimeError If the helper module cannot be loaded.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def exported_address(program, name: str):
    """Resolve one fixture export without relying on a linker-selected VA.

    @param program Imported Ghidra program containing the fixture's symbol table.
    @param name Exact exported C-linkage symbol name to resolve.
    @return Address associated with the first matching symbol.
    @raises RuntimeError If the named fixture export is absent.
    """
    symbols = program.getSymbolTable().getSymbols(name)
    if not symbols.hasNext():
        raise RuntimeError(f"The imported fixture does not expose {name}")
    return symbols.next().getAddress()


def data_row(program, address):
    """Describe the Listing data unit at a fixture export or table cell.

    @param program Ghidra program whose Listing is inspected.
    @param address Start address of the requested data unit.
    @return JSON-safe datatype, extent, and value facts, or null when no Data unit starts there.
    """
    data = program.getListing().getDataAt(address)
    if data is None:
        return None
    return {
        "start": f"0x{int(data.getMinAddress().getOffset()):X}",
        "end": f"0x{int(data.getMaxAddress().getOffset()):X}",
        "length": int(data.getLength()),
        "datatype": str(data.getDataType().getName()),
        "value": str(data.getValue()),
    }


def table_rows(program, address, count: int = 2):
    """Read a bounded sequence of pointer cells and their resolved targets.

    @param program Program whose default pointer size and Listing define the cell layout.
    @param address Exported start of one two-entry pointer table.
    @param count Number of consecutive pointer cells to snapshot.
    @return Cell addresses, datatypes, and resolved values suitable for compact JSON output.
    """
    rows = []
    pointer_size = int(program.getDefaultPointerSize())
    for index in range(count):
        cell = address.add(index * pointer_size)
        data = program.getListing().getDataAt(cell)
        rows.append(
            {
                "address": f"0x{int(cell.getOffset()):X}",
                "datatype": str(data.getDataType().getName()) if data is not None else None,
                "value": str(data.getValue()) if data is not None else None,
            }
        )
    return rows


def function_instructions(program, address, limit: int = 12):
    """Collect a bounded Listing sequence to verify the code-table target was decoded.

    @param program Program whose Listing is inspected after selected analyzers complete.
    @param address Exported code-target entry.
    @param limit Maximum instruction rows retained in the fixture report.
    @return Address, rendered instruction, and inclusive end for each consecutive Listing instruction.
    """
    listing = program.getListing()
    instruction = listing.getInstructionAt(address)
    rows = []
    while instruction is not None and len(rows) < limit:
        rows.append(
            {
                "address": f"0x{int(instruction.getMinAddress().getOffset()):X}",
                "instruction": str(instruction),
                "end": f"0x{int(instruction.getMaxAddress().getOffset()):X}",
            }
        )
        instruction = listing.getInstructionAfter(instruction.getMaxAddress())
    return rows


def main() -> int:
    """Run exact-three Ghidra analysis and save pre/post callback-order evidence.

    @return Zero after the fixture's table, Listing, and string facts are written.
    @raises RuntimeError If import, analyzer selection, or the expected table layout fails.
    """
    if len(sys.argv) != 4:
        raise RuntimeError("Usage: run_ghidra_callback_order.py <input.exe> <repository-root> <output.json>")
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_callback_order_bulk_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_callback_order_bulk", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the imported callback-order fixture")

        code_table = exported_address(program, "reference_callback_order_bulk_code_table")
        string_table = exported_address(program, "reference_callback_order_bulk_string_table")
        code_target = exported_address(program, "reference_callback_order_bulk_base_reader")
        interior_target = exported_address(program, "reference_callback_order_bulk_interior_reader")
        string_target = exported_address(program, "reference_callback_order_bulk_string")
        before = {
            "code_table": table_rows(program, code_table),
            "string_table": table_rows(program, string_table),
            "code_target_instruction": str(program.getListing().getInstructionAt(code_target))
            if program.getListing().getInstructionAt(code_target) is not None
            else None,
            "string_data": data_row(program, string_target),
        }
        enabled, _, parameters, _, _ = helpers.configure_analysis(
            project, program, "Create Address Tables,Reference,ASCII Strings", [], None
        )
        expected = ["ASCII Strings", "Create Address Tables", "Reference"]
        if enabled != expected:
            raise RuntimeError(f"Unexpected analyzer set: {enabled}")
        project.analyze(program)

        final_table_rows = {
            "code_table": table_rows(program, code_table),
            "string_table": table_rows(program, string_table),
        }
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "analyzer_parameters": parameters,
            "addresses": {
                "code_table": f"0x{int(code_table.getOffset()):X}",
                "string_table": f"0x{int(string_table.getOffset()):X}",
                "code_target": f"0x{int(code_target.getOffset()):X}",
                "interior_target": f"0x{int(interior_target.getOffset()):X}",
                "string_target": f"0x{int(string_target.getOffset()):X}",
            },
            "before_analysis": before,
            "after_analysis": {
                "table_cells": final_table_rows,
                "code_target_instructions": function_instructions(program, code_target),
                "interior_target_instructions": function_instructions(program, interior_target),
                "string_data": data_row(program, string_target),
            },
        }
        if len(final_table_rows["code_table"]) != 2 or len(final_table_rows["string_table"]) != 2:
            raise RuntimeError("Ghidra did not retain both expected two-cell table layouts")
        if not result["after_analysis"]["code_target_instructions"] or not result["after_analysis"]["interior_target_instructions"]:
            raise RuntimeError("Ghidra did not decode both entries from the all-code address table")
        if result["after_analysis"]["string_data"]["datatype"] != "undefined":
            raise RuntimeError("Ghidra unexpectedly materialized the StringModel-negative candidate")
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
