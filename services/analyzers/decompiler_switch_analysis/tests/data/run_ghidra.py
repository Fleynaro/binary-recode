#!/usr/bin/env python3
"""Run Decompiler Switch Analysis and extract recovered switch labels/references."""

from __future__ import annotations

import shutil
import json
import sys
import tempfile
from pathlib import Path


ANALYZER = "Decompiler Switch Analysis"
DEPENDENCIES: tuple[str, ...] = ()


def address_text(address) -> str:
    """Render a Ghidra address as a stable offset."""
    return f"0x{int(address.getOffset()):016X}"


def configure_analysis(project, program) -> list[str]:
    """Disable unrelated boolean analyzers and enable switch analysis explicitly."""
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    enabled_names = {ANALYZER, *DEPENDENCIES}
    for name in options.getOptionNames():
        if options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, str(name) in enabled_names)
    return sorted(str(name) for name in options.getOptionNames()
                  if options.getType(name) == OptionType.BOOLEAN_TYPE and options.getBoolean(name, False))


def prepare_code(program, follow_entry_flow: bool = False) -> None:
    """Disassemble either all executable bytes or entry-reachable code and create exported functions."""
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.symbol import SymbolType

    executable = AddressSet()
    for block in program.getMemory().getBlocks():
        if block.isExecute():
            executable.add(block.getStart(), block.getEnd())
    starts = executable
    if follow_entry_flow:
        starts = AddressSet()
        entry_points = program.getSymbolTable().getExternalEntryPointIterator()
        while entry_points.hasNext():
            starts.add(entry_points.next())
    tx = program.startTransaction("Prepare fixture functions")
    committed = False
    try:
        command = DisassembleCommand(starts, executable, follow_entry_flow)
        command.enableCodeAnalysis(False)
        if not command.applyTo(program):
            raise RuntimeError(f"Disassembly failed: {command.getStatusMsg()}")
        for symbol in program.getSymbolTable().getAllSymbols(True):
            address = symbol.getAddress()
            if symbol.getSymbolType() == SymbolType.FUNCTION and executable.contains(address):
                if program.getFunctionManager().getFunctionAt(address) is None:
                    CreateFunctionCmd(address).applyTo(program)
        entry_points = program.getSymbolTable().getExternalEntryPointIterator()
        while entry_points.hasNext():
            address = entry_points.next()
            if executable.contains(address) and program.getFunctionManager().getFunctionAt(address) is None:
                CreateFunctionCmd(address).applyTo(program)
        committed = True
    finally:
        program.endTransaction(tx, committed)


def function_body_facts(program):
    """Extract final listing body ranges for each function so fixture comparisons retain ownership details."""
    functions = []
    iterator = program.getFunctionManager().getFunctions(True)
    while iterator.hasNext():
        function = iterator.next()
        ranges = []
        range_iterator = function.getBody().getAddressRanges()
        while range_iterator.hasNext():
            address_range = range_iterator.next()
            ranges.append((address_text(address_range.getMinAddress()), address_text(address_range.getMaxAddress())))
        functions.append((address_text(function.getEntryPoint()), function.getName(), tuple(ranges)))
    return sorted(functions)


def switch_facts(program):
    """Extract function bodies, switchD labels, and computed-jump references without pseudocode rendering."""
    symbols = []
    for symbol in program.getSymbolTable().getAllSymbols(True):
        if symbol.getName().startswith("switchD"):
            symbols.append((address_text(symbol.getAddress()), symbol.getName()))
    computed = []
    for instruction in program.getListing().getInstructions(program.getMemory().getExecuteSet(), True):
        if instruction.getFlowType().isJump() and instruction.getFlowType().isComputed():
            targets = sorted(address_text(ref.getToAddress()) for ref in instruction.getReferencesFrom())
            computed.append((address_text(instruction.getAddress()), targets))
    return sorted(symbols), sorted(computed), function_body_facts(program)


