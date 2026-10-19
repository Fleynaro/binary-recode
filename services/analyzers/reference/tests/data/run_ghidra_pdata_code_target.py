"""Check whether the exact three-analyzer Ghidra run decodes a CTA target with a .pdata stub."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_oracle_helpers(repo_root: Path):
    """Load the repository's exact analyzer-selection helper.

    @param repo_root Repository containing `tests/ghidra_analysis_oracle/data/run_ghidra.py`.
    @return Module that configures named or explicit Ghidra analyzer sets.
    @raises RuntimeError If the helper script cannot be loaded.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def exported_address(program, name: str):
    """Resolve one exported test function without assuming a linker-selected address.

    @param program Imported Ghidra program containing the fixture's PE exports.
    @param name Exact C-linkage symbol name exported by the fixture.
    @return Ghidra address of the symbol.
    @raises RuntimeError If the export was not imported.
    """
    symbols = program.getSymbolTable().getSymbols(name)
    if not symbols.hasNext():
        raise RuntimeError(f"The imported fixture does not expose {name}")
    return symbols.next().getAddress()


def listing_instruction_rows(program, start, limit: int = 32) -> list[dict[str, str]]:
    """Return a bounded instruction sequence beginning at a function entry.

    @param program Program whose Listing contains the current result of analysis.
    @param start Expected instruction start address.
    @param limit Maximum rows retained to keep fixture reports small.
    @return Address, rendered instruction, and inclusive end address for each instruction.
    """
    listing = program.getListing()
    instruction = listing.getInstructionAt(start)
    rows = []
    while instruction is not None and len(rows) < limit:
        rows.append(
            {
                "address": f"0x{int(instruction.getMinAddress().getOffset()):X}",
                "text": str(instruction),
                "end_address": f"0x{int(instruction.getMaxAddress().getOffset()):X}",
            }
        )
        instruction = listing.getInstructionAfter(instruction.getMaxAddress())
    return rows


def pointer_table_rows(program, start, count: int = 3) -> list[dict[str, str | None]]:
    """Capture the small exported pointer run before and after address-table analysis.

    @param program Ghidra program whose Listing contains imported or analyzed data.
    @param start Exported address of the fixture's relocation-backed pointer run.
    @param count Maximum pointer cells to inspect, including the zero sentinel.
    @return Cell address, datatype, and resolved pointer target for each defined cell.
    """
    listing = program.getListing()
    pointer_size = int(program.getDefaultPointerSize())
    rows = []
    for index in range(count):
        cell = start.add(index * pointer_size)
        data = listing.getDataAt(cell)
        value = data.getValue() if data is not None else None
        rows.append(
            {
                "cell": f"0x{int(cell.getOffset()):X}",
                "datatype": str(data.getDataType().getName()) if data is not None else None,
                "value": str(value) if value is not None else None,
            }
        )
    return rows


def incoming_reference_rows(program, target) -> list[dict[str, str]]:
    """Expose loader-created reference provenance at a candidate without changing the Listing.

    @param program Imported program whose ReferenceManager is inspected before analysis.
    @param target Function entry or embedded byte whose incoming references are relevant.
    @return Source, type, and source-kind facts for every exact incoming edge.
    """
    references = program.getReferenceManager().getReferencesTo(target)
    rows = []
    while references.hasNext():
        reference = references.next()
        rows.append(
            {
                "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "source_kind": str(reference.getSource()),
            }
        )
    return rows


def pdata_runtime_function_rows(program, target) -> list[dict[str, object]]:
    """Capture the loader-created x64 `.pdata` row and both IBO32 field references.

    @param program Imported fixture whose Listing and ReferenceManager still represent loader state.
    @param target Exported unwind-backed function entry used to select its runtime-function row.
    @return Row datatype/extent and outgoing references from BeginAddress and UnwindInfoAddressOrData.
    """
    listing = program.getListing()
    memory = program.getMemory()
    reference_manager = program.getReferenceManager()
    incoming = reference_manager.getReferencesTo(target)
    rows = []
    while incoming.hasNext():
        reference = incoming.next()
        source = reference.getFromAddress()
        block = memory.getBlock(source)
        if block is None or str(block.getName()) != ".pdata":
            # Export metadata and code references are not evidence about the runtime-function datatype contract.
            continue
        data = listing.getDataContaining(source)
        if data is None:
            continue
        row_start = data.getMinAddress()
        fields = []
        for field_offset in (0, 8):
            field_address = row_start.add(field_offset)
            field_references = []
            for field_reference in reference_manager.getReferencesFrom(field_address):
                field_references.append(
                    {
                        "source": f"0x{int(field_reference.getFromAddress().getOffset()):X}",
                        "target": f"0x{int(field_reference.getToAddress().getOffset()):X}",
                        "type": str(field_reference.getReferenceType()),
                        "source_kind": str(field_reference.getSource()),
                    }
                )
            fields.extend(field_references)
        rows.append(
            {
                "address": f"0x{int(row_start.getOffset()):X}",
                "datatype": str(data.getDataType().getName()),
                "length": int(data.getLength()),
                "field_references": fields,
            }
        )
    return rows


