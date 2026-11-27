"""Probe constant propagation on an unowned LEA/RET reached through a mixed relocated pointer table.

The executable isolates the order in which Create Address Tables exposes an unowned code target, x86 Constant
Reference Analysis records its returned pointer, Reference defines the target string, and ASCII Strings scans padding.
"""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_analysis_helpers(runner_path: Path):
    """Load the shared Ghidra analyzer-selection and reference helpers.

    @param runner_path Repository path to `tests/ghidra_analysis_oracle/data/run_ghidra.py`.
    @return Imported helper module containing `configure_analysis`.
    @raises RuntimeError When the supplied runner cannot be imported.
    """
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {runner_path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def exported_address(program, name: str):
    """Resolve one fixture export without relying on the linker's selected RVA.

    @param program Imported Ghidra Program containing the fixture PE.
    @param name Exact exported symbol name declared by the fixture.
    @return Address of the export.
    @raises RuntimeError When the fixture export is absent.
    """
    iterator = program.getSymbolTable().getSymbols(name)
    if not iterator.hasNext():
        raise RuntimeError(f"The imported fixture does not expose symbol {name}")
    return iterator.next().getAddress()


def reference_rows(program, address) -> list[dict[str, object]]:
    """Capture bounded Listing references originating at one instruction address.

    @param program Imported and analyzed Ghidra Program.
    @param address Instruction address whose outgoing relations are inspected.
    @return JSON-ready rows retaining target, type, operand index, and source provenance.
    """
    references = program.getReferenceManager().getReferencesFrom(address)
    rows = []
    for reference in references:
        rows.append(
            {
                "from": f"0x{int(reference.getFromAddress().getOffset()):X}",
                "to": f"0x{int(reference.getToAddress().getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "operand_index": int(reference.getOperandIndex()),
                "source": str(reference.getSource()),
            }
        )
    return rows


def main() -> int:
    """Run the minimal analyzer interaction and record the final source and string Listing state.

    @return Zero after writing a JSON probe; nonzero when import or analyzer setup fails.
    """
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    runner_path = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    helpers = load_analysis_helpers(runner_path)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_unowned_return_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_unowned_return", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported fixture")

        selected = "Create Address Tables,Reference,ASCII Strings,x86 Constant Reference Analyzer"
        enabled, _, _, _, _ = helpers.configure_analysis(project, program, selected, [], None)
        expected = sorted(selected.split(","))
        if sorted(enabled) != expected:
            raise RuntimeError(f"Unexpected selected analyzer set: {enabled}")

        table_address = exported_address(program, "reference_unowned_return_table")
        text_address = exported_address(program, "reference_unowned_return_text")
        pointer_size = int(program.getDefaultPointerSize())
        source_address = program.getAddressFactory().getDefaultAddressSpace().getAddress(
            program.getMemory().getLong(table_address)
        )
        project.analyze(program)

        listing = program.getListing()
        source_instruction = listing.getInstructionAt(source_address)
        text_data = listing.getDataAt(text_address)
        rows = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "table_address": f"0x{int(table_address.getOffset()):X}",
            "table_pointer_size": pointer_size,
            "source_address": f"0x{int(source_address.getOffset()):X}",
            "source_instruction": str(source_instruction) if source_instruction is not None else None,
            "source_function": program.getFunctionManager().getFunctionAt(source_address) is not None,
            "source_references": reference_rows(program, source_address),
            "text_address": f"0x{int(text_address.getOffset()):X}",
            "text_data_type": str(text_data.getDataType().getName()) if text_data is not None else None,
            "text_length": int(text_data.getLength()) if text_data is not None else None,
            "text_end": f"0x{int(text_data.getMaxAddress().getOffset()):X}" if text_data is not None else None,
            "text_value": str(text_data.getValue()) if text_data is not None else None,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(rows, indent=2))
        project.close()
        project = None
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
