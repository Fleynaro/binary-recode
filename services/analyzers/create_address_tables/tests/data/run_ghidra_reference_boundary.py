"""Verify Ghidra reindexes data references created by an earlier address table."""

from __future__ import annotations

import json
import shutil
import sys
import tempfile
from pathlib import Path


ANALYZER_NAME = "Create Address Tables"


def imported_program(project, executable: Path):
    """Import, save, close, and reopen the fixture so analysis uses a persisted PE program.

    Args:
        project: Temporary Ghidra project that owns the imported domain object.
        executable: Built PE fixture containing source and candidate pointer tables.

    Returns:
        Reopened Ghidra Program ready for explicit disassembly and analyzer execution.

    Raises:
        RuntimeError: If Ghidra cannot import the fixture.
    """
    from java.io import File

    imported = project.importProgram(File(str(executable)))
    if imported is None:
        raise RuntimeError(f"Ghidra failed to import the fixture executable: {executable}")
    project.saveAs(imported, "/", executable.name, True)
    project.close(imported)
    program = project.openProgram("/", executable.name, False)
    if program is None:
        raise RuntimeError("Ghidra failed to reopen the saved pointer-reference fixture")
    return program


def configure_analysis(project, program) -> list[str]:
    """Enable only the root Create Address Tables analyzer while preserving its nested defaults.

    Args:
        project: Project whose root analyzer enablement switches are changed.
        program: Fixture program receiving the analysis settings.

    Returns:
        Sorted enabled root analyzer names.
    """
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    for name in options.getOptionNames():
        rendered_name = str(name)
        # Nested analyzer booleans are parameters, not root enablement switches, and must retain Ghidra defaults.
        if "." not in rendered_name and options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, rendered_name == ANALYZER_NAME)
    options.getOptions(ANALYZER_NAME).setInt("Minimum Table Size", 2)
    return sorted(
        str(name)
        for name in options.getOptionNames()
        if "." not in str(name)
        and options.getType(name) == OptionType.BOOLEAN_TYPE
        and options.getBoolean(name, False)
    )


def fixture_address(program, name: str) -> int:
    """Resolve one exported table symbol to its loaded virtual address.

    Args:
        program: Imported fixture whose symbol table contains the exported name.
        name: Exact C-linkage name exported by the fixture.

    Returns:
        The unsigned address offset of the matching primary symbol.

    Raises:
        RuntimeError: If the PE importer did not retain the requested symbol.
    """
    symbols = list(program.getSymbolTable().getGlobalSymbols(name))
    if not symbols:
        raise RuntimeError(f"Exported fixture symbol is missing: {name}")
    return int(symbols[0].getAddress().getOffset())


def address_table_bookmarks(program, start: int, end: int) -> list[dict[str, object]]:
    """Extract Address Table bookmarks confined to the candidate table's exported range.

    Args:
        program: Analyzed fixture whose bookmark manager contains table boundaries.
        start: Inclusive first candidate pointer-cell address.
        end: Inclusive final candidate pointer-cell address.

    Returns:
        Address-sorted bookmark facts with their original table-size comments.
    """
    iterator = program.getBookmarkManager().getBookmarksIterator()
    rows = []
    while iterator.hasNext():
        bookmark = iterator.next()
        address = int(bookmark.getAddress().getOffset())
        if bookmark.getCategory() == "Address Table" and start <= address <= end:
            rows.append({"address": f"0x{address:X}", "comment": str(bookmark.getComment())})
    return sorted(rows, key=lambda row: int(str(row["address"]), 16))


