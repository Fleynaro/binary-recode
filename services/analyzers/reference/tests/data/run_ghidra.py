"""Generate a reference-analyzer report from observed Ghidra references."""

from __future__ import annotations

import shutil
import json
import sys
import tempfile
from pathlib import Path

ANALYZER_NAME = "Reference"


def import_and_reopen(project, input_path: Path):
    """Import, save, close, and reopen the executable through project.openProgram."""
    from java.io import File

    imported = project.importProgram(File(str(input_path)))
    if imported is None:
        raise RuntimeError("Ghidra failed to import the executable")
    project.saveAs(imported, "/", input_path.name, True)
    project.close(imported)
    return project.openProgram("/", input_path.name, False)


def prepare_disassembly(program) -> None:
    """Disassemble executable bytes without allowing unrelated code analysis."""
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.program.model.address import AddressSet

    executable = AddressSet()
    for block in program.getMemory().getBlocks():
        if block.isExecute():
            executable.add(block.getStart(), block.getEnd())
    transaction = program.startTransaction("Prepare reference fixture disassembly")
    committed = False
    try:
        command = DisassembleCommand(executable, executable, False)
        command.enableCodeAnalysis(False)
        if not command.applyTo(program):
            raise RuntimeError(f"Disassembly failed: {command.getStatusMsg()}")
        committed = True
    finally:
        program.endTransaction(transaction, committed)


def configure_analysis(project, program, analyzers=(ANALYZER_NAME, "Create Address Tables")) -> list[str]:
    """Select the matched reference/table roots while preserving nested defaults.

    Args:
        project: Project whose root analyzer enablement options are changed.
        program: Imported fixture whose analysis settings are selected.
        analyzers: Root analyzers enabled after the script's explicit disassembly prerequisite.

    Returns:
        Sorted enabled root analyzer names.
    """
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    wanted = set(analyzers)
    for name in list(options.getOptionNames()):
        rendered_name = str(name)
        # Analyzer-specific options are often booleans too; only root switches should be reset here.
        if "." not in rendered_name and options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, rendered_name in wanted)
    return sorted(
        str(name)
        for name in options.getOptionNames()
        if "." not in str(name)
        and options.getType(name) == OptionType.BOOLEAN_TYPE
        and options.getBoolean(name, False)
    )


def references(program):
    """Extract actual memory and operand references in deterministic source order."""
    rows = []
    iterator = program.getListing().getInstructions(program.getMemory().getExecuteSet(), True)
    while iterator.hasNext():
        instruction = iterator.next()
        for reference in instruction.getReferencesFrom():
            if reference.isMemoryReference() and not reference.getReferenceType().isFlow():
                rows.append(
                    (
                        int(instruction.getMinAddress().getOffset()),
                        int(reference.getToAddress().getOffset()),
                        int(reference.getOperandIndex()),
                        str(reference.getReferenceType()),
                        str(reference.getSource()),
                    )
                )
    return sorted(rows)


def fixture_strings(program):
    """Return Ghidra-defined rows for instruction- and pointer-table-referenced fixture strings.

    Args:
        program: Imported or analyzed fixture whose Listing owns defined string data.

    Returns:
        Address-sorted exact extent and datatype facts for the fixture's targeted literals.
    """
    from ghidra.program.util import DefinedStringIterator

    rows = []
    wanted_values = {
        "reference-fixture",
        "unicode-fixture",
        "pointer-table-alpha",
        "pointer-table-bravo",
        "pointer-table-charlie",
        "pointer-table-delta",
        "writable-table-alpha",
        "writable-table-bravo",
        "writable-table-charlie",
        "writable-table-delta",
        "unscoped-reference-target",
        "prefix--interior-reference-probe",
        "interior-reference-probe",
    }
    iterator = DefinedStringIterator.forProgram(program)
    while iterator.hasNext():
        data = iterator.next()
        value = str(data.getValue())
        if value not in wanted_values:
            continue
        rows.append(
            {
                "address": f"0x{int(data.getAddress().getOffset()):X}",
                "end_address": f"0x{int(data.getMaxAddress().getOffset()):X}",
                "length": int(data.getLength()),
                "data_type": str(data.getDataType().getName()),
                "value": value,
            }
        )
    return sorted(rows, key=lambda row: int(row["address"], 16))


