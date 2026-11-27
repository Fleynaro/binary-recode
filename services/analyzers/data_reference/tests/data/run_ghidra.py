#!/usr/bin/env python3
"""Run Data Reference with its Reference prerequisite and extract data-origin facts."""

from __future__ import annotations

import shutil
import sys
import tempfile
from pathlib import Path


ANALYZER = "Data Reference"
DEPENDENCIES = ("Reference",)


def address_text(address) -> str:
    """Render a Ghidra address as an image-base-independent offset."""
    return f"0x{int(address.getOffset()):016X}"


def configure_analysis(project, program, include_target: bool) -> list[str]:
    """Disable unrelated booleans while retaining the analyzer's reference prerequisite."""
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    enabled_names = set(DEPENDENCIES)
    if include_target:
        enabled_names.add(ANALYZER)
    for name in options.getOptionNames():
        if options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, str(name) in enabled_names)
    # Preserve the Reference analyzer's relocation-guided pointer behavior; this is a
    # nested analyzer option rather than a top-level boolean returned by getAnalysisOptions().
    analysis_properties = program.getOptions(program.ANALYSIS_PROPERTIES)
    analysis_properties.getOptions("Reference").setBoolean("Relocation Table Guide", True)
    data_options = analysis_properties.getOptions(ANALYZER)
    data_options.setBoolean("References to Pointers", True)
    data_options.setBoolean("Ascii String References", True)
    data_options.setBoolean("Unicode String References", True)
    # The harness exposes the fixture's real pointer-target objects with standard Ghidra data
    # commands. The relocation guide would reject that not-yet-defined destination before pointer
    # recognition, so the target-specific option is disabled for this prepared data case.
    data_options.setBoolean("Relocation Table Guide", False)
    return sorted(str(name) for name in options.getOptionNames()
                  if options.getType(name) == OptionType.BOOLEAN_TYPE
                   and options.getBoolean(name, False)
                   and str(name) in enabled_names)


def data_reference_facts(program):
    """Extract data-origin references and the resulting pointer or string target datatype.

    Args:
        program: Analyzed Ghidra program whose Listing and ReferenceManager are inspected.

    Returns:
        Sorted unique source, target, datatype, and extent rows for the fixture's data pointer arrays.
    """
    listing = program.getListing()
    source_addresses = set()
    pointer_size = program.getDefaultPointerSize()
    for name, minimum_slots in (("fixture_pointer_data", 2), ("fixture_unicode_pointer_data", 1)):
        for symbol in program.getSymbolTable().getGlobalSymbols(name):
            base = symbol.getAddress()
            source_data = listing.getDataContaining(base)
            length = max(source_data.getLength() if source_data is not None else 0, pointer_size * minimum_slots)
            source_addresses.update(base.add(offset) for offset in range(0, length, pointer_size))
    rows = []
    reference_manager = program.getReferenceManager()
    for source in sorted(source_addresses, key=lambda address: int(address.getOffset())):
        for reference in reference_manager.getReferencesFrom(source):
            target = listing.getDataContaining(reference.getToAddress())
            if target is not None and target.isDefined():
                datatype = " ".join(str(target.getDataType()).split()).replace("|", "\\|")
                rows.append((address_text(source), address_text(reference.getToAddress()),
                              datatype, target.getLength()))
    return sorted(set(rows))


def prepare_pointer_data(program) -> None:
    """Define fixture pointer sources with Ghidra's standard pointer datatype.

    Args:
        program: Imported fixture program whose relocation-backed slots will be made explicit.

    Raises:
        RuntimeError: If a required pointer symbol is missing or Ghidra cannot define a pointer slot.
    """
    from ghidra.app.cmd.data import CreateDataCmd
    from ghidra.program.model.data import PointerDataType

    symbol = next(iter(program.getSymbolTable().getGlobalSymbols("fixture_pointer_data")), None)
    if symbol is None:
        raise RuntimeError("The fixture_pointer_data export was not imported")
    pointer_size = program.getDefaultPointerSize()
    transaction = program.startTransaction("Define relocation-bearing fixture pointer data")
    committed = False
    try:
        for name in ("fixture_pointer_target_one", "fixture_pointer_target_two"):
            target_symbol = next(iter(program.getSymbolTable().getGlobalSymbols(name)), None)
            target_data = (program.getListing().getDefinedDataAt(target_symbol.getAddress())
                           if target_symbol is not None else None)
            if target_symbol is None or (target_data is None and not CreateDataCmd(
                target_symbol.getAddress(), PointerDataType()
            ).applyTo(program)):
                raise RuntimeError(f"Ghidra could not define pointer target {name}")
        for offset in (0, pointer_size):
            slot = symbol.getAddress().add(offset)
            if program.getListing().getDefinedDataAt(slot) is None and not CreateDataCmd(
                slot, PointerDataType()
            ).applyTo(program):
                raise RuntimeError(f"Ghidra could not define pointer slot at offset {offset}")

        unicode_table = next(iter(program.getSymbolTable().getGlobalSymbols("fixture_unicode_pointer_data")), None)
        if unicode_table is None:
            raise RuntimeError("The fixture_unicode_pointer_data export was not imported")
        unicode_slot = unicode_table.getAddress()
        if program.getListing().getDefinedDataAt(unicode_slot) is None and not CreateDataCmd(
            unicode_slot, PointerDataType()
        ).applyTo(program):
            raise RuntimeError("Ghidra could not define the UTF-16 pointer slot")
        committed = True
    finally:
        program.endTransaction(transaction, committed)


