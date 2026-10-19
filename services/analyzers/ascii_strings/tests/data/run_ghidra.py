#!/usr/bin/env python3
"""Generate the behavioral report for the ASCII Strings fixture."""

from __future__ import annotations

import argparse
import shutil
import sys
import tempfile
from pathlib import Path


ANALYZER_NAME = "ASCII Strings"
DEPENDENCIES: tuple[str, ...] = ()
POSITIVE_SYMBOLS = ("ascii_welcome", "ascii_protocol", "ascii_alignment_probe", "ascii_wide_text")
NEGATIVE_SYMBOLS = ("ascii_short", "ascii_unterminated", "ascii_non_ascii")


def address_text(address) -> str:
    """Render an address as a stable image-relative hexadecimal offset."""
    return f"0x{int(address.getOffset()):016X}"


def configure_analysis(project, program) -> list[str]:
    """Toggle only root analyzer switches and preserve nested analyzer settings.

    Args:
        project: Project whose analyzer enablement options will be changed.
        program: Imported fixture whose analysis options are being configured.

    Returns:
        Sorted names of enabled root analyzers.
    """
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    wanted = {ANALYZER_NAME, *DEPENDENCIES}
    for name in options.getOptionNames():
        rendered_name = str(name)
        # Analyzer-owned booleans such as "Create Strings Containing References" are nested and must keep Ghidra's defaults.
        if "." not in rendered_name and options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, rendered_name in wanted)
    return sorted(
        str(name)
        for name in options.getOptionNames()
        if "." not in str(name)
        and options.getType(name) == OptionType.BOOLEAN_TYPE
        and options.getBoolean(name, False)
    )


def string_option_facts(project, program) -> dict[str, object]:
    """Read the effective Ghidra string thresholds so alignment results have reproducible settings.

    Args:
        project: Project whose analysis options supplied the analyzer configuration.
        program: Imported fixture whose analyzer options are being inspected.

    Returns:
        The effective minimum length, termination gate, and start/end alignments.
    """
    options = project.getAnalysisOptions(program).getOptions(ANALYZER_NAME)
    return {
        "minimum_length": str(options.getValueAsString("Minimum String Length")),
        "require_null_termination": bool(options.getBoolean("Require Null Termination", True)),
        "start_alignment": str(options.getValueAsString("String Start Alignment")),
        "end_alignment": int(options.getInt("String end alignment", 4)),
        "create_strings_containing_existing_strings": bool(
            options.getBoolean("Create Strings Containing Existing Strings", True)
        ),
        "create_strings_containing_references": bool(
            options.getBoolean("Create Strings Containing References", True)
        ),
        "search_only_accessible_memory_blocks": bool(
            options.getBoolean("Search Only in Accessible Memory Blocks", True)
        ),
    }


def fixture_symbol(program, name):
    """Find one exported fixture symbol by its stable C-linkage name."""
    return next(iter(program.getSymbolTable().getGlobalSymbols(name)), None)


def create_alignment_barrier(program):
    """Place defined data in the protocol string's alignment bytes to test Ghidra's range boundary.

    Args:
        program: Imported fixture whose Listing receives the one-byte barrier before analysis.

    Returns:
        Address of the defined byte occupying the first candidate padding byte.

    Raises:
        RuntimeError: If the exported protocol-string symbol is absent.
    """
    from ghidra.program.model.data import ByteDataType

    symbol = fixture_symbol(program, "ascii_protocol")
    if symbol is None:
        raise RuntimeError("Fixture symbol was not imported: ascii_protocol")
    # The terminating NUL follows the 52 visible bytes; the next zero byte is the first possible pad byte.
    padding_start = symbol.getAddress().add(len("Ghidra ASCII string analysis discovers readable data") + 1)
    program.getListing().createData(padding_start, ByteDataType.dataType)
    return padding_start


def fixture_string_facts(program):
    """Extract only data at exported positive/negative fixture symbols."""
    rows = []
    listing = program.getListing()
    for expected, names in (("positive", POSITIVE_SYMBOLS), ("negative", NEGATIVE_SYMBOLS)):
        for name in names:
            symbol = fixture_symbol(program, name)
            if symbol is None:
                raise RuntimeError(f"Fixture symbol was not imported: {name}")
            address = symbol.getAddress()
            data = listing.getDataAt(address)
            defined = data is not None and data.isDefined()
            data_type = str(data.getDataType()) if defined else "undefined"
            data_type_name = str(data.getDataType().getName()).lower() if defined else ""
            is_string = defined and ("string" in data_type_name or "unicode" in data_type_name)
            value = str(data.getValue()) if is_string else ""
            end = int(data.getMaxAddress().getOffset()) if defined else int(address.getOffset())
            rows.append((expected, name, int(address.getOffset()), end, defined, data_type, value, is_string))
    return sorted(rows, key=lambda row: row[2])


