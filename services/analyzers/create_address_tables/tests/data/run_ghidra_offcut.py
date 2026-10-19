#!/usr/bin/env python3
"""Verify Ghidra truncates a pointer table before a target inside a defined data unit."""

from __future__ import annotations

import json
import shutil
import sys
import tempfile
from pathlib import Path


def symbol_address(program, name: str):
    """Resolve one exported fixture symbol or fail with the missing name."""
    symbols = program.getSymbolTable().getGlobalSymbols(name)
    if len(symbols) == 0:
        raise RuntimeError(f"Exported fixture symbol was not imported: {name}")
    return symbols[0].getAddress()


def pointer_cells(program, table_start) -> list[dict[str, object]]:
    """Report the bounded pointer-cell Listing state at the four exported fixture entries."""
    from ghidra.program.model.listing import Data

    rows = []
    for index in range(4):
        address = table_start.add(index * program.getDefaultPointerSize())
        unit = program.getListing().getCodeUnitContaining(address)
        rows.append(
            {
                "address": f"0x{int(address.getOffset()):X}",
                "kind": str(unit.getClass().getSimpleName()) if unit is not None else None,
                "unit_start": f"0x{int(unit.getMinAddress().getOffset()):X}" if unit is not None else None,
                "unit_end": f"0x{int(unit.getMaxAddress().getOffset()):X}" if unit is not None else None,
                "is_pointer": bool(isinstance(unit, Data) and unit.isPointer()),
            }
        )
    return rows


def main() -> int:
    """Import the PE, define the offcut target, run only Create Address Tables, and verify its boundary."""
    fixture_dir = Path(__file__).resolve().parent
    input_path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else fixture_dir / "test_create_address_tables_offcut.exe"
    output_path = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else fixture_dir / "test_create_address_tables_offcut.json"
    if not input_path.is_file():
        raise RuntimeError(f"Fixture executable does not exist: {input_path}")

    import importlib.util
    import pyghidra

    pyghidra.start()
    from ghidra.app.cmd.data import CreateDataCmd
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.base.project import GhidraProject
    from ghidra.app.plugin.core.disassembler import AddressTable
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.data import ArrayDataType, ByteDataType
    from ghidra.util.task import TaskMonitor
    from java.io import File

    shared_script_path = fixture_dir / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("create_address_tables_ghidra_helpers", shared_script_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load the fixture's shared Ghidra helpers: {shared_script_path}")
    shared = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(shared)

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_create_address_tables_offcut_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "create_address_tables_offcut", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the offcut fixture")
        project.saveAs(imported, "/", input_path.name, True)
        project.save(imported)
        project.close()
        project = GhidraProject.openProject(str(project_parent), "create_address_tables_offcut", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the offcut fixture")

        executable = AddressSet()
        for block in program.getMemory().getBlocks():
            if block.isExecute():
                executable.add(block.getStart(), block.getEnd())
        transaction = program.startTransaction("Prepare offcut fixture Listing")
        committed = False
        try:
            disassemble = DisassembleCommand(executable, executable, False)
            disassemble.enableCodeAnalysis(False)
            if not disassemble.applyTo(program):
                raise RuntimeError(f"Fixture disassembly failed: {disassemble.getStatusMsg()}")

            # Ghidra would normally reach this data type through earlier Listing analysis. Define it explicitly so
            # this focused test isolates checkTable's offcut rule from unrelated string discovery.
            target = symbol_address(program, "fixture_offcut_target_data")
            data_type = ArrayDataType(ByteDataType(), 14, 1)
            define_target = CreateDataCmd(target, data_type)
            if not define_target.applyTo(program):
                raise RuntimeError(f"Could not define the offcut target data: {define_target.getStatusMsg()}")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        table_start = symbol_address(program, "fixture_offcut_table")
        table_end = table_start.add(4 * program.getDefaultPointerSize() - 1)
        direct_candidate = AddressTable.getEntry(
            program,
            table_start,
            TaskMonitor.DUMMY,
            True,
            2,
            1,
            0,
            AddressTable.MINIMUM_SAFE_ADDRESS,
            True,
            False,
            True,
        )
        direct_entry_count = int(direct_candidate.getNumberAddressEntries()) if direct_candidate is not None else 0
        relocation_table = program.getRelocationTable()
        relocation_size = int(relocation_table.getSize())
        table_has_relocation = bool(relocation_table.hasRelocation(table_start))
        enabled = shared.configure_analysis(project, program)
        if enabled != ["Create Address Tables"]:
            raise RuntimeError(f"Unexpected enabled analyzer set: {enabled}")
        before = pointer_cells(program, table_start)
        project.analyze(program)
        after = pointer_cells(program, table_start)
        pointer_addresses = [row["address"] for row in after if row["is_pointer"]]
        expected_pointer_addresses = [
            f"0x{int(table_start.getOffset() + index * program.getDefaultPointerSize()):X}"
            for index in range(2)
        ]
        result = {
            "input": input_path.name,
            "enabled_analyzers": enabled,
            "table_start": f"0x{int(table_start.getOffset()):X}",
            "table_end": f"0x{int(table_end.getOffset()):X}",
            "table_alignment": 4,
            "pointer_alignment": 1,
            "defined_target_start": f"0x{int(target.getOffset()):X}",
            "defined_target_size": 14,
            "offcut_entry_index": 2,
            "direct_address_table_candidate_entries": direct_entry_count,
            "check_table_effective_entry_count": len(pointer_addresses),
            "relocation_count": relocation_size,
            "table_start_has_relocation": table_has_relocation,
            "before": before,
            "after": after,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        if pointer_addresses != expected_pointer_addresses:
            raise RuntimeError(f"Ghidra pointer cells differ from the expected two-entry prefix: {result}")
        project.save(program)
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
