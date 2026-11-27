#!/usr/bin/env python3
"""Generate the behavioral report for the Aggressive Instruction Finder fixture."""

from __future__ import annotations

import shutil
import sys
import tempfile
from pathlib import Path


ANALYZER_NAME = "Aggressive Instruction Finder"
DEPENDENCIES: tuple[str, ...] = ()
TARGET_NAME = "aggressive_candidate"


def configure_analysis(project, program) -> list[str]:
    """Disable unrelated boolean analyzers and enable the heuristic target explicitly."""
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    wanted = {ANALYZER_NAME, *DEPENDENCIES}
    for name in options.getOptionNames():
        if options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, str(name) in wanted)
    options.setBoolean(ANALYZER_NAME + ".Create Analysis Bookmarks", True)
    return sorted(str(name) for name in options.getOptionNames() if options.getType(name) == OptionType.BOOLEAN_TYPE and options.getBoolean(name, False))


def find_target(program, target_name: str):
    """Find the named exported candidate so the fixture can remove only its current Listing definition.

    @param program Ghidra program whose symbol table and function manager contain the fixture candidate.
    @param target_name Exported function name whose code is prepared as undefined for the AIF callback.
    @return The candidate Function created or found at its exported entry.
    @raises RuntimeError When no function can be associated with the requested export.
    """
    symbols = program.getSymbolTable().getAllSymbols(True)
    names = []
    while symbols.hasNext():
        symbol = symbols.next()
        names.append(str(symbol.getName(False)))
        if str(symbol.getName(False)) == target_name:
            function = program.getFunctionManager().getFunctionAt(symbol.getAddress())
            if function is None:
                from ghidra.app.cmd.function import CreateFunctionCmd
                CreateFunctionCmd(symbol.getAddress()).applyTo(program)
                function = program.getFunctionManager().getFunctionAt(symbol.getAddress())
            if function is not None:
                return function
    raise RuntimeError(f"Exported candidate function was not found: {target_name}; symbols={names[:30]}")


def prepare_undefined_candidates(program, target_names: list[str]):
    """Clear selected candidates together while preserving the fixture's seed Listing state.

    @param program Imported Ghidra program whose executable ranges provide fixture code and seed functions.
    @param target_names Exported function names whose bodies must be undefined in the same analysis run.
    @return Candidate entry addresses after their prior functions and Listing code units are removed.
    """
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.program.model.address import AddressSet

    executable = AddressSet()
    for block in program.getMemory().getBlocks():
        if block.isExecute():
            executable.add(block.getStart(), block.getEnd())
    transaction = program.startTransaction("Prepare aggressive undefined candidate")
    committed = False
    sparse_signature_entries = []
    try:
        command = DisassembleCommand(executable, executable, False)
        command.enableCodeAnalysis(False)
        if not command.applyTo(program):
            raise RuntimeError(f"Fixture disassembly failed: {command.getStatusMsg()}")
        from ghidra.app.cmd.function import CreateFunctionCmd
        selected_targets = set(target_names)
        symbols = program.getSymbolTable().getAllSymbols(True)
        while symbols.hasNext():
            symbol = symbols.next()
            address = symbol.getAddress()
            name = str(symbol.getName(False))
            is_seed = name.startswith("seed_") or name.startswith("aif_sparse_signature_seed_")
            if executable.contains(address) and (is_seed or name in selected_targets):
                if program.getFunctionManager().getFunctionAt(address) is None:
                    CreateFunctionCmd(address).applyTo(program)
                if name.startswith("aif_sparse_signature_seed_"):
                    sparse_signature_entries.append(address)
        candidate_entries = []
        for target_name in target_names:
            function = find_target(program, target_name)
            start = function.getEntryPoint()
            end = function.getBody().getMaxAddress()
            program.getListing().clearCodeUnits(start, end, False)
            program.getFunctionManager().removeFunction(start)
            candidate_entries.append(start)
        # Keep these four seed entries as functions with their first CALL instruction, but remove the sequential NOP
        # from Listing. Java's AIF frequency map then has no two-instruction key for them, while its byte scanner still
        # reads the candidate's CALL+NOP signature from raw memory.
        for entry in sparse_signature_entries:
            first_instruction = program.getListing().getInstructionAt(entry)
            if first_instruction is None:
                continue
            suffix_address = first_instruction.getMaxAddress().add(1)
            suffix_instruction = program.getListing().getInstructionAt(suffix_address)
            if suffix_instruction is not None:
                program.getListing().clearCodeUnits(
                    suffix_instruction.getMinAddress(), suffix_instruction.getMaxAddress(), False
                )
        committed = True
    finally:
        program.endTransaction(transaction, committed)
    return candidate_entries