def fixture_literal_state(program):
    """Capture the referenced literal bytes, Listing unit, and incoming references.

    Args:
        program: Imported or analyzed fixture whose loaded blocks are inspected.

    Returns:
        A JSON-ready fact row, or a missing marker if the compiler removed the literal.
    """
    from jpype import JArray, JByte

    needle = b"reference-fixture\x00"
    for block in program.getMemory().getBlocks():
        if not block.isInitialized() or block.getSize() < len(needle):
            continue
        raw = JArray(JByte)(int(block.getSize()))
        program.getMemory().getBytes(block.getStart(), raw)
        data = bytes(int(value) & 0xFF for value in raw)
        offset = data.find(needle)
        if offset < 0:
            continue
        address = block.getStart().add(offset)
        unit = program.getListing().getCodeUnitContaining(address)
        references = program.getReferenceManager().getReferencesTo(address)
        return {
            "address": f"0x{int(address.getOffset()):X}",
            "block": str(block.getName()),
            "unit": str(unit.getClass().getSimpleName()) if unit is not None else None,
            "unit_start": f"0x{int(unit.getAddress().getOffset()):X}" if unit is not None else None,
            "unit_end": f"0x{int(unit.getMaxAddress().getOffset()):X}" if unit is not None else None,
            "defined": bool(unit.isDefined()) if unit is not None and hasattr(unit, "isDefined") else None,
            "data_type": str(unit.getDataType().getName())
            if unit is not None and hasattr(unit, "getDataType")
            else None,
            "incoming_references": [
                {
                    "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "operand": int(reference.getOperandIndex()),
                }
                for reference in references
            ],
        }
    return {"found": False}


def pointer_table_state(program, symbol_name="reference_pointer_table"):
    """Capture the pointer-table code units and their outgoing Listing references.

    Args:
        program: Imported or analyzed fixture whose Listing owns pointer-table data.
        symbol_name: Exported pointer-table symbol whose cells and outgoing references are inspected.

    Returns:
        Symbol presence plus the table's pointer-cell extents and their resolved target references.
    """
    from ghidra.program.model.listing import Data

    symbols = list(program.getSymbolTable().getGlobalSymbols(symbol_name))
    if not symbols:
        return {"found": False, "cells": []}
    start = symbols[0].getAddress()
    block = program.getMemory().getBlock(start)
    cells = []
    expected_cell_count = 5 if symbol_name == "reference_pointer_table" else 4
    for index in range(expected_cell_count):
        address = start.add(index * 8)
        data = program.getListing().getDataAt(address)
        references = data.getReferencesFrom() if isinstance(data, Data) else []
        cells.append(
            {
                "address": f"0x{int(address.getOffset()):X}",
                "data_type": str(data.getDataType().getName()) if data is not None else None,
                "length": int(data.getLength()) if data is not None else None,
                "references": [
                    {
                        "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                        "type": str(reference.getReferenceType()),
                        "source": str(reference.getSource()),
                    }
                    for reference in references
                ],
            }
        )
    return {
        "found": True,
        "address": f"0x{int(start.getOffset()):X}",
        "memory_block": str(block.getName()) if block is not None else None,
        "writable": bool(block.isWrite()) if block is not None else None,
        "cells": cells,
    }


def find_literal_address(program, value: bytes):
    """Find one exact null-terminated byte sequence in initialized program memory.

    Args:
        program: Imported Ghidra program whose memory blocks contain the fixture literal.
        value: Visible ASCII bytes to locate; the helper appends the zero terminator.

    Returns:
        Ghidra address of the literal, or ``None`` if the compiler removed it.
    """
    from jpype import JArray, JByte

    needle = value + b"\x00"
    for block in program.getMemory().getBlocks():
        if not block.isInitialized() or block.getSize() < len(needle):
            continue
        raw = JArray(JByte)(int(block.getSize()))
        program.getMemory().getBytes(block.getStart(), raw)
        offset = bytes(int(byte) & 0xFF for byte in raw).find(needle)
        if offset >= 0:
            return block.getStart().add(offset)
    return None