def decompiler_gate_fact(program):
    """Probe the exported fixture function with the same decompiler gate used by Ghidra's switch analyzer."""
    from ghidra.app.decompiler import DecompInterface, DecompileOptions
    from ghidra.util.task import ConsoleTaskMonitor

    functions = program.getFunctionManager().getFunctions(True)
    function = functions.next() if functions.hasNext() else None
    if function is None:
        return {"completed": False, "error": "No function was prepared", "jump_table_count": 0}

    decompiler = DecompInterface()
    decompiler.toggleCCode(False)
    decompiler.toggleJumpLoads(True)
    decompiler.toggleSyntaxTree(False)
    decompiler.setSimplificationStyle("decompile")
    options = DecompileOptions()
    options.setEliminateUnreachable(False)
    options.grabFromProgram(program)
    decompiler.setOptions(options)
    if not decompiler.openProgram(program):
        return {"completed": False, "error": "Decompiler could not open the fixture program", "jump_table_count": 0}
    try:
        result = decompiler.decompileFunction(function, 30, ConsoleTaskMonitor())
        high_function = result.getHighFunction()
        jump_table_count = 0 if high_function is None else len(high_function.getJumpTables())
        return {
            "completed": bool(result.decompileCompleted()),
            "error": str(result.getErrorMessage()),
            "jump_table_count": jump_table_count,
        }
    finally:
        decompiler.dispose()


def keyed_delta(before, after, key):
    """Compare rows by a stable key and classify additions, removals, and changes."""
    before_by_key = {key(row): row for row in before}
    after_by_key = {key(row): row for row in after}
    added = [after_by_key[item] for item in sorted(set(after_by_key) - set(before_by_key))]
    removed = [before_by_key[item] for item in sorted(set(before_by_key) - set(after_by_key))]
    changed = [(before_by_key[item], after_by_key[item])
               for item in sorted(set(before_by_key) & set(after_by_key))
               if before_by_key[item] != after_by_key[item]]
    return added, removed, changed


def switch_delta_lines(before, after) -> list[str]:
    """Render explicit label and computed-reference deltas, including no-change output."""
    before_labels, before_computed, before_bodies = before
    after_labels, after_computed, after_bodies = after
    label_delta = keyed_delta(before_labels, after_labels, lambda row: row[0])
    computed_delta = keyed_delta(before_computed, after_computed, lambda row: row[0])
    body_delta = keyed_delta(before_bodies, after_bodies, lambda row: row[0])
    if not any(label_delta) and not any(computed_delta) and not any(body_delta):
        return ["## Delta", "", "No changes observed", ""]

    def label_text(row) -> str:
        """Render one switch-label fact for a delta list."""
        return f"`{row[0]}` `{row[1]}`"

    def computed_text(row) -> str:
        """Render one computed-jump fact for a delta list."""
        return f"`{row[0]}` -> `{', '.join(row[1])}`"

    lines = ["## Delta", ""]
    for title, rows, renderer in (
        ("Added rows", (*label_delta[0], *computed_delta[0]),
         lambda row: f"label {label_text(row)}" if not isinstance(row[1], (list, tuple)) else f"computed-reference {computed_text(row)}"),
        ("Removed rows", (*label_delta[1], *computed_delta[1]),
         lambda row: f"label {label_text(row)}" if not isinstance(row[1], (list, tuple)) else f"computed-reference {computed_text(row)}"),
        ("Changed rows", (*label_delta[2], *computed_delta[2]),
         lambda pair: (f"label {label_text(pair[0])} -> {label_text(pair[1])}"
                       if not isinstance(pair[0][1], (list, tuple))
                       else f"computed-reference {computed_text(pair[0])} -> {computed_text(pair[1])}")),
    ):
        lines.extend([f"### {title}", ""])
        if rows:
            lines.extend(f"- {renderer(row)}" for row in rows)
        else:
            lines.append("- None")
        lines.append("")
    lines.extend(["### Function Body Changes", ""])
    if not any(body_delta):
        lines.append("- None")
    else:
        for before_body, after_body in body_delta[2]:
            lines.append(
                f"- `{before_body[0]}` `{before_body[1]}`: `{before_body[2]}` -> `{after_body[2]}`"
            )
        for added_body in body_delta[0]:
            lines.append(f"- Added `{added_body[0]}` `{added_body[1]}`: `{added_body[2]}`")
        for removed_body in body_delta[1]:
            lines.append(f"- Removed `{removed_body[0]}` `{removed_body[1]}`: `{removed_body[2]}`")
    lines.append("")
    return lines