def function_count(program) -> int:
    """Return the current total function count used by the analyzer's guard."""
    return int(program.getFunctionManager().getFunctionCount())


def candidate_instruction_rows(program, entry) -> list[tuple[str, int, str, str]]:
    """Capture the contiguous Listing instructions beginning at the recovered candidate.

    @param program Ghidra program whose Listing holds the candidate's disassembly.
    @param entry Address returned while the candidate function was temporarily defined for fixture preparation.
    @return Address, length, mnemonic, and hexadecimal bytes for each sequential candidate instruction; flow stops
        at the first gap, absent instruction, terminal instruction, or a conservative 32-row safety bound.
    """
    rows = []
    instruction = program.getListing().getInstructionAt(entry)
    while instruction is not None and len(rows) < 32:
        rows.append(
            (
                str(instruction.getAddress()),
                int(instruction.getLength()),
                str(instruction.getMnemonicString()),
                bytes(instruction.getBytes()).hex(),
            )
        )
        if instruction.getFlowType().isTerminal():
            break
        next_address = instruction.getMaxAddress().add(1)
        instruction = program.getListing().getInstructionAt(next_address)
    return rows


def aif_signature_rows(program, target_name: str) -> list[tuple[str, str, str, str, str, str, str]]:
    """Capture the exact signed BigInteger keys Ghidra builds for exported fixture starts.

    @param program Imported Ghidra fixture whose memory contains the candidate and exported seed functions.
    @param target_name Exported candidate name whose start signature is compared with the seed population.
    @return Sorted rows containing symbol, entry, whether the second instruction is in Listing, the raw two-instruction
        candidate key, and its signed two's-complement integer value; malformed signatures are recorded explicitly.
    """
    from ghidra.app.plugin.processors.sleigh import SleighDebugLogger
    from ghidra.app.plugin.processors.sleigh.SleighDebugLogger import SleighDebugMode

    symbols = program.getSymbolTable().getAllSymbols(True)
    rows = []
    while symbols.hasNext():
        symbol = symbols.next()
        name = str(symbol.getName(False))
        if not (
            name.startswith("seed_") or name.startswith("aif_sparse_signature_seed_") or name == target_name
        ):
            continue
        entry = symbol.getAddress()
        try:
            first = SleighDebugLogger(program, entry, SleighDebugMode.MASKS_ONLY)
            if first.parseFailed():
                rows.append((name, str(entry), "-", "parse-failed", "-", "-", "-"))
                continue
            first_mask = first.getInstructionMask()
            if len(first_mask) == 1:
                first_mask[0] = -1
            first_bytes = bytes(first.getMaskedBytes(first_mask))

            second_entry = entry.add(len(first_bytes))
            second_listing_defined = program.getListing().getInstructionAt(second_entry) is not None
            second = SleighDebugLogger(program, second_entry, SleighDebugMode.MASKS_ONLY)
            if second.parseFailed():
                rows.append((name, str(entry), "yes" if second_listing_defined else "no", first_bytes.hex(),
                             "parse-failed", "-", "-"))
                continue
            second_mask = second.getInstructionMask()
            if len(second_mask) == 1:
                second_mask[0] = -1
            second_bytes = bytes(second.getMaskedBytes(second_mask))
            signature = first_bytes + second_bytes
            signed_key = int.from_bytes(signature, byteorder="big", signed=True)
            rows.append((name, str(entry), "yes" if second_listing_defined else "no", first_bytes.hex(),
                         second_bytes.hex(), signature.hex(), str(signed_key)))
        except Exception as error:
            rows.append((name, str(entry), "-", "error", "-", "-", type(error).__name__))
    return sorted(rows)


