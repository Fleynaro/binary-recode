#!/usr/bin/env python3
"""Extract discovered non-returning evidence from the real Ghidra listing."""

from __future__ import annotations

import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "shared" / "test_support"))
from evidence import render_evidence

ANALYZER_NAME = "Non-Returning Functions - Discovered"
EXPORTED_PREFIX = "discovered_"


def value(address) -> int:
    """Return an image-relative address offset."""
    return int(address.getOffset())


def close_project(project, program) -> None:
    """Close the saved analyzed program through the GhidraProject lifecycle API."""
    if program is not None:
        project.close(program)
    else:
        project.close()


def prepare_disassembly(program) -> None:
    """Disassemble executable bytes without running code analysis."""
    from ghidra.app.cmd.disassemble import DisassembleCommand

    executable = program.getMemory().getExecuteSet()
    transaction = program.startTransaction("Prepare discovered no-return fixture")
    committed = False
    try:
        command = DisassembleCommand(executable, executable, False)
        command.enableCodeAnalysis(False)
        if not command.applyTo(program):
            raise RuntimeError(f"Disassembly failed: {command.getStatusMsg()}")
        committed = True
    finally:
        program.endTransaction(transaction, committed)


def seed_export_functions(program) -> None:
    """Create only functions at real PE export entry points."""
    from ghidra.app.cmd.function import CreateFunctionCmd

    iterator = program.getSymbolTable().getExternalEntryPointIterator()
    while iterator.hasNext():
        address = iterator.next()
        command = CreateFunctionCmd(address)
        if not command.applyTo(program):
            raise RuntimeError(f"Could not seed exported function at {address}")


def configure_analysis(project, program) -> list[str]:
    """Enable only discovered no-return analysis and set its stable threshold/options."""
    from ghidra.framework.options import OptionType

    analysis_options = project.getAnalysisOptions(program)
    for name in list(analysis_options.getOptionNames()):
        if analysis_options.getType(name) == OptionType.BOOLEAN_TYPE:
            analysis_options.setBoolean(name, str(name) == ANALYZER_NAME)
    analyzer_options = analysis_options.getOptions(ANALYZER_NAME)
    analyzer_options.setInt("Function Non-return Threshold", 3)
    analyzer_options.setBoolean("Repair Flow Damage", False)
    analyzer_options.setBoolean("Create Analysis Bookmarks", True)
    enabled = [
        str(name)
        for name in analysis_options.getOptionNames()
        if analysis_options.getType(name) == OptionType.BOOLEAN_TYPE
        and analysis_options.getBoolean(name, False)
    ]
    if ANALYZER_NAME not in enabled:
        raise RuntimeError(f"Discovered no-return analyzer is not enabled: {sorted(enabled)}")
    return [ANALYZER_NAME]


def function_rows(program):
    """Extract exported fixture function states after discovery."""
    rows = []
    symbols = program.getSymbolTable().getAllSymbols(True)
    while symbols.hasNext():
        symbol = symbols.next()
        name = str(symbol.getName(False))
        if not name.startswith(EXPORTED_PREFIX):
            continue
        function = program.getFunctionManager().getFunctionAt(symbol.getAddress())
        if function is not None:
            rows.append((value(symbol.getAddress()), name, bool(function.hasNoReturn())))
    return sorted(set(rows))


def call_rows(program):
    """Extract direct-flow calls and unresolved imported IAT calls with their flow overrides."""
    rows = []
    instructions = program.getListing().getInstructions(program.getMemory().getExecuteSet(), True)
    while instructions.hasNext():
        instruction = instructions.next()
        if not instruction.getFlowType().isCall():
            continue
        flows = instruction.getFlows()
        if flows is not None and len(flows) != 0:
            rows.append((value(instruction.getAddress()), value(flows[0]), str(instruction.getFlowOverride())))
            continue
        # Indirect imports have no resolved flow target, but their READ reference identifies the IAT slot. Preserve
        # that row so a missing target cannot hide an incorrect CALL_RETURN override in this regression.
        for reference in program.getReferenceManager().getReferencesFrom(instruction.getAddress()):
            if reference.getReferenceType().isRead():
                rows.append((value(instruction.getAddress()), value(reference.getToAddress()),
                             str(instruction.getFlowOverride())))
    return sorted(rows)


def bookmarks(program):
    """Extract bookmarks emitted by the discovered analyzer."""
    rows = []
    iterator = program.getBookmarkManager().getBookmarksIterator()
    while iterator.hasNext():
        bookmark = iterator.next()
        if str(bookmark.getTypeString()) == "Analysis" and str(bookmark.getCategory()) == "Non-Returning Function":
            rows.append((value(bookmark.getAddress()), str(bookmark.getComment())))
    return sorted(rows)