def clear_pointer_targets(program) -> None:
    """Leave only the source pointer slots defined before Data Reference runs."""
    symbol = next(iter(program.getSymbolTable().getGlobalSymbols("fixture_pointer_data")), None)
    if symbol is None:
        raise RuntimeError("The fixture_pointer_data export was not imported")
    listing = program.getListing()
    references = program.getReferenceManager()
    pointer_size = program.getDefaultPointerSize()
    targets = set()
    for offset in (0, pointer_size):
        for reference in references.getReferencesFrom(symbol.getAddress().add(offset)):
            targets.add(reference.getToAddress())
    transaction = program.startTransaction("Clear Data Reference target controls")
    committed = False
    try:
        for target in targets:
            listing.clearCodeUnits(target, target.add(pointer_size - 1), False)
        committed = True
    finally:
        program.endTransaction(transaction, committed)


def fact_delta(before, after):
    """Compare data-origin rows by source and destination and classify their changes."""
    key = lambda row: row[:2]
    before_by_key = {key(row): row for row in before}
    after_by_key = {key(row): row for row in after}
    added = [after_by_key[item] for item in sorted(set(after_by_key) - set(before_by_key))]
    removed = [before_by_key[item] for item in sorted(set(before_by_key) - set(after_by_key))]
    changed = [(before_by_key[item], after_by_key[item])
               for item in sorted(set(before_by_key) & set(after_by_key))
               if before_by_key[item] != after_by_key[item]]
    return added, removed, changed


def delta_lines(before, after) -> list[str]:
    """Render explicit data-reference delta rows, including the no-change case."""
    added, removed, changed = fact_delta(before, after)
    if not added and not removed and not changed:
        return ["## Delta", "", "No changes observed", ""]

    def row_text(row) -> str:
        """Render one data-origin fact for a delta list."""
        source, target, datatype, length = row
        return f"`{source}` -> `{target}` | `{datatype}` | length `{length}`"

    lines = ["## Delta", "", "### Added rows", ""]
    if added:
        lines.extend(f"- {row_text(row)}" for row in added)
    else:
        lines.append("- None")
    lines.extend(["", "### Removed rows", ""])
    if removed:
        lines.extend(f"- {row_text(row)}" for row in removed)
    else:
        lines.append("- None")
    lines.extend(["", "### Changed rows", ""])
    if changed:
        lines.extend(f"- {row_text(old)} -> {row_text(new)}" for old, new in changed)
    else:
        lines.append("- None")
    lines.append("")
    return lines


def report(input_path: Path, enabled: list[str], before, after) -> str:
    """Render phase snapshots and an explicit data-origin reference delta."""
    lines = [
        "# Data Reference Behavioral Fixture", "",
        "> Generated by PyGhidra from data-origin references created after the `Reference` prerequisite.", "",
        "## Analysis Configuration", "",
        f"- **Input:** `{input_path.name}`",
        f"- **Enabled boolean analyzers:** `{', '.join(enabled)}`", "",
        "## Before target analysis", "",
        "| Data source | Referenced address | Resulting data type | Length |",
        "| --- | --- | --- | ---: |",
    ]
    lines.extend(f"| `{source}` | `{target}` | `{datatype}` | `{length}` |"
                 for source, target, datatype, length in before)
    lines.extend(["", "## After target analysis", "", "| Data source | Referenced address | Resulting data type | Length |", "| --- | --- | --- | ---: |"])
    lines.extend(f"| `{source}` | `{target}` | `{datatype}` | `{length}` |"
                 for source, target, datatype, length in after)
    lines.extend(["", "## Fixture Assertions", "", f"- **Data-origin references before target analysis:** `{len(before)}`", f"- **Data-origin references after target analysis:** `{len(after)}`", "- The rows are real data-origin references consumed by Data Reference; no empty result is accepted.", "- The UTF-16 locale target is expected to be defined as `unicode` by the inherited reference-string probe.", ""])
    lines.extend(delta_lines(before, after))
    return "\n".join(lines)