def switch_tables(lines: list[str], phase: str, facts) -> None:
    """Append switch-label and computed-reference tables for one snapshot phase."""
    labels, computed, bodies = facts
    lines.extend([f"## {phase}", "", "### Switch Labels", "", "| Address | Symbol |", "| --- | --- |"])
    lines.extend(f"| `{address}` | `{name}` |" for address, name in labels)
    lines.extend(["", "### Computed Jump References", "", "| Dispatch | Case references |", "| --- | --- |"])
    lines.extend(f"| `{address}` | `{', '.join(targets)}` |" for address, targets in computed)
    lines.extend(["", "### Function Bodies", "", "| Entry | Function | Body ranges |", "| --- | --- | --- |"])
    lines.extend(f"| `{entry}` | `{name}` | `{ranges}` |" for entry, name, ranges in bodies)


def report(input_path: Path, enabled: list[str], before, after, pre_analysis_decompiler) -> str:
    """Render phase switch facts and an explicit switch-analysis delta."""
    lines = ["# Decompiler Switch Analysis Behavioral Fixture", "",
             "> Generated by PyGhidra; stable switch labels, references, function bodies, and the decompiler gate are extracted.", "",
             "## Analysis Configuration", "", f"- **Input:** `{input_path.name}`",
             f"- **Enabled boolean analyzers:** `{', '.join(enabled)}`", ""]
    lines.extend(["## Pre-analysis Decompiler Gate", "", f"```json\n{json.dumps(pre_analysis_decompiler, indent=2)}\n```", ""])
    switch_tables(lines, "Before target analysis", before)
    lines.append("")
    switch_tables(lines, "After target analysis", after)
    lines.extend(["", "## Fixture Assertions", "", f"- **Switch labels before target analysis:** `{len(before[0])}`", f"- **Switch labels after target analysis:** `{len(after[0])}`", ""])
    lines.extend(switch_delta_lines(before, after))
    return "\n".join(lines)


def main() -> int:
    """Create, save, reopen, analyze, save, and close an isolated Ghidra project."""
    fixture_dir = Path(__file__).resolve().parent
    arguments = [argument for argument in sys.argv[1:] if argument != "--entry-flow"]
    follow_entry_flow = "--entry-flow" in sys.argv[1:]
    input_path = Path(arguments[0]).resolve() if arguments else fixture_dir / "test_decompiler_switch_analysis.exe"
    output_path = Path(arguments[1]).resolve() if len(arguments) > 1 else fixture_dir / "test_decompiler_switch_analysis.md"
    if not input_path.is_file():
        print(f"Input file does not exist: {input_path}", file=sys.stderr)
        return 2
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_decompiler_switch_analysis_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "decompiler_switch_analysis", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the fixture executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.save(imported)
        project.close()
        project = None
        project = GhidraProject.openProject(str(project_parent), "decompiler_switch_analysis", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the saved fixture program")
        prepare_code(program, follow_entry_flow)
        enabled = configure_analysis(project, program)
        if enabled != [ANALYZER]:
            raise RuntimeError(f"Unexpected enabled analysis options: {enabled}")
        pre_analysis_decompiler = decompiler_gate_fact(program)
        before = switch_facts(program)
        project.analyze(program)
        after = switch_facts(program)
        output_path.write_text(report(input_path, enabled, before, after, pre_analysis_decompiler),
                               encoding="utf-8", newline="\n")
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