def evidence_snapshot(project, program):
    """Capture discovered functions, call evidence, bookmarks, and analyzer options."""
    analysis_options = project.getAnalysisOptions(program)
    analyzer_options = analysis_options.getOptions(ANALYZER_NAME)
    return {
        "Data": [
            (f"Call 0x{source:016X}", f"target 0x{target:016X} | flow override: {override}")
            for source, target, override in call_rows(program)
        ],
        "Functions": [
            (f"0x{address:016X}", f"{name} | no-return: {str(no_return).lower()}")
            for address, name, no_return in function_rows(program)
        ],
        "Bookmarks": [
            (f"0x{address:016X} Non-Returning Function", comment)
            for address, comment in bookmarks(program)
        ],
        "Options": [
            (ANALYZER_NAME, str(analysis_options.getBoolean(ANALYZER_NAME, False)).lower()),
            (
                "Function Non-return Threshold",
                str(analyzer_options.getInt("Function Non-return Threshold", 0)),
            ),
            (
                "Repair Flow Damage",
                str(analyzer_options.getBoolean("Repair Flow Damage", False)).lower(),
            ),
            (
                "Create Analysis Bookmarks",
                str(analyzer_options.getBoolean("Create Analysis Bookmarks", False)).lower(),
            ),
        ],
    }


def report(input_path: Path, enabled, functions, calls, marks, before, after) -> str:
    """Render actual evidence-derived no-return state."""
    target_rows = [row for row in functions if row[1] == "discovered_target"]
    returning_import_rows = [row for row in functions if row[1] == "discovered_returning_import_wrapper"]
    lines = [
        "# Non-Returning Functions Discovered Behavioral Fixture",
        "",
        "> Generated from the saved MSVC x64 PE program with PyGhidra.",
        "",
        "## Input",
        "",
        f"- **File:** `{input_path.name}`",
        f"- **File size:** `{input_path.stat().st_size}` bytes",
        "- **Evidence:** three real `INT3` instructions after direct calls to `discovered_target`, plus three after indirect `GetModuleHandleA` IAT calls",
        "- **Target-only fallback case:** one caller places `INT3` after `discovered_returning_import_wrapper`; that wrapper calls returning `GetModuleHandleA` and has an ordinary return path",
        "- **Expected import behavior:** Ghidra has no function flow target for the IAT slots, so those calls do not count as discovered no-return evidence",
        "",
        "## Analysis Configuration",
        "",
        f"- **Enabled analyzer:** `{enabled[0]}`",
        "- **Function Non-return Threshold:** `3`",
        "- **Repair Flow Damage:** `false`",
        "- **Create Analysis Bookmarks:** `true`",
        "",
        "## Exported Function State",
        "",
        "| Entry offset | Name | No Return |",
        "| --- | --- | --- |",
    ]
    lines.extend(f"| `0x{address:016X}` | `{name}` | `{str(no_return).lower()}` |" for address, name, no_return in functions)
    lines.extend(["", "## Call Evidence And Flow Overrides", "", "| Call offset | Target offset | Flow override |", "| --- | --- | --- |"])
    lines.extend(f"| `0x{source:016X}` | `0x{target:016X}` | `{override}` |" for source, target, override in calls)
    lines.extend(["", "## Non-Returning Function Bookmarks", "", "| Entry offset | Comment |", "| --- | --- |"])
    lines.extend(f"| `0x{address:016X}` | `{comment}` |" for address, comment in marks)
    lines.extend(["", *render_evidence(before, after), "## Fixture Assertions", "", f"- **Discovered target rows:** `{len(target_rows)}`.", f"- **Discovered target marked no-return:** `{sum(1 for _, _, state in target_rows if state)}`.", f"- **Returning import wrapper rows:** `{len(returning_import_rows)}`.", f"- **Returning import wrapper marked no-return:** `{sum(1 for _, _, state in returning_import_rows if state)}`.", f"- **Analyzer bookmarks:** `{len(marks)}`.", ""])
    return "\n".join(lines)


def main() -> int:
    """Import, reopen, seed only fixture functions, analyze, save, and extract."""
    fixture_dir = Path(__file__).resolve().parent
    input_path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else fixture_dir / "test_non_returning_functions_discovered.exe"
    output_path = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else fixture_dir / "test_non_returning_functions_discovered.md"
    if not input_path.is_file():
        print(f"Input file does not exist: {input_path}", file=sys.stderr)
        return 2

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    parent = Path(tempfile.mkdtemp(prefix="ghidra_discovered_noreturn_"))
    project = None
    program = None
    try:
        project = GhidraProject.createProject(str(parent), "non_returning_functions_discovered", True)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the fixture executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.close(imported)
        program = project.openProgram("/", input_path.name, False)
        prepare_disassembly(program)
        seed_export_functions(program)
        enabled = configure_analysis(project, program)
        before = evidence_snapshot(project, program)
        # The analyzer supports one-time execution; synchronize its options and
        # invoke the same added() implementation before the scheduled pass so
        # its evidence and bookmark side effects are observable.
        from ghidra.app.plugin.core.analysis import FindNoReturnFunctionsAnalyzer
        from ghidra.app.util.importer import MessageLog
        from ghidra.util.task import TaskMonitor
        discovered_analyzer = FindNoReturnFunctionsAnalyzer()
        discovered_analyzer.optionsChanged(
            project.getAnalysisOptions(program).getOptions(ANALYZER_NAME), program
        )
        discovered_analyzer.added(program, program.getMemory(), TaskMonitor.DUMMY, MessageLog())
        project.analyze(program)
        functions = function_rows(program)
        calls = call_rows(program)
        marks = bookmarks(program)
        after = evidence_snapshot(project, program)
        project.save(program)
        output_path.write_text(report(input_path, enabled, functions, calls, marks, before, after), encoding="utf-8", newline="\n")
        print(f"[+] Wrote {output_path}")
    finally:
        if project is not None:
            close_project(project, program)
        shutil.rmtree(parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