def evidence_rows(program) -> list[tuple[str, str, str, str]]:
    """Snapshot functions and target bookmarks at the analyzer boundary."""
    rows = []
    for function in program.getFunctionManager().getFunctions(True):
        if not function.isExternal():
            rows.append(("function", str(function.getEntryPoint()), str(function.getName()), ""))
    for address, category, comment in bookmark_rows(program):
        rows.append(("bookmark", address, category, comment))
    return sorted(rows)


def bookmark_rows(program) -> list[tuple[str, str, str]]:
    """Extract analysis bookmarks produced by the target analyzer."""
    rows = []
    manager = program.getBookmarkManager()
    iterator = manager.getBookmarksIterator()
    while iterator.hasNext():
        bookmark = iterator.next()
        if str(bookmark.getCategory()) != ANALYZER_NAME:
            continue
        rows.append((str(bookmark.getAddress()), str(bookmark.getCategory()), str(bookmark.getComment())))
    return sorted(rows)


def evidence_text(row: tuple[str, str, str, str]) -> str:
    """Render one evidence row without hiding its kind or stable address."""
    kind, address, value, comment = row
    detail = value if not comment else f"{value}; {comment}"
    return f"`{kind}` at `{address}`: `{detail}`"


def delta_section(before, after) -> list[str]:
    """Describe added, removed, and changed rows from the two snapshots."""
    before_map = {(row[0], row[1]): row for row in before}
    after_map = {(row[0], row[1]): row for row in after}
    added = [after_map[key] for key in sorted(set(after_map) - set(before_map))]
    removed = [before_map[key] for key in sorted(set(before_map) - set(after_map))]
    changed = [
        (before_map[key], after_map[key])
        for key in sorted(set(before_map) & set(after_map))
        if before_map[key] != after_map[key]
    ]
    if not added and not removed and not changed:
        return ["## Delta", "", "No changes observed", ""]
    lines = ["## Delta", "", "**Added rows**", ""]
    if added:
        lines.extend(f"- {evidence_text(row)}" for row in added)
    else:
        lines.append("- None")
    lines.extend(["", "**Removed rows**", ""])
    if removed:
        lines.extend(f"- {evidence_text(row)}" for row in removed)
    else:
        lines.append("- None")
    lines.extend(["", "**Changed rows**", ""])
    if changed:
        lines.extend(f"- Before {evidence_text(old)}; after {evidence_text(new)}" for old, new in changed)
    else:
        lines.append("- None")
    lines.append("")
    return lines