def main() -> int:
    """Run the fixture in a temporary project and assert the split is visible in Ghidra's Listing.

    Returns:
        Zero after Ghidra splits the candidate at its newly referenced third cell.
    """
    if len(sys.argv) != 3:
        raise RuntimeError("Usage: run_ghidra_reference_boundary.py <input.exe> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    output_path = Path(sys.argv[2]).resolve()
    if not executable.is_file():
        raise RuntimeError(f"Fixture executable does not exist: {executable}")

    import pyghidra

    pyghidra.start()
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.base.project import GhidraProject
    from ghidra.program.model.address import AddressSet

    parent = Path(tempfile.mkdtemp(prefix="ghidra_create_address_tables_reference_boundary_"))
    project = None
    try:
        project = GhidraProject.createProject(str(parent), "reference_boundary", False)
        program = imported_program(project, executable)
        executable_ranges = AddressSet()
        for block in program.getMemory().getBlocks():
            if block.isExecute():
                executable_ranges.add(block.getStart(), block.getEnd())
        transaction = program.startTransaction("Disassemble reference-boundary fixture")
        committed = False
        try:
            command = DisassembleCommand(executable_ranges, executable_ranges, False)
            command.enableCodeAnalysis(False)
            if not command.applyTo(program):
                raise RuntimeError(f"Ghidra fixture disassembly failed: {command.getStatusMsg()}")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        enabled = configure_analysis(project, program)
        if enabled != [ANALYZER_NAME]:
            raise RuntimeError(f"Unexpected enabled root analyzers: {enabled}")
        source_start = fixture_address(program, "fixture_source_table")
        candidate_start = fixture_address(program, "fixture_candidate_table")
        instruction_source_start = fixture_address(program, "fixture_instruction_source_table")
        instruction_reader_start = fixture_address(program, "reference_boundary_read_interior_cell")
        instruction_candidate_start = fixture_address(program, "fixture_instruction_candidate_table")
        pointer_size = int(program.getDefaultPointerSize())
        candidate_end = candidate_start + 4 * pointer_size - 1
        referenced_cell = candidate_start + 2 * pointer_size
        instruction_referenced_cell = instruction_candidate_start + 2 * pointer_size
        project.analyze(program)

        reference_iterator = program.getReferenceManager().getReferencesTo(
            program.getAddressFactory().getDefaultAddressSpace().getAddress(referenced_cell)
        )
        incoming = []
        while reference_iterator.hasNext():
            reference = reference_iterator.next()
            incoming.append(
                {
                    "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                    "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                }
            )
        bookmarks = address_table_bookmarks(program, candidate_start, candidate_end)
        expected_second_table = f"0x{referenced_cell:X}"
        expected_comments = {
            f"0x{candidate_start:X}": "Address table[2] created",
            expected_second_table: "Address table[2] created",
        }
        actual_comments = {str(row["address"]): str(row["comment"]) for row in bookmarks}
        source_cell = source_start + 2 * pointer_size
        if not any(
            row["source"] == f"0x{source_cell:X}" and row["target"] == expected_second_table
            for row in incoming
        ):
            raise RuntimeError(f"Ghidra did not retain the source-table data reference: {incoming}")
        if any(actual_comments.get(address) != comment for address, comment in expected_comments.items()):
            raise RuntimeError(f"Ghidra did not split the candidate table at its referenced cell: {bookmarks}")

        # The source table reaches this reader; its direct memory operand must create a READ boundary in another run.
        instruction_address_space = program.getAddressFactory().getDefaultAddressSpace()
        instruction_cell_address = instruction_address_space.getAddress(instruction_referenced_cell)
        before_reference_iterator = program.getReferenceManager().getReferencesTo(instruction_cell_address)
        instruction_incoming_before_analysis = []
        while before_reference_iterator.hasNext():
            reference = before_reference_iterator.next()
            instruction_incoming_before_analysis.append(
                {
                    "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                    "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "source_kind": str(reference.getSource()),
                }
            )
        instruction_reference_iterator = program.getReferenceManager().getReferencesTo(
            instruction_cell_address
        )
        instruction_incoming = []
        while instruction_reference_iterator.hasNext():
            reference = instruction_reference_iterator.next()
            instruction_incoming.append(
                {
                    "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                    "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "source_kind": str(reference.getSource()),
                }
            )
        instruction_space = program.getAddressFactory().getDefaultAddressSpace()
        reader_instruction = program.getListing().getInstructionAt(instruction_space.getAddress(instruction_reader_start))
        expected_reader_source = f"0x{instruction_reader_start:X}"
        reader_outgoing = []
        if reader_instruction is not None:
            reader_outgoing = [
                {
                    "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "source_kind": str(reference.getSource()),
                }
                for reference in reader_instruction.getReferencesFrom()
            ]
        if reader_instruction is None or not any(
            row["source"] == expected_reader_source and row["type"] == "READ"
            for row in instruction_incoming
        ):
            raise RuntimeError(
                "Ghidra disassembly did not create a READ reference from the reached reader: "
                f"instruction={reader_instruction}, outgoing={reader_outgoing}, incoming={instruction_incoming}"
            )
        instruction_candidate_end = instruction_candidate_start + 4 * pointer_size - 1
        instruction_bookmarks = address_table_bookmarks(
            program, instruction_candidate_start, instruction_candidate_end
        )
        expected_instruction_comments = {
            f"0x{instruction_candidate_start:X}": "Address table[2] created",
            f"0x{instruction_referenced_cell:X}": "Address table[2] created",
        }
        actual_instruction_comments = {
            str(row["address"]): str(row["comment"]) for row in instruction_bookmarks
        }
        if any(
            actual_instruction_comments.get(address) != comment
            for address, comment in expected_instruction_comments.items()
        ):
            raise RuntimeError(
                "Ghidra did not split the instruction-referenced table at its third cell: "
                f"{instruction_bookmarks}"
            )
        result = {
            "enabled_analyzers": enabled,
            "source_table_start": f"0x{source_start:X}",
            "source_table_entries": 3,
            "candidate_table_start": f"0x{candidate_start:X}",
            "candidate_table_entries": 4,
            "referenced_interior_cell": expected_second_table,
            "incoming_data_references": incoming,
            "candidate_table_bookmarks": bookmarks,
            "expected_split": [
                {"address": f"0x{candidate_start:X}", "entry_count": 2},
                {"address": expected_second_table, "entry_count": 2},
            ],
            "instruction_source_table_start": f"0x{instruction_source_start:X}",
            "instruction_reader_start": f"0x{instruction_reader_start:X}",
            "instruction_candidate_table_start": f"0x{instruction_candidate_start:X}",
            "instruction_referenced_interior_cell": f"0x{instruction_referenced_cell:X}",
            "instruction_incoming_references_before_cta": instruction_incoming_before_analysis,
            "instruction_incoming_references": instruction_incoming,
            "instruction_candidate_table_bookmarks": instruction_bookmarks,
            "expected_instruction_split": [
                {"address": f"0x{instruction_candidate_start:X}", "entry_count": 2},
                {"address": f"0x{instruction_referenced_cell:X}", "entry_count": 2},
            ],
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
