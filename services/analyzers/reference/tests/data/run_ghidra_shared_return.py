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


def main() -> int:
    """Run the six-analyzer profile and export the source jump's final Listing state."""
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    if len(sys.argv) != 4:
        raise RuntimeError("Usage: run_ghidra_shared_return.py <exe> <run_ghidra.py> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    runner_path = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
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
        before = {
            "function_count": count_local_functions(program),
            "source_instruction": instruction_snapshot(program, source_address),
            "source_function": function_snapshot(program, source_address),
            "target_function": function_snapshot(program, target_address),
        }
        enabled, missing, parameters, _, _ = helpers.configure_analysis(project, program, ANALYZER_SET, [], None)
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
            "source_address": f"0x{int(source_address.getOffset()):X}",
            "target_address": f"0x{int(target_address.getOffset()):X}",
            "function_count_before": before["function_count"],
            "function_count_after": count_local_functions(program),
            "source_before": before["source_instruction"],
            "source_after": source_after,
            "source_function_after": function_snapshot(program, source_address),
            "target_function_before": before["target_function"],
            "target_function_after": function_snapshot(program, target_address),
            "analysis_seconds": elapsed,
            "analyzer_parameters": {
                name: [{"name": row[0], "type": row[1], "value": row[2]} for row in rows]
                for name, rows in parameters.items()
            },
        }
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
