"""Capture Ghidra's code discovery from a mixed Create Address Tables pointer run."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_analysis_helpers(runner_path: Path):
    """Load the shared oracle analyzer-selection routine from its repository script."""
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {runner_path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def exported_address(program, name: str):
    """Resolve one fixture export without assuming a linker-selected virtual address."""
    iterator = program.getSymbolTable().getSymbols(name)
    if not iterator.hasNext():
        raise RuntimeError(f"The imported fixture does not expose symbol {name}")
    return iterator.next().getAddress()


def instruction_rows(program, start, limit: int = 12) -> list[dict[str, object]]:
    """Read a bounded forward Listing sequence beginning at one requested code target."""
    listing = program.getListing()
    current = listing.getInstructionAt(start)
    rows = []
    while current is not None and len(rows) < limit:
        rows.append(
            {
                "address": f"0x{int(current.getMinAddress().getOffset()):X}",
                "instruction": str(current),
                "end_address": f"0x{int(current.getMaxAddress().getOffset()):X}",
            }
        )
        current = listing.getInstructionAfter(current.getMaxAddress())
    return rows


def main() -> int:
    """Run only Create Address Tables, Reference, and ASCII Strings on the imported fixture."""
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    runner_path = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    helpers = load_analysis_helpers(runner_path)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_table_code_target_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_table_code_target", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported fixture")

        selected = "Create Address Tables,Reference,ASCII Strings"
        enabled, _, _, _, _ = helpers.configure_analysis(project, program, selected, [], None)
        if enabled != ["ASCII Strings", "Create Address Tables", "Reference"]:
            raise RuntimeError(f"Unexpected selected analyzer set: {enabled}")
        project.analyze(program)

        table_address = exported_address(program, "reference_mixed_table")
        code_target = exported_address(program, "reference_table_code_target")
        string_target = exported_address(program, "reference_table_string")
        listing = program.getListing()
        table_data = []
        pointer_size = int(program.getDefaultPointerSize())
        for index in range(2):
            cell_address = table_address.add(index * pointer_size)
            data = listing.getDataAt(cell_address)
            table_data.append(
                {
                    "cell": f"0x{int(cell_address.getOffset()):X}",
                    "datatype": str(data.getDataType().getName()) if data is not None else None,
                    "value": str(data.getValue()) if data is not None else None,
                }
            )
        target_instructions = instruction_rows(program, code_target)
        string_data = listing.getDataAt(string_target)
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "table_address": f"0x{int(table_address.getOffset()):X}",
            "table_cells": table_data,
            "code_target": f"0x{int(code_target.getOffset()):X}",
            "code_target_instructions": target_instructions,
            "function_created_at_code_target": program.getFunctionManager().getFunctionAt(code_target) is not None,
            "string_target": f"0x{int(string_target.getOffset()):X}",
            "string_target_datatype": str(string_data.getDataType().getName()) if string_data is not None else None,
            "string_target_length": int(string_data.getLength()) if string_data is not None else None,
            "string_target_end": f"0x{int(string_data.getMaxAddress().getOffset()):X}"
            if string_data is not None
            else None,
            "string_target_value": str(string_data.getValue()) if string_data is not None else None,
        }
        if len(target_instructions) < 2:
            raise RuntimeError("Ghidra Reference did not decode the mixed table's executable target")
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
