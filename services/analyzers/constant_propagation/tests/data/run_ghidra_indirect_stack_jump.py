#!/usr/bin/env python3
"""Compare Ghidra's computed-jump and Shared Return behavior on unowned code."""

from __future__ import annotations

import json
import shutil
import sys
import tempfile
from pathlib import Path


def main() -> int:
    """Disassemble the orphan block, run Ghidra's original analyzers, and record its edge."""
    if len(sys.argv) != 3:
        raise RuntimeError("Usage: run_ghidra_indirect_stack_jump.py <input.exe> <output.json>")
    input_path = Path(sys.argv[1]).resolve()
    output_path = Path(sys.argv[2]).resolve()

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from ghidra.app.cmd.analysis import SharedReturnAnalysisCmd
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.app.plugin.core.analysis import ConstantPropagationAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor
    from java.io import File

    parent = Path(tempfile.mkdtemp(prefix="ghidra_indirect_stack_jump_"))
    project = None
    try:
        project = GhidraProject.createProject(str(parent), "indirect_stack_jump", False)
        program = project.importProgram(File(str(input_path)))
        if program is None:
            raise RuntimeError(f"Ghidra failed to import {input_path}")

        symbols = program.getSymbolTable()

        def export(name: str):
            """Return the fixture export address or raise with a precise missing-symbol error."""
            iterator = symbols.getSymbols(name)
            if not iterator.hasNext():
                raise RuntimeError(f"Fixture export is missing: {name}")
            return iterator.next().getAddress()

        orphan = export("orphan_stack_jump")
        jump = export("computed_jump_site")
        target = export("computed_target")
        listing = program.getListing()
        transaction = program.startTransaction("Prepare indirect stack jump fixture")
        committed = False
        try:
            orphan_set = AddressSet(orphan, jump.add(3))
            disassemble = DisassembleCommand(orphan_set, orphan_set, False)
            disassemble.enableCodeAnalysis(False)
            if not disassemble.applyTo(program):
                raise RuntimeError(f"Orphan-block disassembly failed: {disassemble.getStatusMsg()}")

            target_set = AddressSet(target, target)
            target_disassembly = DisassembleCommand(target_set, target_set, False)
            target_disassembly.enableCodeAnalysis(False)
            if not target_disassembly.applyTo(program):
                raise RuntimeError(f"Target disassembly failed: {target_disassembly.getStatusMsg()}")
            if program.getFunctionManager().getFunctionAt(target) is None:
                if not CreateFunctionCmd(target).applyTo(program):
                    raise RuntimeError("Could not seed the known destination function")

            analyzer = ConstantPropagationAnalyzer("x86")
            if not analyzer.added(program, orphan_set, TaskMonitor.DUMMY, MessageLog()):
                raise RuntimeError("Ghidra Constant Propagation rejected the orphan code scope")

            before = [
                {
                    "type": str(reference.getReferenceType()),
                    "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                }
                for reference in program.getReferenceManager().getFlowReferencesFrom(jump)
            ]

            shared_scope = AddressSet(target, target)
            command = SharedReturnAnalysisCmd(shared_scope, False, False)
            if not command.applyTo(program):
                raise RuntimeError("Ghidra Shared Return rejected the known-function scope")
            instruction = listing.getInstructionAt(jump)
            after = [
                {
                    "type": str(reference.getReferenceType()),
                    "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                }
                for reference in program.getReferenceManager().getFlowReferencesFrom(jump)
            ]
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        result = {
            "input": str(input_path),
            "orphan_entry": f"0x{int(orphan.getOffset()):X}",
            "computed_jump_site": f"0x{int(jump.getOffset()):X}",
            "target": f"0x{int(target.getOffset()):X}",
            "source_function_owner": (
                str(program.getFunctionManager().getFunctionContaining(orphan))
                if program.getFunctionManager().getFunctionContaining(orphan) is not None
                else None
            ),
            "references_before_shared_return": before,
            "flow_override_after_shared_return": str(instruction.getFlowOverride()),
            "references_after_shared_return": after,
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