def defined_string_row(program, value: str):
    """Return one exact DefinedStringIterator row for a visible string value.

    Args:
        program: Listing whose defined strings are being inspected.
        value: Visible string value used to select one row.

    Returns:
        Address, inclusive extent, byte length, and datatype, or ``None`` when undefined.
    """
    from ghidra.program.util import DefinedStringIterator

    iterator = DefinedStringIterator.forProgram(program)
    while iterator.hasNext():
        data = iterator.next()
        if str(data.getValue()) == value:
            return {
                "address": f"0x{int(data.getAddress().getOffset()):X}",
                "end_address": f"0x{int(data.getMaxAddress().getOffset()):X}",
                "length": int(data.getLength()),
                "data_type": str(data.getDataType().getName()),
                "value": value,
            }
    return None


def probe_unscoped_data_reference_callback(program):
    """Prove Reference only creates this data-sourced string when its callback set contains the source.

    Args:
        program: Fully analyzed reference fixture before the synthetic pointer is introduced.

    Returns:
        Source and target facts before an empty callback, after that empty callback, and after a callback scoped to
        the pointer cell. The synthetic source is intentionally outside any CTA table.

    Raises:
        RuntimeError: If the source/target cannot be installed or the scoped callback fails to create the string.
    """
    from ghidra.app.cmd.data import CreateDataCmd
    from ghidra.app.plugin.core.analysis import OperandReferenceAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.data import PointerDataType
    from ghidra.program.model.symbol import RefType, SourceType
    from ghidra.util.task import TaskMonitor

    target = find_literal_address(program, b"unscoped-reference-target")
    if target is None:
        raise RuntimeError("The unscoped callback target literal is missing from the fixture image")
    if defined_string_row(program, "unscoped-reference-target") is not None:
        raise RuntimeError("The normal CTA plus Reference phase unexpectedly defined the unscoped target")

    source = None
    transaction = program.startTransaction("Create isolated Reference callback source")
    committed = False
    try:
        # The source has one pointer only, so Ghidra's minimum two-entry table rule cannot schedule a CTA callback.
        for block in program.getMemory().getBlocks():
            if not block.isInitialized() or block.isExecute() or block.getSize() < 16:
                continue
            candidate = block.getStart().add(int(block.getSize()) - 8)
            if candidate <= target and target < candidate.add(8):
                candidate = candidate.subtract(8)
            code_unit = program.getListing().getCodeUnitContaining(candidate)
            if code_unit is not None and code_unit.isDefined():
                continue
            command = CreateDataCmd(candidate, PointerDataType())
            if not command.applyTo(program):
                continue
            program.getReferenceManager().addMemoryReference(
                candidate, target, RefType.DATA, SourceType.ANALYSIS, -1
            )
            source = candidate
            committed = True
            break
        if source is None:
            raise RuntimeError("Could not find an undefined non-executable source cell for the probe")
    finally:
        program.endTransaction(transaction, committed)

    analyzer = OperandReferenceAnalyzer()
    log = MessageLog()
    empty = AddressSet()
    analyzer.added(program, empty, TaskMonitor.DUMMY, log)
    after_empty_callback = defined_string_row(program, "unscoped-reference-target")

    scoped = AddressSet(source)
    analyzer.added(program, scoped, TaskMonitor.DUMMY, log)
    after_scoped_callback = defined_string_row(program, "unscoped-reference-target")
    if after_empty_callback is not None or after_scoped_callback is None:
        raise RuntimeError(
            "Reference callback scope probe failed: an empty set must skip the target and the source set must create it"
        )
    return {
        "source": f"0x{int(source.getOffset()):X}",
        "target": f"0x{int(target.getOffset()):X}",
        "source_code_unit_type": str(program.getListing().getCodeUnitContaining(source).getDataType().getName()),
        "table_entry_count": 1,
        "before_callback": None,
        "after_empty_callback": after_empty_callback,
        "after_source_callback": after_scoped_callback,
        "note": "No manager codeDefined event was sent for this non-table pointer cell during normal analysis.",
    }