def alignment_probe_padding_state(program) -> dict[str, object]:
    """Capture the byte and Listing unit immediately after the isolated probe terminator.

    Args:
        program: Imported or analyzed fixture whose Listing and memory are inspected.

    Returns:
        The candidate padding byte and its current code-unit type/defined state.
    """
    from ghidra.program.model.listing import Data

    symbol = fixture_symbol(program, "ascii_alignment_probe")
    if symbol is None:
        raise RuntimeError("Fixture symbol was not imported: ascii_alignment_probe")
    padding_address = symbol.getAddress().add(len("Ghidra") + 1)
    unit = program.getListing().getCodeUnitContaining(padding_address)
    state: dict[str, object] = {
        "address": address_text(padding_address),
        "byte": f"0x{program.getMemory().getByte(padding_address) & 0xFF:02X}",
    }
    if unit is None:
        state["unit"] = "none"
    elif isinstance(unit, Data):
        state["unit"] = "Data"
        state["defined"] = bool(unit.isDefined())
        state["datatype"] = str(unit.getDataType().getName())
        state["unit_start"] = address_text(unit.getAddress())
        state["unit_end"] = address_text(unit.getMaxAddress())
    else:
        state["unit"] = type(unit).__name__
        state["unit_start"] = address_text(unit.getAddress())
        state["unit_end"] = address_text(unit.getMaxAddress())
    return state


def delta_section(before, after) -> list[str]:
    """Describe fixture-string rows added, removed, or changed by analysis."""
    before_map = {row[1]: row for row in before}
    after_map = {row[1]: row for row in after}
    added = [after_map[key] for key in sorted(set(after_map) - set(before_map))]
    removed = [before_map[key] for key in sorted(set(before_map) - set(after_map))]
    changed = [
        (before_map[key], after_map[key])
        for key in sorted(set(before_map) & set(after_map))
        if before_map[key] != after_map[key]
    ]
    if not added and not removed and not changed:
        return ["## Delta", "", "No changes observed", ""]

    def row_text(row) -> str:
        """Render one string-fact row for the delta evidence."""
        expected, name, address, end, defined, data_type, value, is_string = row
        return f"`{expected}` `{name}` at `0x{address:016X}`: `{defined}`, `{data_type}`, `{value}`, `{is_string}`"

    lines = ["## Delta", "", "**Added rows**", ""]
    if added:
        lines.extend(f"- {row_text(row)}" for row in added)
    else:
        lines.append("- None")
    lines.extend(["", "**Removed rows**", ""])
    if removed:
        lines.extend(f"- {row_text(row)}" for row in removed)
    else:
        lines.append("- None")
    lines.extend(["", "**Changed rows**", ""])
    if changed:
        lines.extend(f"- Before {row_text(old)}; after {row_text(new)}" for old, new in changed)
    else:
        lines.append("- None")
    lines.append("")
    return lines


def string_table(rows):
    """Render the complete fixture-owned string snapshot as Markdown rows."""
    return [
        f"| `{expected}` | `0x{address:016X}` | `0x{end:016X}` | `{str(defined).lower()}` | `{data_type}` | `{value}` | `{str(is_string).lower()}` |"
        for expected, name, address, end, defined, data_type, value, is_string in rows
    ]


