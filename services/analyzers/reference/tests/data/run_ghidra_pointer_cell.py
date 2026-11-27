"""Compare Ghidra's pointer-cell Listing effects with the native Reference fixture contract."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_oracle_helpers(runner_path: Path):
    """Load the repository's shared exact analyzer-selection helper.

    @param runner_path Path to `tests/ghidra_analysis_oracle/data/run_ghidra.py`.
    @return Imported helper module exposing Ghidra analyzer configuration.
    @raises RuntimeError If the shared helper cannot be imported.
    """
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {runner_path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def exported_address(program, name: str):
    """Resolve a fixture export without relying on linker-selected addresses.

    @param program Imported Ghidra program containing the fixture exports.
    @param name Exact exported label requested by the probe.
    @return Ghidra address corresponding to the export.
    @raises RuntimeError If the fixture export is missing.
    """
    symbols = program.getSymbolTable().getSymbols(name)
    if not symbols.hasNext():
        raise RuntimeError(f"The imported fixture does not expose {name}")
    return symbols.next().getAddress()


def address_text(address) -> str:
    """Format an address using the stable uppercase hexadecimal notation used by native reports.

    @param address Ghidra address to serialize.
    @return Address string such as `0x140001000`.
    """
    return f"0x{int(address.getOffset()):X}"


def pointer_cell_state(program, address) -> dict[str, object]:
    """Capture the cell's datatype, value, and outgoing relations at one analysis phase.

    @param program Ghidra program whose Listing and ReferenceManager are queried.
    @param address Exact pointer-cell start address.
    @return JSON-compatible pointer data and outgoing reference evidence.
    """
    listing = program.getListing()
    data = listing.getDataAt(address)
    outgoing = []
    # Ghidra exposes this particular lookup as a Java array, unlike the address iterators used elsewhere.
    for reference in program.getReferenceManager().getReferencesFrom(address):
        outgoing.append(
            {
                "target": address_text(reference.getToAddress()),
                "type": str(reference.getReferenceType()),
                "source_kind": str(reference.getSource()),
            }
        )
    return {
        "datatype": str(data.getDataType().getName()) if data is not None else None,
        "length": int(data.getLength()) if data is not None else None,
        "value": str(data.getValue()) if data is not None else None,
        "outgoing_references": outgoing,
    }


def main() -> int:
    """Run the exact current analyzer set and write before/after pointer-cell evidence.

    @return Zero when the Ghidra analysis and JSON output complete successfully.
    @raises RuntimeError If import or analyzer-set configuration fails.
    """
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    runner_path = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    helpers = load_oracle_helpers(runner_path)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_pointer_cell_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_pointer_cell", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported fixture")

        # Explicitly list the entry source first so this probe isolates Reference's pointer option from entry discovery.
        from ghidra.app.cmd.disassemble import DisassembleCommand
        from ghidra.program.model.address import AddressSet

        entry = exported_address(program, "reference_pointer_entry")
        source_range = AddressSet(entry, entry)
        command = DisassembleCommand(source_range, source_range, False)
        command.enableCodeAnalysis(False)
        if not command.applyTo(program):
            raise RuntimeError(f"Could not pre-disassemble the pointer-cell reader: {command.getStatusMsg()}")

        selected = "ASCII Strings" if len(sys.argv) > 4 and sys.argv[4] == "ascii-only" else "Reference,ASCII Strings"
        enabled, _, _, _, _ = helpers.configure_analysis(project, program, selected, [], None)
        expected = ["ASCII Strings"] if selected == "ASCII Strings" else ["ASCII Strings", "Reference"]
        if enabled != expected:
            raise RuntimeError(f"Unexpected selected analyzer set: {enabled}")

        cell = exported_address(program, "reference_pointer_cell")
        entry = exported_address(program, "reference_pointer_entry")
        # The code target is deliberately unexported, so read its preferred VA from the relocation-bearing cell.
        target = program.getAddressFactory().getDefaultAddressSpace().getAddress(program.getMemory().getLong(cell))
        relocations = program.getRelocationTable()
        before = {
            "cell": address_text(cell),
            "target": address_text(target),
            "entry": address_text(entry),
            "cell_state": pointer_cell_state(program, cell),
            "has_relocation": bool(relocations.hasRelocation(cell)),
            "entry_instruction_before": str(program.getListing().getInstructionAt(entry)),
        }
        project.analyze(program)
        instruction = program.getListing().getInstructionAt(entry)
        result = {
            "enabled_analyzers": enabled,
            "before": before,
            "after": {
                "cell_state": pointer_cell_state(program, cell),
                "target_instruction": str(program.getListing().getInstructionAt(target)),
                "target_function_exists": program.getFunctionManager().getFunctionAt(target) is not None,
                "entry_instruction": str(instruction) if instruction is not None else None,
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
