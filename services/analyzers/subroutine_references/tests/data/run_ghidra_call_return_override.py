#!/usr/bin/env python3
"""Prove the Ghidra FunctionAnalyzer contract for a CALL_RETURN-overridden jump.

The script imports a PE whose exported source is a direct jump to an unowned code target, applies the same flow
override that native AnalysisContext records on a Reference, and runs only Subroutine References. The target must be
absent before analysis and present afterward; this isolates the flow-type event contract from unrelated analyzers.
"""

from __future__ import annotations

import shutil
import sys
import tempfile
from pathlib import Path


ANALYZER_NAME = "Subroutine References"
ENTRY_NAME = "call_return_override_source"


def configure_analysis(project, program) -> list[str]:
    """Enable only Subroutine References and its default-on early-thunk option."""
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    for name in options.getOptionNames():
        if options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, str(name) == ANALYZER_NAME)
    options.getOptions(ANALYZER_NAME).setBoolean("Create Thunks Early", True)
    return sorted(
        str(name)
        for name in options.getOptionNames()
        if options.getType(name) == OptionType.BOOLEAN_TYPE and options.getBoolean(name, False)
    )


def entry_symbol(program):
    """Resolve the exported fixture entry by name and fail when the PE import loses its export."""
    symbols = program.getSymbolTable().getSymbols(ENTRY_NAME)
    matches = []
    while symbols.hasNext():
        matches.append(symbols.next())
    if not matches:
        raise RuntimeError(f"The imported fixture has no {ENTRY_NAME} export")
    return matches[0]


def prepare_listing(program):
    """Decode the tiny executable section without running unrelated code analyzers."""
    from ghidra.app.cmd.disassemble import DisassembleCommand

    executable = program.getMemory().getExecuteSet()
    command = DisassembleCommand(executable, executable, False)
    command.enableCodeAnalysis(False)
    if not command.applyTo(program):
        raise RuntimeError(f"Fixture disassembly failed: {command.getStatusMsg()}")


def main() -> int:
    """Create a temporary project, apply CALL_RETURN, run Ghidra, and write a deterministic report."""
    input_path = (
        Path(sys.argv[1]).resolve()
        if len(sys.argv) > 1
        else Path(__file__).with_name("call_return_override.exe")
    )
    output_path = (
        Path(sys.argv[2]).resolve()
        if len(sys.argv) > 2
        else Path(__file__).with_name("call_return_override.md")
    )
    if not input_path.is_file():
        print(f"Input file does not exist: {input_path}", file=sys.stderr)
        return 2

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from ghidra.program.model.listing import FlowOverride
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_subroutine_flow_override_"))
    project = None
    program = None
    try:
        project = GhidraProject.createProject(str(project_parent), "subroutine_flow_override", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the flow-override fixture")
        project.saveAs(imported, "/", input_path.name, True)
        project.save(imported)
        project.close()
        project = GhidraProject.openProject(str(project_parent), "subroutine_flow_override", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the flow-override fixture")

        prepare_listing(program)
        symbol = entry_symbol(program)
        source = symbol.getAddress()
        instruction = program.getListing().getInstructionAt(source)
        if instruction is None:
            raise RuntimeError(f"No instruction is listed at exported source {source}")
        flows = instruction.getFlows()
        if len(flows) != 1:
            raise RuntimeError(f"Expected one direct jump destination at {source}, got {len(flows)}")
        target = flows[0]
        manager = program.getFunctionManager()
        if manager.getFunctionAt(target) is not None:
            raise RuntimeError(f"The target {target} already has a function before Subroutine References")
        if not instruction.getFlowType().isJump():
            raise RuntimeError(f"The fixture opcode is not a jump before override: {instruction.getFlowType()}")

        transaction = program.startTransaction("Apply test CALL_RETURN override")
        committed = False
        try:
            instruction.setFlowOverride(FlowOverride.CALL_RETURN)
            if not instruction.getFlowType().isCall():
                raise RuntimeError(f"CALL_RETURN did not expose call flow: {instruction.getFlowType()}")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        enabled = configure_analysis(project, program)
        expected = sorted([ANALYZER_NAME, f"{ANALYZER_NAME}.Create Thunks Early"])
        if enabled != expected:
            raise RuntimeError(f"Unexpected enabled analyzer options: {enabled}")
        before = manager.getFunctionAt(target) is not None
        project.analyze(program)
        after_function = manager.getFunctionAt(target)
        after = after_function is not None
        if not after:
            raise RuntimeError(f"Ghidra FunctionAnalyzer did not create a function at overridden target {target}")

        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(
            "\n".join(
                [
                    "# CALL_RETURN Flow Override Fixture",
                    "",
                    f"- Input: `{input_path.name}`",
                    f"- Enabled options: `{', '.join(enabled)}`",
                    f"- Source: `{source}`",
                    f"- Flow before override: `JUMP`",
                    f"- Flow after override: `{instruction.getFlowType()}`",
                    f"- Target: `{target}`",
                    f"- Function existed before analysis: `{before}`",
                    f"- Function created by Subroutine References: `{after}`",
                    f"- Created function entry: `{after_function.getEntryPoint()}`",
                    "",
                ]
            ),
            encoding="utf-8",
            newline="\n",
        )
        project.save(program)
        print(f"[+] Wrote {output_path}")
    finally:
        if project is not None:
            if program is not None:
                project.save(program)
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