def keyed_delta(before, after):
    """Return exact added, removed, and changed reference rows by stable identity."""
    before_map = {(row[0], row[1], row[2], row[3]): row for row in before}
    after_map = {(row[0], row[1], row[2], row[3]): row for row in after}
    added = sorted(after_map[key] for key in set(after_map) - set(before_map))
    removed = sorted(before_map[key] for key in set(before_map) - set(after_map))
    changed = sorted(
        (before_map[key], after_map[key])
        for key in set(before_map) & set(after_map)
        if before_map[key] != after_map[key]
    )
    return added, removed, changed


def render_reference_rows(title: str, rows, provenance: str) -> list[str]:
    """Render one deterministic reference snapshot with its phase provenance."""
    lines = [f"### {title}", "", "| Source | Target | Operand | Type | Ghidra source | Provenance |", "| --- | --- | --- | --- | --- | --- |"]
    lines.extend(
        f"| `0x{source:016X}` | `0x{target:016X}` | `{operand}` | `{kind}` | `{source_kind}` | {provenance} |"
        for source, target, operand, kind, source_kind in rows
    )
    if not rows:
        lines.append("| _(none)_ | | | | | |")
    return lines


def render(input_path: Path, enabled: list[str], before, after, before_strings, after_strings,
           before_literal, after_literal, before_pointer_table, after_pointer_table,
           before_writable_pointer_table, after_writable_pointer_table, unscoped_probe) -> str:
    """Render instruction/data reference deltas and exact string and pointer-table Listing states.

    Args:
        input_path: PE fixture whose observed Ghidra state is reported.
        enabled: Sorted root analyzer names enabled after explicit disassembly.
        before: Instruction reference rows captured before the target analysis.
        after: Instruction reference rows captured after the target analysis.
        before_strings: Fixture-owned string extents before the target analysis.
        after_strings: Fixture-owned string extents after the target analysis.
        before_literal: Listing and incoming-reference facts for the instruction-referenced ASCII literal before analysis.
        after_literal: Listing and incoming-reference facts for that literal after analysis.
        before_pointer_table: Pointer-cell types and outgoing references before analysis.
        after_pointer_table: Pointer-cell types and outgoing references after analysis.
        before_writable_pointer_table: Writable pointer-cell types and outgoing references before analysis.
        after_writable_pointer_table: Writable pointer-cell types and outgoing references after analysis.
        unscoped_probe: Synthetic one-cell pointer facts from empty and source-scoped Reference callbacks.

    Returns:
        Markdown report with phase attribution and exact observed extents.
    """
    added, removed, changed = keyed_delta(before, after)
    lines = [
        "# Reference Behavioral Fixture",
        "",
        "> Generated from actual Ghidra reference-manager snapshots around the target analyzer.",
        "",
        "## Input",
        "",
        f"- **Executable:** `{input_path.name}`",
        f"- **Executable bytes:** `{input_path.stat().st_size}`",
        "",
        "## Analysis Configuration",
        "",
        "| Enabled boolean option |",
        "| --- |",
    ]
    lines.extend(f"| `{name}` |" for name in enabled)
    lines.extend(["", "## Before target analysis"])
    lines.extend(render_reference_rows("References visible before target analysis", before, "Pre-existing disassembler reference"))
    lines.extend(["", "## After target analysis"])
    lines.extend(render_reference_rows("References visible after target analysis", after, "Post-target reference state"))
    lines.extend(["", "## Delta", "", "The delta is keyed by source, target, operand, and reference type; a changed Ghidra source is reported as changed rather than silently merged.", "", "| Change | Source | Target | Operand | Type | Before source | After source |", "| --- | --- | --- | --- | --- | --- | --- |"])
    for row in added:
        source, target, operand, kind, source_kind = row
        lines.append(f"| Added | `0x{source:016X}` | `0x{target:016X}` | `{operand}` | `{kind}` | | `{source_kind}` |")
    for row in removed:
        source, target, operand, kind, source_kind = row
        lines.append(f"| Removed | `0x{source:016X}` | `0x{target:016X}` | `{operand}` | `{kind}` | `{source_kind}` | |")
    for before_row, after_row in changed:
        source, target, operand, kind, before_source = before_row
        after_source = after_row[4]
        lines.append(f"| Changed | `0x{source:016X}` | `0x{target:016X}` | `{operand}` | `{kind}` | `{before_source}` | `{after_source}` |")
    if not added and not removed and not changed:
        lines.append("| _(none)_ | | | | | | |")
    lines.extend(
        [
            "",
            "## Referenced ASCII string Listing effect",
            "",
            "`Reference` enables ASCII string references by default. This fixture row records the exact data extent it creates before any separate `ASCII Strings` analyzer runs.",
            "",
            "| Phase | Address | End | Length | Data type | Value |",
            "| --- | --- | --- | ---: | --- | --- |",
        ]
    )
    for phase, rows in (("Before", before_strings), ("After", after_strings)):
        selected = [row for row in rows if row["value"] == "reference-fixture"]
        if selected:
            lines.extend(
                f"| {phase} | `{row['address']}` | `{row['end_address']}` | {row['length']} | `{row['data_type']}` | `{row['value']}` |"
                for row in selected
            )
        else:
            lines.append(f"| {phase} | _(not defined)_ | | | | |")
    lines.extend(
        [
            "",
            "## Referenced UTF-16 string Listing effect",
            "",
            "`Reference` also enables Unicode String References by default. The fixture's `unicode-fixture` row records the exact two-byte-unit extent.",
            "",
            "| Phase | Address | End | Length | Data type | Value |",
            "| --- | --- | --- | ---: | --- | --- |",
        ]
    )
    for phase, rows in (("Before", before_strings), ("After", after_strings)):
        selected = [row for row in rows if row["value"] == "unicode-fixture"]
        if selected:
            lines.extend(
                f"| {phase} | `{row['address']}` | `{row['end_address']}` | {row['length']} | `{row['data_type']}` | `{row['value']}` |"
                for row in selected
            )
        else:
            lines.append(f"| {phase} | _(not defined)_ | | | | |")
    lines.extend(
        [
            "",
            "## Overlapping instruction-reference candidate",
            "",
            "Two disassembled reads target the base and byte offset eight of one literal. `Reference` should see both incoming edges before deciding whether the base is a standalone string.",
            "",
            "| Phase | Address | End | Length | Value |",
            "| --- | --- | --- | ---: | --- |",
        ]
    )
    overlap_values = {"prefix--interior-reference-probe", "interior-reference-probe"}
    for phase, rows in (("Before", before_strings), ("After", after_strings)):
        selected = [row for row in rows if row["value"] in overlap_values]
        if selected:
            lines.extend(
                f"| {phase} | `{row['address']}` | `{row['end_address']}` | {row['length']} | `{row['value']}` |"
                for row in selected
            )
        else:
            lines.append(f"| {phase} | _(neither candidate defined)_ | | | |")
    lines.extend(
        [
            "",
            "## Strings referenced only by pointer-table data",
            "",
            "These four literals have no instruction reference in the fixture. Their Listing extents show whether `Reference` visits references sourced by data code units before a later standalone `ASCII Strings` pass.",
            "",
            "| Phase | Address | End | Length | Value |",
            "| --- | --- | ---: | ---: | --- |",
        ]
    )
    for phase, rows in (("Before", before_strings), ("After", after_strings)):
        selected = [row for row in rows if row["value"].startswith("pointer-table-")]
        if selected:
            lines.extend(
                f"| {phase} | `{row['address']}` | `{row['end_address']}` | {row['length']} | `{row['value']}` |"
                for row in selected
            )
        else:
            lines.append(f"| {phase} | _(not defined)_ | | | |")
    lines.extend(
        [
            "",
            "## Strings referenced by writable pointer-table data",
            "",
            "These literals are referenced only from the exported pointer table in writable `.data`; the source cells are not instruction operands.",
            "",
            "| Phase | Address | End | Length | Value |",
            "| --- | --- | --- | ---: | --- |",
        ]
    )
    for phase, rows in (("Before", before_strings), ("After", after_strings)):
        selected = [row for row in rows if row["value"].startswith("writable-table-")]
        if selected:
            lines.extend(
                f"| {phase} | `{row['address']}` | `{row['end_address']}` | {row['length']} | `{row['value']}` |"
                for row in selected
            )
        else:
            lines.append(f"| {phase} | _(not defined)_ | | | |")
    lines.extend(["", "### Pointer-table Listing facts", "", "```json"])
    lines.append(
        json.dumps(
            {
                "read_only": {"before": before_pointer_table, "after": after_pointer_table},
                "writable": {"before": before_writable_pointer_table, "after": after_writable_pointer_table},
            },
            indent=2,
        )
    )
    lines.append("```")
    lines.extend(
        [
            "",
            "### Literal storage facts",
            "",
            "```json",
            json.dumps({"before": before_literal, "after": after_literal}, indent=2),
            "```",
        ]
    )
    lines.extend(
        [
            "",
            "## Unscoped data-reference callback scope",
            "",
            "After normal CTA plus Reference analysis, the harness adds one synthetic pointer Data unit outside every address table. It sends no auto-analysis `codeDefined` notification for that cell. An empty Reference callback leaves the target undefined; a callback whose address set contains the pointer source creates the string.",
            "",
            "```json",
            json.dumps(unscoped_probe, indent=2),
            "```",
        ]
    )
    lines.extend([
        "",
        "### Delta conclusion",
        "",
        f"- **References before target analysis:** `{len(before)}`.",
        f"- **References after target analysis:** `{len(after)}`.",
        f"- **References added:** `{len(added)}`; removed: `{len(removed)}`; changed: `{len(changed)}`.",
        "- `DEFAULT` rows present in both snapshots are loader/disassembler artifacts, not Reference-analyzer deltas.",
    ])
    return "\n".join(lines).rstrip() + "\n"


