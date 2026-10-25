"""Verify Ghidra discovers a target from an unowned JMP in a selected function gap."""

from __future__ import annotations

import json
import shutil
import sys
import tempfile
from pathlib import Path


SYMBOLS = (
    "shared_return_orphan_gap_previous",
    "shared_return_orphan_gap_source",
    "shared_return_orphan_gap_boundary",
    "shared_return_orphan_gap_target",
)


def main() -> int:
    if len(sys.argv) != 2:
        raise RuntimeError("Usage: run_ghidra_orphan_gap.py <test_shared_return_orphan_gap.exe>")
    executable = Path(sys.argv[1]).resolve()
    if not executable.is_file():
        raise RuntimeError(f"Fixture executable does not exist: {executable}")

    import pyghidra

    pyghidra.start()
    from ghidra.app.cmd.analysis import SharedReturnAnalysisCmd
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.base.project import GhidraProject
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor
    from java.io import File

    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_orphan_gap_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "orphan_gap", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the fixture")

        symbols = program.getSymbolTable()
        addresses = {}
        for name in SYMBOLS:
            iterator = symbols.getSymbols(name)
            if not iterator.hasNext():
                raise RuntimeError(f"Expected PE export was not imported: {name}")
            addresses[name] = iterator.next().getAddress()
        previous = addresses[SYMBOLS[0]]
        source = addresses[SYMBOLS[1]]
        boundary = addresses[SYMBOLS[2]]
        target = addresses[SYMBOLS[3]]
        if not (
            previous.compareTo(source) < 0
            and source.compareTo(boundary) < 0
            and boundary.compareTo(target) < 0
        ):
            raise RuntimeError("Fixture symbols are not ordered previous < orphan source < boundary < target")

        transaction = program.startTransaction("Decode and seed orphan-gap fixture")
        committed = False
        try:
            executable_ranges = AddressSet()
            for block in program.getMemory().getBlocks():
                if block.isExecute():
                    executable_ranges.add(block.getStart(), block.getEnd())
            disassemble = DisassembleCommand(executable_ranges, executable_ranges, False)
            disassemble.enableCodeAnalysis(False)
            if not disassemble.applyTo(program):
                raise RuntimeError(f"Fixture disassembly failed: {disassemble.getStatusMsg()}")

            function_manager = program.getFunctionManager()
            for entry in (previous, boundary):
                if function_manager.getFunctionAt(entry) is None and not CreateFunctionCmd(entry).applyTo(program):
                    raise RuntimeError(f"Unable to seed boundary function at {entry}")
            if function_manager.getFunctionAt(source) is not None or function_manager.getFunctionAt(target) is not None:
                raise RuntimeError("The orphan source or target became a function before Shared Return analysis")
            if function_manager.getFunctionContaining(source) is not None:
                raise RuntimeError("The JMP source is unexpectedly owned by a function before analysis")
            source_instruction = program.getListing().getInstructionAt(source)
            if source_instruction is None or not source_instruction.getFlowType().isJump():
                raise RuntimeError("The orphan source did not decode as a JMP")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        options = project.getAnalysisOptions(program)
        for name in list(options.getOptionNames()):
            if options.getType(name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(name, False)
        options.setBoolean("Shared Return Calls", True)
        options.setBoolean("Assume Contiguous Functions Only", True)

        scope = AddressSet()
        scope.add(boundary)
        transaction = program.startTransaction("Run targeted orphan-gap Shared Return command")
        committed = False
        try:
            command = SharedReturnAnalysisCmd(scope, True, False)
            if not command.applyTo(program, TaskMonitor.DUMMY):
                raise RuntimeError("Ghidra rejected the targeted Shared Return command")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        project.analyze(program)
        program.flushEvents()
        source_instruction = program.getListing().getInstructionAt(source)
        flow_references = [
            reference
            for reference in source_instruction.getReferencesFrom()
            if reference.getReferenceType().isFlow() and reference.getToAddress().equals(target)
        ]
        target_function = program.getFunctionManager().getFunctionAt(target)
        result = {
            "fixture": str(executable),
            "addresses": {name: f"0x{int(address.getOffset()):X}" for name, address in addresses.items()},
            "source_function": None
            if program.getFunctionManager().getFunctionAt(source) is None
            else str(program.getFunctionManager().getFunctionAt(source).getEntryPoint()),
            "source_flow_type": str(source_instruction.getFlowType()),
            "source_flow_override": str(source_instruction.getFlowOverride()),
            "target_function_created": target_function is not None,
            "flow_references": [str(reference.getReferenceType()) for reference in flow_references],
        }
        print(json.dumps(result, indent=2))
        if target_function is None:
            raise RuntimeError("Shared Return did not create the unseeded jump target")
        if source_instruction.getFlowOverride().toString() != "CALL_RETURN":
            raise RuntimeError("Shared Return did not apply CALL_RETURN to the orphan JMP")
        if not any(reference.getReferenceType().isCall() for reference in flow_references):
            raise RuntimeError("The overridden orphan JMP was not reclassified as a call reference")
        return 0
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
