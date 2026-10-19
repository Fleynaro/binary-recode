"""Compare Ghidra Reference decisions when base and interior reads arrive in separate callbacks.

This fixture probe disassembles one source instruction at a time and directly invokes the original Java analyzer on
each newly added Listing range. It isolates callback timing from whole-program scheduling so the native event-batch
regressions can be compared against Ghidra's own Reference implementation.
"""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_oracle_helpers(repo_root: Path):
    """Load the shared Ghidra analyzer-selection helper.

    Args:
        repo_root: Repository root containing the generic oracle runner.

    Returns:
        The runner module that can enable only Ghidra's Reference analyzer.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra oracle helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def export_address(program: object, name: str) -> object:
    """Resolve a named fixture export.

    Args:
        program: Imported Ghidra Program containing the fixture.
        name: Exact exported symbol to look up.

    Returns:
        The exported Ghidra Address.

    Raises:
        RuntimeError: If the test fixture does not expose the requested symbol.
    """
    symbols = program.getSymbolTable().getSymbols(name)
    if not symbols.hasNext():
        raise RuntimeError(f"Missing expected fixture export {name}")
    return symbols.next().getAddress()


def data_row(program: object, address: object) -> dict[str, object] | None:
    """Describe the data unit Ghidra currently owns at the string target.

    Args:
        program: Program whose Listing is inspected.
        address: Exported string start address.

    Returns:
        Data type, length, and value when defined, otherwise None.
    """
    data = program.getListing().getDataAt(address)
    if data is None:
        return None
    return {
        "datatype": str(data.getDataType().getName()),
        "length": int(data.getLength()),
        "value": str(data.getValue()),
    }


def references_to(program: object, address: object) -> list[dict[str, str]]:
    """Return incoming references at one address after a callback.

    Args:
        program: Program whose ReferenceManager is inspected.
        address: Target address for the incoming-reference query.

    Returns:
        Bounded source, target, and reference-kind facts.
    """
    iterator = program.getReferenceManager().getReferencesTo(address)
    rows = []
    while iterator.hasNext() and len(rows) < 32:
        reference = iterator.next()
        rows.append(
            {
                "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "source_kind": str(reference.getSource()),
            }
        )
    return rows


def main() -> int:
    """Run Java Reference with incremental or batched source callbacks.

    Args:
        None. Command-line inputs are the fixture executable, repository root, output JSON path, and optional callback
        mode (`incremental` or `batched`).

    Returns:
        Zero after the phase observations are written.

    Raises:
        RuntimeError: When fixture imports, symbols, disassembly, or analyzer setup fail.
    """
    if len(sys.argv) not in (4, 5):
        raise RuntimeError(
            "Usage: run_ghidra_incremental_reference_callbacks.py <fixture.exe> <repo-root> <output.json> "
            "[incremental|batched]"
        )
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    callback_mode = sys.argv[4].strip().lower() if len(sys.argv) == 5 else "incremental"
    if callback_mode not in {"incremental", "batched"}:
        raise RuntimeError(f"Unsupported callback mode {callback_mode!r}; use incremental or batched")

    import pyghidra

    pyghidra.start()
    helpers = load_oracle_helpers(repo_root)
    from ghidra.app.plugin.core.analysis import AutoAnalysisManager
    from ghidra.app.util.importer import MessageLog
    from ghidra.program.disassemble import Disassembler
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor
    from ghidra.base.project import GhidraProject
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_reference_incremental_callbacks_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "reference_incremental_callbacks", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the imported fixture")

        code_start = export_address(program, "reference_table_interior_code_target")
        string_start = export_address(program, "reference_table_interior_string")
        interior_target = string_start.add(10)
        enabled, missing, parameters, _, _ = helpers.configure_analysis(project, program, "Reference", [], None)
        if missing:
            raise RuntimeError(f"Ghidra does not provide the Reference analyzer: {missing}")
        analyzer = AutoAnalysisManager.getAnalysisManager(program).getAnalyzer("Reference")
        if analyzer is None:
            raise RuntimeError("Ghidra did not register the Reference analyzer")
        disassembler = Disassembler.getDisassembler(program, TaskMonitor.DUMMY, None)
        first_range = AddressSet(code_start, code_start.add(6))
        first_disassembled = disassembler.disassemble(code_start, first_range, False)
        first_instruction = program.getListing().getInstructionAt(code_start)
        if first_instruction is None:
            raise RuntimeError("Ghidra could not disassemble the fixture's base-read instruction")
        first_callback_changed = None
        if callback_mode == "incremental":
            first_callback_changed = bool(
                analyzer.added(
                    program,
                    AddressSet(first_instruction.getMinAddress(), first_instruction.getMaxAddress()),
                    TaskMonitor.DUMMY,
                    MessageLog(),
                )
            )
        after_first = {
            "disassembled_range_count": int(first_disassembled.getNumAddressRanges()),
            "instruction": str(first_instruction),
            "instruction_start": f"0x{int(first_instruction.getMinAddress().getOffset()):X}",
            "instruction_end": f"0x{int(first_instruction.getMaxAddress().getOffset()):X}",
            "callback_changed": first_callback_changed,
            "reference_callback_invoked": callback_mode == "incremental",
            "string": data_row(program, string_start),
            "base_references": references_to(program, string_start),
            "interior_references": references_to(program, interior_target),
        }

        second_start = first_instruction.getMaxAddress().add(1)
        second_range = AddressSet(second_start, second_start.add(6))
        second_disassembled = disassembler.disassemble(second_start, second_range, False)
        second_instruction = program.getListing().getInstructionAt(second_start)
        if second_instruction is None:
            raise RuntimeError("Ghidra could not disassemble the fixture's later interior-read instruction")
        callback_range = AddressSet(second_instruction.getMinAddress(), second_instruction.getMaxAddress())
        if callback_mode == "batched":
            # The single batched callback receives both code units after both disassembly-created references exist.
            callback_range = AddressSet(first_instruction.getMinAddress(), second_instruction.getMaxAddress())
        second_callback_changed = bool(
            analyzer.added(program, callback_range, TaskMonitor.DUMMY, MessageLog())
        )
        after_second = {
            "disassembled_range_count": int(second_disassembled.getNumAddressRanges()),
            "instruction": str(second_instruction),
            "instruction_start": f"0x{int(second_instruction.getMinAddress().getOffset()):X}",
            "instruction_end": f"0x{int(second_instruction.getMaxAddress().getOffset()):X}",
            "callback_changed": second_callback_changed,
            "string": data_row(program, string_start),
            "base_references": references_to(program, string_start),
            "interior_references": references_to(program, interior_target),
        }
        result = {
            "input": str(executable),
            "callback_mode": callback_mode,
            "enabled_analyzers": enabled,
            "analyzer_parameters": parameters,
            "string_address": f"0x{int(string_start.getOffset()):X}",
            "interior_address": f"0x{int(interior_target.getOffset()):X}",
            "after_first_instruction_stage": after_first,
            "after_final_reference_callback": after_second,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