def write_report(output_path: Path, input_path: Path, candidate_entries: list, enabled: list[str], before, after,
                 candidate_instructions_before, candidate_instructions_after, additional_candidate_listings,
                 signatures, injected_offcut_reference: bool) -> None:
    """Write observed function, bookmark, and exact candidate Listing changes.

    @param output_path Markdown destination created by the caller with its parent directory.
    @param input_path PE fixture that Ghidra analyzed.
    @param candidate_entries Exact addresses cleared before AIF so each selected candidate's discovery is attributable.
    @param enabled Boolean analyzer options enabled for the target phase.
    @param before Function and bookmark evidence captured before target analysis.
    @param after Function and bookmark evidence captured after target analysis.
    @param candidate_instructions_before Candidate Listing rows captured before AIF.
    @param candidate_instructions_after Candidate Listing rows captured after AIF.
    @param additional_candidate_listings Other selected entries and their before/after Listing rows.
    @param signatures Ghidra-compatible masked start signatures and signed BigInteger values for fixture exports.
    @param injected_offcut_reference Whether the harness added a data reference into a candidate instruction interior.
    @return None; writes a deterministic behavioral report containing discovered instruction addresses and bytes.
    """
    before_count = sum(row[0] == "function" for row in before)
    after_count = sum(row[0] == "function" for row in after)
    before_bookmarks = [row for row in before if row[0] == "bookmark"]
    after_bookmarks = [row for row in after if row[0] == "bookmark"]
    lines = [
        "# Aggressive Instruction Finder Behavioral Fixture", "", "> Generated automatically with PyGhidra.", "",
        "## Input", "", f"- **File:** `{input_path.name}`", f"- **File size:** `{input_path.stat().st_size}` bytes", "",
        "- **Candidate entries:** " + ", ".join(f"`0x{int(entry.getOffset()):X}`" for entry in candidate_entries), "",
        "## Analysis Configuration", "", f"- **Enabled boolean analyzers:** `{', '.join(enabled)}`", "- **Create Analysis Bookmarks:** `true`", "- **Minimum function count required by Java:** `20`", "",
        f"- **Injected offcut reference:** `{'yes' if injected_offcut_reference else 'no'}`", "",
        "## Before target analysis", "", "| Kind | Address | Value | Comment |", "| --- | --- | --- | --- |",
    ]
    lines.extend(f"| `{kind}` | `{address}` | `{value}` | `{comment}` |" for kind, address, value, comment in before)
    lines.extend(["", "## After target analysis", "", "| Kind | Address | Value | Comment |", "| --- | --- | --- | --- |"])
    lines.extend(f"| `{kind}` | `{address}` | `{value}` | `{comment}` |" for kind, address, value, comment in after)
    lines.extend([""] + delta_section(before, after))
    lines.extend([
        "## Candidate instruction listing", "", "| State | Address | Length | Mnemonic | Bytes |",
        "| --- | --- | ---: | --- | --- |",
    ])
    for state, rows in (("before", candidate_instructions_before), ("after", candidate_instructions_after)):
        if rows:
            lines.extend(
                f"| `{state}` | `{address}` | `{length}` | `{mnemonic}` | `{instruction_bytes}` |"
                for address, length, mnemonic, instruction_bytes in rows
            )
        else:
            lines.append(f"| `{state}` | — | — | — | — |")
    lines.extend([
        "", f"- **Candidate instructions before analysis:** `{len(candidate_instructions_before)}`.",
        f"- **Candidate instructions after analysis:** `{len(candidate_instructions_after)}`.",
        f"- **Candidate instruction delta:** `{len(candidate_instructions_after) - len(candidate_instructions_before)}`.",
        "",
    ])
    for entry, rows_before, rows_after in additional_candidate_listings:
        lines.extend([f"### Additional candidate `{entry}`", "", "| State | Address | Length | Mnemonic | Bytes |",
                      "| --- | --- | ---: | --- | --- |"])
        for state, rows in (("before", rows_before), ("after", rows_after)):
            if rows:
                lines.extend(
                    f"| `{state}` | `{address}` | `{length}` | `{mnemonic}` | `{instruction_bytes}` |"
                    for address, length, mnemonic, instruction_bytes in rows
                )
            else:
                lines.append(f"| `{state}` | `none` | `none` | `none` | `none` |")
        lines.append("")
    lines.extend([
        "## Discovery Observation", "", f"- **Functions before analysis:** `{before_count}`", f"- **Functions after analysis:** `{after_count}`", "",
        "| Bookmark address | Category | Comment |", "| --- | --- | --- |",
    ])
    lines.extend(f"| `{address}` | `{category}` | `{comment}` |" for _, address, category, comment in after_bookmarks)
    lines.extend(["", f"- **Bookmarks before target analysis:** `{len(before_bookmarks)}`.", f"- **Aggressive-discovery bookmarks:** `{len(after_bookmarks)}`.", ""])
    lines.extend([
        "## AIF masked signature keys", "",
        "The candidate scan always decodes two masked instructions from raw bytes. Ghidra's known-function frequency "
        "map adds the second instruction only when `Second Listing instruction` is `yes`; otherwise its stored key "
        "contains only the first instruction. The signed candidate key below shows the two-instruction lookup value.", "",
        "| Export | Entry | Second Listing instruction | First masked instruction | Second raw instruction | Candidate key bytes | Candidate signed key |",
        "| --- | --- | --- | --- | --- | --- | ---: |",
    ])
    lines.extend(
        f"| `{name}` | `{entry}` | `{second_listed}` | `{first}` | `{second}` | `{signature}` | `{signed_key}` |"
        for name, entry, second_listed, first, second, signature, signed_key in signatures
    )
    key_groups = {}
    for name, entry, second_listed, first, second, signature, signed_key in signatures:
        if signed_key not in {"-", "error", "parse-failed"}:
            key_groups.setdefault(signed_key, []).append(name)
    collisions = [names for names in key_groups.values() if len(names) > 1]
    lines.extend(["", "**Equal signed-key groups**", ""])
    lines.extend(f"- `{', '.join(names)}`" for names in collisions) if collisions else lines.append("- None")
    lines.append("")
    output_path.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def main() -> int:
    """Create, save, reopen, prepare, analyze, report, and cleanly close the project."""
    fixture_dir = Path(__file__).resolve().parent
    input_path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else fixture_dir / "test_aggressive_instruction_finder.exe"
    output_path = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else fixture_dir / "test_aggressive_instruction_finder.md"
    raw_arguments = sys.argv[3:] if len(sys.argv) > 3 else [TARGET_NAME]
    injected_offcut_reference = "--inject-offcut-reference" in raw_arguments
    candidate_arguments = [argument for argument in raw_arguments if argument != "--inject-offcut-reference"]
    if not candidate_arguments:
        candidate_arguments = [TARGET_NAME]
    target_names = [name for argument in candidate_arguments for name in argument.split(";") if name]
    if not target_names:
        print("At least one exported candidate name is required", file=sys.stderr)
        return 2
    print(f"[+] Preparing AIF candidates: {', '.join(target_names)}")
    if not input_path.is_file():
        print(f"Input file does not exist: {input_path}", file=sys.stderr)
        return 2
    import pyghidra
    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File
    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_aggressive_instruction_finder_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "aggressive_instruction_finder", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the fixture executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.save(imported)
        project.close()
        project = GhidraProject.openProject(str(project_parent), "aggressive_instruction_finder", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the saved fixture program")
        candidate_entries = prepare_undefined_candidates(program, target_names)
        candidate_entry = candidate_entries[0]
        print("[+] Cleared candidate entries: " + ", ".join(str(entry) for entry in candidate_entries))
        if injected_offcut_reference:
            from ghidra.program.model.symbol import RefType, SourceType

            source_function = find_target(program, "seed_00")
            offcut_target = candidate_entry.add(1)
            program.getReferenceManager().addMemoryReference(
                source_function.getEntryPoint(), offcut_target, RefType.DATA, SourceType.ANALYSIS, 0
            )
            print(f"[+] Injected fixture data reference into candidate instruction interior: {offcut_target}")
        enabled = configure_analysis(project, program)
        if ANALYZER_NAME not in enabled:
            raise RuntimeError(f"Target analyzer was not enabled: {enabled}")
        # Preparation and option configuration are complete; capture the target boundary now.
        before = evidence_rows(program)
        candidate_instructions_before = candidate_instruction_rows(program, candidate_entry)
        additional_candidate_instructions_before = [
            (entry, candidate_instruction_rows(program, entry)) for entry in candidate_entries[1:]
        ]
        signatures = aif_signature_rows(program, target_names[0])
        project.analyze(program)
        after = evidence_rows(program)
        candidate_instructions_after = candidate_instruction_rows(program, candidate_entry)
        additional_candidate_listings = [
            (entry, rows_before, candidate_instruction_rows(program, entry))
            for entry, rows_before in additional_candidate_instructions_before
        ]
        write_report(output_path, input_path, candidate_entries, enabled, before, after,
                     candidate_instructions_before, candidate_instructions_after,
                     additional_candidate_listings, signatures, injected_offcut_reference)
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
