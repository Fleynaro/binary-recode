"""Capture Ghidra PARAM references for a branch fan-in that exceeds the native candidate budget."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


TARGET_NAMES = tuple(f"parameter_reference_many_branch_target_{index:02d}" for index in range(20))


def load_fixture_helpers(repo_root: Path):
    """Load the established Ghidra fixture helpers without duplicating their address and row formats.

    @param repo_root Backend repository containing the shared Ghidra runner and fixture probe.
    @return Imported fixture probe module and its canonical analyzer configuration helper module.
    @raises RuntimeError If either helper module cannot be imported.
    """
    probe_path = repo_root / "services" / "analyzers" / "constant_propagation" / "tests" / "data" / "run_ghidra_parameter_pointer_reference.py"
    spec = importlib.util.spec_from_file_location("parameter_pointer_reference_probe", probe_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load the existing fixture probe from {probe_path}")
    probe = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(probe)
    return probe, probe.load_oracle_helpers(repo_root)


def prepare_branch_function(program, address) -> None:
    """Decode only the exported branch fixture and create its function before the analyzer queue runs.

    @param program Imported Ghidra program whose executable fixture code is still undefined.
    @param address Exported start address of the twenty-way branch function.
    @return Nothing; commits the decoded instructions and function body in one program transaction.
    @raises RuntimeError If Ghidra cannot disassemble the fixture or create its function.
    """
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.program.model.address import AddressSet

    addresses = AddressSet()
    addresses.add(address)
    executable = AddressSet()
    for block in program.getMemory().getBlocks():
        if block.isExecute():
            executable.add(block.getStart(), block.getEnd())
    transaction = program.startTransaction("Prepare branch-candidate fixture")
    committed = False
    try:
        command = DisassembleCommand(addresses, executable, True)
        command.enableCodeAnalysis(False)
        if not command.applyTo(program):
            raise RuntimeError(f"Ghidra could not disassemble the branch fixture: {command.getStatusMsg()}")
        if program.getFunctionManager().getFunctionAt(address) is None:
            CreateFunctionCmd(address).applyTo(program)
        if program.getFunctionManager().getFunctionAt(address) is None:
            raise RuntimeError(f"Ghidra could not create a function at {address}")
        committed = True
    finally:
        program.endTransaction(transaction, committed)


def main() -> int:
    """Run the same Ghidra analyzer subset and assert that every branch target gets a PARAM reference.

    @return Zero when all twenty feasible argument values create their expected PARAM reference.
    @raises RuntimeError If the fixture, analyzer selection, or any expected reference is missing.
    """
    if len(sys.argv) != 4:
        raise RuntimeError(
            "Usage: probe_ghidra_parameter_candidate_budget.py <input.exe> <repo-root> <output.json>"
        )
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    probe, helpers = load_fixture_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_parameter_candidate_budget_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "parameter_candidate_budget", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import the branch-candidate fixture from {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the branch-candidate fixture")

        entry = probe.exported_address(program, "parameter_reference_many_branch_entry")
        prepare_branch_function(program, entry)
        enabled, _, parameters, _, _ = helpers.configure_analysis(
            project, program, ",".join(probe.REFERENCE_STAGE_ANALYZERS), [], None
        )
        if set(enabled) != set(probe.REFERENCE_STAGE_ANALYZERS):
            raise RuntimeError(f"Unexpected Ghidra analyzer selection: {enabled}")
        project.analyze(program)

        function = program.getFunctionManager().getFunctionAt(entry)
        function_instructions = program.getListing().getInstructions(function.getBody(), True)
        decoded_instruction_count = 0
        branch_call_sites = []
        while function_instructions.hasNext():
            instruction = function_instructions.next()
            decoded_instruction_count += 1
            if instruction.getMnemonicString().upper().startswith("CALL"):
                branch_call_sites.append(
                    {"address": f"0x{int(instruction.getAddress().getOffset()):X}", "instruction": str(instruction)}
                )

        targets = []
        for name in TARGET_NAMES:
            address = probe.exported_address(program, name)
            reference_target = address.add(1)
            references = probe.incoming_reference_rows(program, reference_target, 1)
            targets.append(
                {
                    "name": name,
                    "address": f"0x{int(address.getOffset()):X}",
                    "interior_address": f"0x{int(reference_target.getOffset()):X}",
                    "references": references,
                    "param_references": [row for row in references if row["type"] == "PARAM"],
                }
            )
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "analyzer_parameters": parameters,
            "entry": f"0x{int(entry.getOffset()):X}",
            "function_body_instruction_count": decoded_instruction_count,
            "function_call_sites": branch_call_sites,
            "targets": targets,
            "targets_with_param_references": sum(bool(target["param_references"]) for target in targets),
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(
            json.dumps(
                {
                    "entry": result["entry"],
                    "function_body_instruction_count": decoded_instruction_count,
                    "function_call_sites": branch_call_sites,
                    "targets_with_references": sum(bool(target["references"]) for target in targets),
                    "targets_with_param_references": result["targets_with_param_references"],
                },
                indent=2,
            )
        )
        missing = [target["name"] for target in targets if not target["param_references"]]
        if missing:
            raise RuntimeError(f"Ghidra did not add PARAM references for feasible targets: {missing}")
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