def main() -> int:
    """Run the isolated analysis and cleanly save and close its temporary project."""
    fixture_dir = Path(__file__).resolve().parent
    input_path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else fixture_dir / "test_reference.exe"
    output_path = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else fixture_dir / "test_reference.md"
    if not input_path.is_file():
        print(f"ERROR: executable does not exist: {input_path}", file=sys.stderr)
        return 2
    import pyghidra
    pyghidra.start()
    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_reference_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "reference", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        enabled = configure_analysis(project, program)
        if enabled != ["Create Address Tables", ANALYZER_NAME]:
            raise RuntimeError(f"Unexpected enabled analysis options: {enabled}")
        before = references(program)
        before_strings = fixture_strings(program)
        before_literal = fixture_literal_state(program)
        before_pointer_table = pointer_table_state(program)
        before_writable_pointer_table = pointer_table_state(program, "reference_writable_pointer_table")
        if not before_writable_pointer_table.get("found") or not before_writable_pointer_table.get("writable"):
            raise RuntimeError("The exported writable pointer-table fixture did not land in writable memory")
        project.analyze(program)
        after = references(program)
        after_strings = fixture_strings(program)
        after_literal = fixture_literal_state(program)
        after_pointer_table = pointer_table_state(program)
        after_writable_pointer_table = pointer_table_state(program, "reference_writable_pointer_table")
        overlap_values = {"prefix--interior-reference-probe", "interior-reference-probe"}
        overlap_after = [row for row in after_strings if row["value"] in overlap_values]
        if any(row["value"] == "prefix--interior-reference-probe" for row in overlap_after):
            raise RuntimeError("Reference claimed a table target despite an instruction reference into its interior")
        if not any(row["value"] == "interior-reference-probe" for row in overlap_after):
            raise RuntimeError("Reference failed to preserve the independent interior string candidate")
        if len(after_pointer_table["cells"]) != 5:
            raise RuntimeError("Ghidra did not retain the five-entry pointer table including the overlap target")
        unscoped_probe = probe_unscoped_data_reference_callback(program)
        project.save(program)
        output_path.write_text(
            render(input_path, enabled, before, after, before_strings, after_strings, before_literal, after_literal,
                   before_pointer_table, after_pointer_table, before_writable_pointer_table,
                   after_writable_pointer_table, unscoped_probe),
            encoding="utf-8",
            newline="\n",
        )
        print(f"[+] Wrote {output_path}")
    except Exception as error:
        print(f"ERROR: Reference analysis failed: {error}", file=sys.stderr)
        return 1
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
