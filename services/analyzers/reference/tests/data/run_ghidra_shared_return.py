"""Compare Ghidra Reference and Shared Return Calls scheduling on a tiny mixed-pointer fixture."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
import time
from pathlib import Path


ANALYZER_SET = (
    "Create Address Tables,Disassemble Entry Points,Function Start Search,Reference,"
    "Subroutine References,Shared Return Calls"
)


def load_analysis_helpers(runner_path: Path):
    """Load the shared analyzer-option adapter used by the matched oracle runner."""
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {runner_path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def optional_symbol_address(program, name: str):
    """Resolve a symbol when the fixture exports it, allowing hidden targets to remain unseeded."""
    symbols = program.getSymbolTable().getSymbols(name)
    return symbols.next().getAddress() if symbols.hasNext() else None


def count_local_functions(program) -> int:
    """Count non-external functions so the report can show fixture growth across the analyzer run."""
    iterator = program.getFunctionManager().getFunctions(True)
    count = 0
    while iterator.hasNext():
        if not iterator.next().isExternal():
            count += 1
    return count


def instruction_snapshot(program, address) -> dict[str, object] | None:
    """Return bounded instruction and outgoing-reference facts for the hidden tail-jump source."""
    instruction = program.getListing().getInstructionAt(address)
    if instruction is None:
        return None
    outgoing = []
    references = program.getReferenceManager().getReferencesFrom(address)
    for reference in references:
        outgoing.append(
            {
                "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                "type": str(reference.getReferenceType()),
            }
        )
    override = None
    if hasattr(instruction, "getFlowOverride"):
        override = str(instruction.getFlowOverride())
    return {
        "text": str(instruction),
        "flow_type": str(instruction.getFlowType()),
        "flow_override": override,
        "references": outgoing,
    }


def function_snapshot(program, address) -> dict[str, object] | None:
    """Capture one exact function entry and its bounded body span when Ghidra created it."""
    if address is None:
        return None
    function = program.getFunctionManager().getFunctionAt(address)
    if function is None:
        return None
    body = function.getBody()
    return {
        "entry": f"0x{int(function.getEntryPoint().getOffset()):X}",
        "name": str(function.getName()),
        "body_min": f"0x{int(body.getMinAddress().getOffset()):X}" if not body.isEmpty() else None,
        "body_max": f"0x{int(body.getMaxAddress().getOffset()):X}" if not body.isEmpty() else None,
        "thunk": bool(function.isThunk()),
    }


def function_inventory(program) -> list[dict[str, object]]:
    """Capture fixture function entries and bodies for auditing Shared Return's neighboring boundaries."""
    rows = []
    iterator = program.getFunctionManager().getFunctions(True)
    while iterator.hasNext():
        function = iterator.next()
        if function.isExternal():
            continue
        body = function.getBody()
        rows.append(
            {
                "entry": f"0x{int(function.getEntryPoint().getOffset()):X}",
                "name": str(function.getName()),
                "body_min": f"0x{int(body.getMinAddress().getOffset()):X}" if not body.isEmpty() else None,
                "body_max": f"0x{int(body.getMaxAddress().getOffset()):X}" if not body.isEmpty() else None,
            }
        )
    return rows


def direct_relative_jump_target(program, source_address):
    """Resolve an x86 short or near relative jump from bytes without changing Listing state."""
    memory = program.getMemory()
    opcode = int(memory.getByte(source_address)) & 0xFF
    if opcode == 0xEB:
        displacement = int(memory.getByte(source_address.add(1))) & 0xFF
        if displacement & 0x80:
            displacement -= 0x100
        return source_address.add(2 + displacement)
    if opcode == 0xE9:
        displacement = sum((int(memory.getByte(source_address.add(index))) & 0xFF) << (8 * (index - 1))
                           for index in range(1, 5))
        if displacement & 0x80000000:
            displacement -= 0x100000000
        return source_address.add(5 + displacement)
    return None