def write_report(
    output_path: Path,
    input_path: Path,
    enabled: list[str],
    before,
    after,
    alignment_barrier,
    string_options,
    padding_before,
    padding_after,
) -> None:
    """Write the generated behavioral report for string matches and the alignment boundary.

    Args:
        output_path: Destination Markdown file.
        input_path: Executable fixture analyzed by Ghidra.
        enabled: Boolean analyzers enabled for the temporary project.
        before: Fixture symbol facts captured before target analysis.
        after: Fixture symbol facts captured after target analysis.
        alignment_barrier: Optional address of the pre-defined byte that limits protocol string padding.
        string_options: Effective Ghidra string settings read from the selected analyzer.
        padding_before: Candidate alignment byte state immediately before analysis.
        padding_after: Candidate alignment byte state immediately after analysis.
    """
    lines = [
        "# ASCII Strings Behavioral Fixture",
        "",
        "> Generated automatically with PyGhidra.",
        "",
        "## Input",
        "",
        f"- **File:** `{input_path.name}`",
        f"- **File size:** `{input_path.stat().st_size}` bytes",
        "",
        "## Analysis Configuration",
        "",
        f"- **Enabled boolean analyzers:** `{', '.join(enabled)}`",
        f"- **Minimum string length:** `{string_options['minimum_length']}`",
        f"- **Require null termination:** `{str(string_options['require_null_termination']).lower()}`",
        f"- **String start alignment:** `{string_options['start_alignment']}`",
        f"- **String end alignment:** `{string_options['end_alignment']}`",
        f"- **Create strings containing existing strings:** `{str(string_options['create_strings_containing_existing_strings']).lower()}`",
        f"- **Create strings containing references:** `{str(string_options['create_strings_containing_references']).lower()}`",
        f"- **Search only accessible memory blocks:** `{str(string_options['search_only_accessible_memory_blocks']).lower()}`",
        f"- **Defined alignment barrier:** `{address_text(alignment_barrier) if alignment_barrier is not None else 'none'}`",
        "",
        "## Isolated end-alignment probe",
        "",
        f"- **Candidate padding before analysis:** `{padding_before}`",
        f"- **Candidate padding after analysis:** `{padding_after}`",
        "",
        "## Before target analysis",
        "",
        "| Expected | Address | End | Defined | Data type | Value | Accepted as string |",
        "| --- | --- | --- | --- | --- | --- | --- |",
    ]
    lines.extend(string_table(before))
    lines.extend([
        "",
        "## After target analysis",
        "",
        "| Expected | Address | End | Defined | Data type | Value | Accepted as string |",
        "| --- | --- | --- | --- | --- | --- | --- |",
    ])
    lines.extend(string_table(after))
    lines.extend([""] + delta_section(before, after))
    lines.extend([
        "## Fixture-Owned Strings Created",
        "",
        "| Symbol | Start | End | Data type | Value |",
        "| --- | --- | --- | --- | --- |",
    ])
    positive = [row for row in after if row[0] == "positive" and row[7]]
    for _, name, address, end, _, data_type, value, _ in positive:
        lines.append(f"| `{name}` | `0x{address:016X}` | `0x{end:016X}` | `{data_type}` | `{value}` |")
    negatives = [row for row in after if row[0] == "negative"]
    lines.extend([
        "",
        "## Negative Controls",
        "",
        "| Symbol | Address | Defined data | Data type | Accepted as ASCII string |",
        "| --- | --- | --- | --- | --- |",
    ])
    lines.extend(
        f"| `{name}` | `0x{address:016X}` | `{str(defined).lower()}` | `{data_type}` | `{str(is_string).lower()}` |"
        for _, name, address, _, defined, data_type, _, is_string in negatives
    )
    lines.extend([
        "",
        f"- **Fixture-owned strings created:** `{len(positive)}`.",
        f"- **Negative controls retained:** `{len(negatives)}`.",
        "- PE metadata, import names, and unrelated initialized text are excluded by symbol ownership rather than mistaken for fixture discoveries.",
        "",
    ])
    output_path.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def main() -> int:
    """Create, analyze, report, and close a temporary Ghidra project for the ASCII fixture.

    Returns:
        Process exit status; zero means the configured positive and negative controls passed.

    Raises:
        RuntimeError: If import, analyzer setup, or fixture assertions fail.
    """
    fixture_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description="Run the focused Ghidra ASCII Strings fixture.")
    parser.add_argument("input", nargs="?", type=Path, default=fixture_dir / "test_ascii_strings.exe")
    parser.add_argument("output", nargs="?", type=Path, default=fixture_dir / "test_ascii_strings.md")
    parser.add_argument(
        "--define-alignment-barrier",
        action="store_true",
        help="Define a byte in ascii_protocol's end padding to test a Listing conflict.",
    )
    arguments = parser.parse_args(sys.argv[1:])
    input_path = arguments.input.resolve()
    output_path = arguments.output.resolve()
    if not input_path.is_file():
        print(f"Input file does not exist: {input_path}", file=sys.stderr)
        return 2

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_ascii_strings_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "ascii_strings", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the fixture executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.save(imported)
        project.close()
        project = GhidraProject.openProject(str(project_parent), "ascii_strings", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the saved fixture program")
        enabled = configure_analysis(project, program)
        if ANALYZER_NAME not in enabled:
            raise RuntimeError(f"Target analyzer was not enabled: {enabled}")
        alignment_barrier = create_alignment_barrier(program) if arguments.define_alignment_barrier else None
        effective_string_options = string_option_facts(project, program)
        # The default run matches a clean Listing; the optional barrier isolates conflict handling.
        before = fixture_string_facts(program)
        padding_before = alignment_probe_padding_state(program)
        project.analyze(program)
        after = fixture_string_facts(program)
        padding_after = alignment_probe_padding_state(program)
        if not all(row[7] for row in after if row[0] == "positive"):
            raise RuntimeError(f"Not all positive fixture strings were created: before={before}, after={after}")
        if any(row[7] for row in after if row[0] == "negative"):
            raise RuntimeError(f"A negative fixture string was accepted: before={before}, after={after}")
        write_report(
            output_path,
            input_path,
            enabled,
            before,
            after,
            alignment_barrier,
            effective_string_options,
            padding_before,
            padding_after,
        )
        project.save(program)
        print(f"[+] Wrote {output_path}")
    finally:
        if project is not None:
            if "program" in locals():
                project.save(program)
                project.close(program)
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