def function_instruction_count(program, function) -> int:
    """Count only Listing instructions whose addresses belong to the function body.

    @param program Program whose Listing is compared with the function's address set.
    @param function Function whose body is counted, including an imported one-byte placeholder.
    @return Number of Listing instructions contained in the function body.
    """
    instructions = program.getListing().getInstructions(function.getBody(), True)
    count = 0
    while instructions.hasNext():
        instructions.next()
        count += 1
    return count


def main() -> int:
    """Run the matched analyzer set and record whether it expands a provider function stub.

    @return Zero after the before/after fixture evidence has been written.
    @raises RuntimeError If Ghidra import, analyzer selection, or the target behavior is invalid.
    """
    if len(sys.argv) != 4:
        raise RuntimeError("Usage: run_ghidra_pdata_code_target.py <input.exe> <repository-root> <output.json>")
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_pdata_code_target_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_pdata_code_target", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported fixture")

        target = exported_address(program, "reference_pdata_code_target")
        table = exported_address(program, "reference_pdata_mixed_table")
        initial_function = program.getFunctionManager().getFunctionAt(target)
        before = {
            "function_present": initial_function is not None,
            "instruction_present": program.getListing().getInstructionAt(target) is not None,
            "function_body_bytes": int(initial_function.getBody().getNumAddresses())
            if initial_function is not None
            else 0,
            "function_instruction_count": function_instruction_count(program, initial_function)
            if initial_function is not None
            else 0,
            "incoming_references": incoming_reference_rows(program, target),
            "pdata_runtime_function_rows": pdata_runtime_function_rows(program, target),
            "table_cells": pointer_table_rows(program, table),
        }
        enabled, _, parameters, _, _ = helpers.configure_analysis(
            project, program, "Create Address Tables,Reference,ASCII Strings", [], None
        )
        expected = ["ASCII Strings", "Create Address Tables", "Reference"]
        if enabled != expected:
            raise RuntimeError(f"Unexpected analyzer set: {enabled}")
        project.analyze(program)

        listing = program.getListing()
        instructions = listing_instruction_rows(program, target)
        function = program.getFunctionManager().getFunctionAt(target)
        table_after = pointer_table_rows(program, table)
        final_function_instruction_count = function_instruction_count(program, function) if function is not None else 0
        target_value = int(target.getOffset())
        table_points_to_target = any(
            cell["value"] is not None and int(cell["value"], 16) == target_value for cell in table_after
        )
        raw = bytes((0x55, 0x6E, 0x6B, 0x6E, 0x6F, 0x77, 0x6E, 0x00))
        memory = program.getMemory()
        candidate = None
        for block in memory.getBlocks():
            if not block.isInitialized() or not block.isRead():
                continue
            cursor = block.getStart()
            end = block.getEnd()
            while cursor.add(len(raw) - 1) <= end:
                candidate_bytes = bytes(memory.getByte(cursor.add(index)) & 0xFF for index in range(len(raw)))
                if candidate_bytes == raw:
                    candidate = cursor.add(1)
                    break
                cursor = cursor.add(1)
            if candidate is not None:
                break
        candidate_unit = listing.getCodeUnitContaining(candidate) if candidate is not None else None
        candidate_instruction = listing.getInstructionContaining(candidate) if candidate is not None else None
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "analyzer_parameters": parameters,
            "function_entry": f"0x{int(target.getOffset()):X}",
            "before_analysis": before,
            "table_cells_after_analysis": table_after,
            "table_points_to_target": table_points_to_target,
            "after_analysis": {
                "function_present": function is not None,
                "function_body_bytes": int(function.getBody().getNumAddresses()) if function is not None else 0,
                "function_instruction_count": final_function_instruction_count,
                "instruction_count": len(instructions),
                "instructions": instructions,
                "ascii_immediate_candidate": f"0x{int(candidate.getOffset()):X}" if candidate is not None else None,
                "candidate_code_unit": type(candidate_unit).__name__ if candidate_unit is not None else None,
                "candidate_instruction": str(candidate_instruction) if candidate_instruction is not None else None,
                "candidate_is_code_owned": candidate_instruction is not None,
            },
        }
        if before["function_instruction_count"] != 0:
            raise RuntimeError("The imported one-byte .pdata body must not contain Listing instructions before analysis")
        pdata_rows = before["pdata_runtime_function_rows"]
        if len(pdata_rows) != 1 or pdata_rows[0]["datatype"] != "_IMAGE_RUNTIME_FUNCTION_ENTRY" or pdata_rows[0]["length"] != 12:
            raise RuntimeError("The target must have one imported 12-byte _IMAGE_RUNTIME_FUNCTION_ENTRY row")
        pdata_sources = {reference["source"] for reference in pdata_rows[0]["field_references"]}
        if len(pdata_sources) != 2 or any(
            reference["type"] != "DATA" or reference["source_kind"] != "DEFAULT"
            for reference in pdata_rows[0]["field_references"]
        ):
            raise RuntimeError("Both IBO32 fields must create loader-owned DEFAULT DATA references before analysis")
        if not table_points_to_target or len(instructions) < 2:
            raise RuntimeError("Ghidra did not decode the .pdata-backed target reached through the mixed CTA table")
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