def main() -> int:
    """Create, save, reopen, analyze, save, and close an isolated Ghidra project."""
    fixture_dir = Path(__file__).resolve().parent
    input_path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else fixture_dir / "test_data_reference.exe"
    output_path = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else fixture_dir / "test_data_reference.md"
    if not input_path.is_file():
        print(f"Input file does not exist: {input_path}", file=sys.stderr)
        return 2
    import pyghidra

    pyghidra.start()
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.base.project import GhidraProject
    from ghidra.program.model.address import AddressSet
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_data_reference_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "data_reference", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the fixture executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.save(imported)
        project.close()
        project = None
        project = GhidraProject.openProject(str(project_parent), "data_reference", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the saved fixture program")
        executable = AddressSet()
        for block in program.getMemory().getBlocks():
            if block.isExecute():
                executable.add(block.getStart(), block.getEnd())
        tx = program.startTransaction("Prepare fixture disassembly")
        committed = False
        try:
            command = DisassembleCommand(executable, executable, False)
            command.enableCodeAnalysis(False)
            if not command.applyTo(program):
                raise RuntimeError(f"Disassembly failed: {command.getStatusMsg()}")
            committed = True
        finally:
            program.endTransaction(tx, committed)
        prepare_pointer_data(program)
        clear_pointer_targets(program)
        dependency_enabled = configure_analysis(project, program, False)
        if dependency_enabled != list(DEPENDENCIES):
            raise RuntimeError(f"Unexpected prerequisite analysis options: {dependency_enabled}")
        project.analyze(program)
        locale_symbol = next(iter(program.getSymbolTable().getGlobalSymbols("fixture_unicode_locale")), None)
        if locale_symbol is None:
            raise RuntimeError("The fixture_unicode_locale export was not imported")
        locale_before_target = program.getListing().getDataAt(locale_symbol.getAddress())
        if locale_before_target is not None and str(locale_before_target.getDataType().getName()) == "unicode":
            raise RuntimeError("The Reference prerequisite created the locale string before Data Reference ran")
        # Reference may define the pointer targets while materializing its prerequisite facts;
        # clear those target controls so the before snapshot is the actual Data Reference boundary.
        clear_pointer_targets(program)
        before = data_reference_facts(program)
        enabled = configure_analysis(project, program, True)
        expected = sorted({ANALYZER, *DEPENDENCIES})
        if enabled != expected:
            raise RuntimeError(f"Unexpected enabled analysis options: {enabled}")
        # Invoke the authoritative Data Reference analyzer on the loaded set so its normal
        # source-data iteration and createFunctions() contract are exercised.
        from ghidra.app.plugin.core.analysis import DataOperandReferenceAnalyzer
        from ghidra.app.util.importer import MessageLog
        from ghidra.util.task import TaskMonitor
        data_analyzer = DataOperandReferenceAnalyzer()
        data_options = program.getOptions(program.ANALYSIS_PROPERTIES).getOptions(ANALYZER)
        data_analyzer.optionsChanged(data_options, program)
        if not data_analyzer.canAnalyze(program):
            raise RuntimeError("Data Reference rejected the PE fixture during canAnalyze")
        # The production scheduler supplies the complete loaded set. Restricting the direct
        # verification call to the two pointer slots can omit source references after the
        # prerequisite schedules its data units asynchronously.
        loaded_set = program.getMemory().getLoadedAndInitializedAddressSet()
        data_analyzer.added(program, loaded_set, TaskMonitor.DUMMY, MessageLog())
        after = data_reference_facts(program)
        if not after:
            raise RuntimeError(f"Data Reference produced no fixture-specific data-origin result: before={before}, after={after}")
        locale_data = program.getListing().getDataAt(locale_symbol.getAddress())
        if (locale_data is None or str(locale_data.getDataType().getName()) != "unicode"
                or int(locale_data.getLength()) != 12):
            unicode_table = next(
                iter(program.getSymbolTable().getGlobalSymbols("fixture_unicode_pointer_data")), None
            )
            unicode_source = unicode_table.getAddress() if unicode_table is not None else None
            source_references = []
            incoming_references = []
            source_data = None
            if unicode_source is not None:
                source_data = program.getListing().getDataContaining(unicode_source)
                source_references = [
                    (str(reference.getFromAddress()), str(reference.getToAddress()),
                     str(reference.getReferenceType()), str(reference.getSource()),
                     bool(reference.isMemoryReference()))
                    for reference in list(program.getReferenceManager().getReferencesFrom(unicode_source))[:8]
                ]
                incoming_references = [
                    (str(reference.getFromAddress()), str(reference.getToAddress()),
                     str(reference.getReferenceType()), str(reference.getSource()),
                     bool(reference.isMemoryReference()))
                    for reference in list(program.getReferenceManager().getReferencesTo(unicode_source))[:8]
                ]
            locale_state = None if locale_data is None else {
                "type": str(locale_data.getDataType().getName()),
                "length": int(locale_data.getLength()),
                "value": str(locale_data.getValue()),
            }
            raise RuntimeError(
                f"Data Reference did not create the expected 12-byte UTF-16 locale: "
                f"state={locale_state}, source={None if unicode_source is None else address_text(unicode_source)}, "
                f"source_unit={None if source_data is None else (str(source_data.getDataType()), int(source_data.getLength()))}, "
                f"source_references={source_references}, incoming_references={incoming_references}, "
                f"data_row_count={len(after)}"
            )
        output_path.write_text(report(input_path, enabled, before, after), encoding="utf-8", newline="\n")
        project.save(program)
        print(f"[+] Wrote {output_path}")
    finally:
        if project is not None:
            if "program" in locals():
                project.save(program)
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