def contiguous_scan_contains_source(program, source_address) -> bool:
    """Mirror SharedReturnAnalysisCmd's adjacent-function scan-set construction for one fixture address."""
    from ghidra.program.model.address import AddressSet

    function_manager = program.getFunctionManager()
    scan_set = AddressSet()
    functions = []
    iterator = function_manager.getFunctions(True)
    while iterator.hasNext():
        function = iterator.next()
        if not function.isExternal():
            functions.append(function)
    functions.sort(key=lambda function: int(function.getEntryPoint().getOffset()))
    for index, function in enumerate(functions):
        entry = function.getEntryPoint()
        if index == 0:
            scan_set.addRange(entry.getAddressSpace().getMinAddress(), entry)
        else:
            scan_set.addRange(functions[index - 1].getEntryPoint(), entry)
        body = function.getBody()
        if index + 1 == len(functions):
            scan_set.addRange(entry, entry.getAddressSpace().getMaxAddress())
        else:
            scan_set.addRange(entry, functions[index + 1].getEntryPoint().subtract(1))
        if body.getNumAddressRanges() <= 1:
            scan_set.delete(body)
    return bool(scan_set.contains(source_address))


def main() -> int:
    """Run the six-analyzer profile and export the source jump's final Listing state."""
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    if len(sys.argv) not in (4, 5, 6):
        raise RuntimeError(
            "Usage: run_ghidra_shared_return.py <exe> <run_ghidra.py> <output.json> [analyzers] [excluded_csv]"
        )
    executable = Path(sys.argv[1]).resolve()
    runner_path = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    analyzer_selection = sys.argv[4] if len(sys.argv) >= 5 else ANALYZER_SET
    excluded_analyzers = [name.strip() for name in sys.argv[5].split(",") if name.strip()] if len(sys.argv) == 6 else []
    helpers = load_analysis_helpers(runner_path)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_shared_return_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_shared_return", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported fixture")

        table_address = optional_symbol_address(program, "reference_shared_return_mixed_table")
        if table_address is None:
            table_address = optional_symbol_address(program, "reference_shared_return_gap_table")
        if table_address is None:
            raise RuntimeError("The imported fixture does not expose its shared-return pointer table")
        target_address = optional_symbol_address(program, "reference_shared_return_target")
        source_pointer = int(program.getMemory().getLong(table_address))
        source_address = program.getAddressFactory().getDefaultAddressSpace().getAddress(f"{source_pointer:X}")
        if target_address is None:
            target_address = direct_relative_jump_target(program, source_address)
        before = {
            "function_count": count_local_functions(program),
            "functions": function_inventory(program),
            "source_instruction": instruction_snapshot(program, source_address),
            "source_function": function_snapshot(program, source_address),
            "target_function": function_snapshot(program, target_address),
        }
        if target_address is not None:
            from java.lang import System

            System.setProperty("recode.sharedreturn.trace.source", f"0x{int(source_address.getOffset()):X}")
            System.setProperty("recode.sharedreturn.trace.target", f"0x{int(target_address.getOffset()):X}")
        enabled, missing, parameters, selection_mode, excluded = helpers.configure_analysis(
            project, program, analyzer_selection, excluded_analyzers, None
        )
        started = time.perf_counter()
        project.analyze(program)
        elapsed = time.perf_counter() - started
        source_after = instruction_snapshot(program, source_address)
        if target_address is None:
            target_references = program.getReferenceManager().getReferencesFrom(source_address)
            if len(target_references) > 0:
                target_address = target_references[0].getToAddress()
        if target_address is None:
            raise RuntimeError("Ghidra did not create an outgoing jump reference from the fixture source")
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "missing_analyzers": missing,
            "analyzer_selection_mode": selection_mode,
            "excluded_analyzers": excluded,
            "source_address": f"0x{int(source_address.getOffset()):X}",
            "target_address": f"0x{int(target_address.getOffset()):X}",
            "function_count_before": before["function_count"],
            "function_count_after": count_local_functions(program),
            "functions_before": before["functions"],
            "functions_after": function_inventory(program),
            "source_before": before["source_instruction"],
            "source_after": source_after,
            "source_function_after": function_snapshot(program, source_address),
            "target_function_before": before["target_function"],
            "target_function_after": function_snapshot(program, target_address),
            "source_in_contiguous_scan_set_after_profile": contiguous_scan_contains_source(program, source_address),
            "analysis_seconds": elapsed,
            "analyzer_parameters": {
                name: [{"name": row[0], "type": row[1], "value": row[2]} for row in rows]
                for name, rows in parameters.items()
            },
        }
        # Queue the same function event that AutoAnalysisManager receives for a late body change. Ghidra runs the
        # callback against the current Program state when the task drains; the callback does not receive a snapshot
        # of references as they existed when the function event was first queued. Re-publish the source edge only
        # after queueing the event, so the fixture verifies that exact ordering rather than merely replaying a callback
        # over a reference that was already present at enqueue time.
        from ghidra.app.plugin.core.analysis import AutoAnalysisManager
        from ghidra.program.model.address import AddressSet
        from ghidra.program.model.symbol import RefType, SourceType

        callback_scope = AddressSet()
        selected_boundary = optional_symbol_address(program, "reference_shared_return_boundary_next")
        if selected_boundary is not None:
            callback_scope.add(selected_boundary, selected_boundary)
        else:
            function_iterator = program.getFunctionManager().getFunctions(True)
            while function_iterator.hasNext():
                function = function_iterator.next()
                if not function.isExternal():
                    callback_scope.add(function.getEntryPoint(), function.getEntryPoint())
        callback_scope_entries = []
        scope_iterator = callback_scope.getAddresses(True)
        while scope_iterator.hasNext():
            callback_scope_entries.append(f"0x{int(scope_iterator.next().getOffset()):X}")
        result["shared_return_callback_scope_entries"] = callback_scope_entries
        result["target_function_after_profile_before_probe"] = function_snapshot(program, target_address)
        analysis_manager = AutoAnalysisManager.getAnalysisManager(program)
        analysis_manager.functionDefined(callback_scope)
        result["shared_return_function_event_scheduled"] = True
        reference_manager = program.getReferenceManager()
        queued_source_reference = None
        for reference in reference_manager.getReferencesFrom(source_address):
            if reference.getToAddress().equals(target_address) and reference.getReferenceType().isJump():
                queued_source_reference = reference
                break
        if queued_source_reference is None:
            raise RuntimeError("The queued-callback probe could not find the source jump reference to republish")
        source_reference_type = queued_source_reference.getReferenceType()
        source_reference_source = queued_source_reference.getSource()
        source_reference_operand = queued_source_reference.getOperandIndex()
        transaction = program.startTransaction("Republish jump reference after Shared Return callback enqueue")
        committed = False
        try:
            reference_manager.delete(queued_source_reference)
            republished_reference = reference_manager.addMemoryReference(
                source_address,
                target_address,
                source_reference_type,
                source_reference_source,
                source_reference_operand,
            )
            result["reference_republished_after_function_event_enqueue"] = republished_reference is not None
            committed = True
        finally:
            program.endTransaction(transaction, committed)
        project.analyze(program)
        result["target_function_after_scheduled_shared_return_callback"] = function_snapshot(program, target_address)
        result["source_after_scheduled_shared_return_callback"] = instruction_snapshot(program, source_address)
        result["target_function_after_shared_return_callback_queue"] = function_snapshot(program, target_address)
        result["function_count_after_shared_return_callback_queue"] = count_local_functions(program)
        if result["target_function_after_scheduled_shared_return_callback"] is None:
            raise RuntimeError("Ghidra's queued function callback did not see the jump reference added after enqueue")
        if (
            result["source_after_scheduled_shared_return_callback"] is None
            or result["source_after_scheduled_shared_return_callback"]["flow_override"] != "CALL_RETURN"
        ):
            raise RuntimeError("Ghidra did not apply CALL_RETURN after processing the newly visible target")
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        project.close()
        project = None
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
