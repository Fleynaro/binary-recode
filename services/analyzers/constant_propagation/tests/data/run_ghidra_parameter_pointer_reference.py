"""Capture Ghidra's call-parameter reference and final padded string extent for the focused x64 fixture."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


ANALYZERS = (
    "Disassemble Entry Points",
    "Subroutine References",
    "x86 Constant Reference Analyzer",
    "Reference",
    "ASCII Strings",
)
REFERENCE_STAGE_ANALYZERS = tuple(name for name in ANALYZERS if name != "ASCII Strings")
EXPECTED_VALUE = "The quick brown fox jumps over the lazy dog."
EXPECTED_LENGTH = 48
PARTIAL_EXPECTED_LENGTH = 48
BRANCH_PARTIAL_EXPECTED_LENGTH = 48
ALIGNED_REFERENCE_VALUE = "PAUSE_MENU_SHARED_COMPONENTS_MP_01"
ALIGNED_REFERENCE_LENGTH = len(ALIGNED_REFERENCE_VALUE) + 1
LEA_OVERWRITE_VALUE = "LEA_TARGET_SHORT"
LEA_OVERWRITE_LENGTH = len(LEA_OVERWRITE_VALUE) + 1


def load_oracle_helpers(repo_root: Path):
    """Load the shared Ghidra analyzer-selection helper.

    @param repo_root Backend repository containing the canonical oracle runner.
    @return Module exposing analyzer configuration and option serialization helpers.
    @raises RuntimeError If the shared runner cannot be imported from the repository.
    """
    runner = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {runner}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def exported_address(program, name: str):
    """Resolve one named fixture export to its program address.

    @param program Imported Ghidra program containing the fixture's export table.
    @param name Exact C/ASM export name expected from the deterministic PE builder.
    @return The symbol address.
    @raises RuntimeError If the fixture export is missing.
    """
    symbols = list(program.getSymbolTable().getGlobalSymbols(name))
    if not symbols:
        raise RuntimeError(f"The fixture does not export {name}")
    return symbols[0].getAddress()


def incoming_reference_rows(program, start, length: int) -> list[dict[str, object]]:
    """Capture incoming references to each byte in the string's expected Listing extent.

    @param program Ghidra program after the selected analyzer schedule completes.
    @param start Exported string start whose visible bytes and end padding are inspected.
    @param length Number of target bytes to inspect, including expected end padding.
    @return JSON-safe source, target, type, provenance, operand, and source-instruction facts.
    """
    listing = program.getListing()
    manager = program.getReferenceManager()
    rows = []
    for offset in range(length):
        target = start.add(offset)
        references = manager.getReferencesTo(target)
        while references.hasNext():
            reference = references.next()
            source = reference.getFromAddress()
            instruction = listing.getInstructionAt(source)
            rows.append(
                {
                    "from": f"0x{int(source.getOffset()):X}",
                    "to": f"0x{int(target.getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "source": str(reference.getSource()),
                    "operand_index": int(reference.getOperandIndex()),
                    "instruction": str(instruction) if instruction is not None else None,
                }
            )
    return rows


def main() -> int:
    """Run the matched analyzer sequence and record both padded and Reference-owned string extents.

    @return Zero when Ghidra creates the expected PARAM relations, keeps the 48-byte parent strings, and preserves
        the shorter same-start Reference string after ASCII Strings runs.
    @raises RuntimeError If import, analyzer selection, reference discovery, or extent validation fails.
    """
    if len(sys.argv) != 4:
        raise RuntimeError(
            "Usage: run_ghidra_parameter_pointer_reference.py <input.exe> <repo-root> <output.json>"
        )
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from ghidra.program.model.data import Undefined1DataType
    from java.io import File

    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_parameter_pointer_reference_"))
    full_temporary_project = None
    project = None
    full_project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "parameter_pointer_reference", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the parameter-reference fixture")

        text_address = exported_address(program, "parameter_reference_text")
        partial_text_address = exported_address(program, "parameter_reference_partial_text")
        partial_write_address = exported_address(program, "parameter_reference_partial_write")
        call_partial_text_address = exported_address(program, "parameter_reference_call_partial_text")
        call_partial_write_address = exported_address(program, "parameter_reference_call_partial_write")
        branch_partial_text_address = exported_address(program, "parameter_reference_branch_partial_text")
        branch_partial_decoy_address = exported_address(program, "parameter_reference_branch_partial_decoy")
        branch_partial_write_address = exported_address(program, "parameter_reference_branch_partial_write")
        aligned_reference_text_address = exported_address(program, "parameter_reference_aligned_reference_text")
        aligned_reference_lea_address = exported_address(program, "parameter_reference_aligned_reference_lea")
        branch_lea_address = exported_address(program, "parameter_reference_branch_lea")
        lea_overwrite_text_address = exported_address(program, "parameter_reference_lea_overwrite_text")
        lea_overwrite_decoy_address = exported_address(program, "parameter_reference_lea_overwrite_decoy")
        entry_address = exported_address(program, "fixture_entry")
        reference_enabled, _, _, _, _ = helpers.configure_analysis(
            project, program, ",".join(REFERENCE_STAGE_ANALYZERS), [], None
        )
        if set(reference_enabled) != set(REFERENCE_STAGE_ANALYZERS):
            raise RuntimeError(f"Unexpected Reference-stage analyzer selection: {reference_enabled}")
        project.analyze(program)

        listing = program.getListing()
        reference_stage_data = listing.getDataAt(aligned_reference_text_address)
        if (
            reference_stage_data is None
            or str(reference_stage_data.getDataType().getName()) != "string"
            or str(reference_stage_data.getValue()) != ALIGNED_REFERENCE_VALUE
            or int(reference_stage_data.getLength()) != ALIGNED_REFERENCE_LENGTH
        ):
            raise RuntimeError(
                "Reference did not create the expected unpadded same-start string: "
                f"{reference_stage_data}"
            )
        reference_stage_snapshot = {
            "datatype": str(reference_stage_data.getDataType().getName()),
            "length": int(reference_stage_data.getLength()),
            "value": str(reference_stage_data.getValue()),
        }
        branch_partial_reference_rows = incoming_reference_rows(
            program, branch_partial_text_address, BRANCH_PARTIAL_EXPECTED_LENGTH
        )
        branch_partial_decoy_reference_rows = incoming_reference_rows(
            program, branch_partial_decoy_address, BRANCH_PARTIAL_EXPECTED_LENGTH
        )
        reference_stage_snapshot["branch_partial_param_references"] = [
            row for row in branch_partial_reference_rows if row["type"] == "PARAM"
        ]
        reference_stage_snapshot["branch_partial_decoy_param_references"] = [
            row for row in branch_partial_decoy_reference_rows if row["type"] == "PARAM"
        ]
        lea_overwrite_reference_data = listing.getDataAt(lea_overwrite_text_address)
        if (
            lea_overwrite_reference_data is None
            or str(lea_overwrite_reference_data.getDataType().getName()) != "string"
            or str(lea_overwrite_reference_data.getValue()) != LEA_OVERWRITE_VALUE
            or int(lea_overwrite_reference_data.getLength()) != LEA_OVERWRITE_LENGTH
        ):
            raise RuntimeError(
                "Ghidra Reference did not create the string at the direct LEA target after RDX changed values: "
                f"{lea_overwrite_reference_data}"
            )
        padding_address = aligned_reference_text_address.add(ALIGNED_REFERENCE_LENGTH)
        if (program.getMemory().getByte(padding_address) & 0xFF) != 0:
            raise RuntimeError(f"The aligned-string fixture padding byte is not zero at {padding_address}")

        # A fresh project makes all selected analyzers run as one real queue after a prior Reference-only probe.
        # The explicitly undefined Listing byte models the addressable padding unit required by getValidPadLength().
        full_temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_parameter_pointer_ascii_full_"))
        full_project = GhidraProject.createProject(str(full_temporary_project), "parameter_pointer_ascii_full", False)
        full_imported = full_project.importProgram(File(str(executable)))
        if full_imported is None:
            raise RuntimeError(f"Ghidra could not import the full-pipeline fixture from {executable}")
        full_project.saveAs(full_imported, "/", executable.name, True)
        full_project.close(full_imported)
        full_program = full_project.openProgram("/", executable.name, False)
        if full_program is None:
            raise RuntimeError("Ghidra could not reopen the full-pipeline string-growth fixture")
        text_address = exported_address(full_program, "parameter_reference_text")
        partial_text_address = exported_address(full_program, "parameter_reference_partial_text")
        partial_write_address = exported_address(full_program, "parameter_reference_partial_write")
        call_partial_text_address = exported_address(full_program, "parameter_reference_call_partial_text")
        call_partial_write_address = exported_address(full_program, "parameter_reference_call_partial_write")
        branch_partial_text_address = exported_address(full_program, "parameter_reference_branch_partial_text")
        branch_partial_decoy_address = exported_address(full_program, "parameter_reference_branch_partial_decoy")
        branch_text_add_address = exported_address(full_program, "parameter_reference_branch_text_add")
        branch_decoy_add_address = exported_address(full_program, "parameter_reference_branch_decoy_add")
        branch_partial_write_address = exported_address(full_program, "parameter_reference_branch_partial_write")
        branch_no_call_text_address = exported_address(full_program, "parameter_reference_branch_no_call_text")
        branch_no_call_decoy_address = exported_address(full_program, "parameter_reference_branch_no_call_decoy")
        branch_no_call_text_add_address = exported_address(full_program, "parameter_reference_branch_no_call_text_add")
        branch_no_call_decoy_add_address = exported_address(
            full_program, "parameter_reference_branch_no_call_decoy_add"
        )
        branch_no_call_write_address = exported_address(full_program, "parameter_reference_branch_no_call_write")
        lea_overwrite_text_address = exported_address(full_program, "parameter_reference_lea_overwrite_text")
        lea_overwrite_decoy_address = exported_address(full_program, "parameter_reference_lea_overwrite_decoy")
        aligned_reference_text_address = exported_address(
            full_program, "parameter_reference_aligned_reference_text"
        )
        entry_address = exported_address(full_program, "fixture_entry")
        full_listing = full_program.getListing()
        padding_address = aligned_reference_text_address.add(ALIGNED_REFERENCE_LENGTH)
        if (full_program.getMemory().getByte(padding_address) & 0xFF) != 0:
            raise RuntimeError(f"The aligned-string fixture padding byte is not zero at {padding_address}")
        padding_unit = full_listing.getCodeUnitContaining(padding_address)
        if padding_unit is None:
            full_listing.createData(padding_address, Undefined1DataType.dataType)
        elif str(padding_unit.getDataType().getName()) != "undefined":
            raise RuntimeError(
                f"The aligned-string padding byte is not an undefined Listing unit: {padding_unit}"
            )
        enabled, _, analyzer_parameters, _, _ = helpers.configure_analysis(
            full_project, full_program, ",".join(ANALYZERS), [], None
        )
        if set(enabled) != set(ANALYZERS):
            raise RuntimeError(f"Unexpected analyzer selection: {enabled}")
        full_project.analyze(full_program)

        full_listing = full_program.getListing()
        data = full_listing.getDataAt(text_address)
        partial_data = full_listing.getDataAt(partial_text_address)
        branch_partial_data = full_listing.getDataAt(branch_partial_text_address)
        branch_partial_decoy_data = full_listing.getDataAt(branch_partial_decoy_address)
        aligned_reference_data = full_listing.getDataAt(aligned_reference_text_address)
        lea_overwrite_data = full_listing.getDataAt(lea_overwrite_text_address)
        references = incoming_reference_rows(full_program, text_address, EXPECTED_LENGTH)
        aligned_reference_references = incoming_reference_rows(
            full_program, aligned_reference_text_address, ALIGNED_REFERENCE_LENGTH
        )
        lea_overwrite_references = incoming_reference_rows(
            full_program, lea_overwrite_text_address, LEA_OVERWRITE_LENGTH
        )
        lea_overwrite_decoy_references = incoming_reference_rows(full_program, lea_overwrite_decoy_address, 1)
        partial_references = incoming_reference_rows(full_program, partial_text_address, PARTIAL_EXPECTED_LENGTH)
        call_partial_references = incoming_reference_rows(
            full_program, call_partial_text_address, PARTIAL_EXPECTED_LENGTH
        )
        branch_partial_references = incoming_reference_rows(
            full_program, branch_partial_text_address, BRANCH_PARTIAL_EXPECTED_LENGTH
        )
        branch_partial_decoy_references = incoming_reference_rows(
            full_program, branch_partial_decoy_address, BRANCH_PARTIAL_EXPECTED_LENGTH
        )
        branch_no_call_references = incoming_reference_rows(
            full_program, branch_no_call_text_address, BRANCH_PARTIAL_EXPECTED_LENGTH
        )
        branch_no_call_decoy_references = incoming_reference_rows(
            full_program, branch_no_call_decoy_address, BRANCH_PARTIAL_EXPECTED_LENGTH
        )
        parameter_references = [row for row in references if row["type"] == "PARAM"]
        partial_parameter_references = [row for row in partial_references if row["type"] == "PARAM"]
        call_partial_parameter_references = [row for row in call_partial_references if row["type"] == "PARAM"]
        branch_partial_parameter_references = [row for row in branch_partial_references if row["type"] == "PARAM"]
        branch_partial_decoy_parameter_references = [
            row for row in branch_partial_decoy_references if row["type"] == "PARAM"
        ]
        branch_no_call_parameter_references = [row for row in branch_no_call_references if row["type"] == "PARAM"]
        branch_no_call_decoy_parameter_references = [
            row for row in branch_no_call_decoy_references if row["type"] == "PARAM"
        ]
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "analyzer_parameters": analyzer_parameters,
            "entry_address": f"0x{int(entry_address.getOffset()):X}",
            "string_address": f"0x{int(text_address.getOffset()):X}",
            "incoming_references": references,
            "parameter_references": parameter_references,
            "partial_string_address": f"0x{int(partial_text_address.getOffset()):X}",
            "partial_write_address": f"0x{int(partial_write_address.getOffset()):X}",
            "partial_incoming_references": partial_references,
            "partial_parameter_references": partial_parameter_references,
            "call_partial_string_address": f"0x{int(call_partial_text_address.getOffset()):X}",
            "call_partial_write_address": f"0x{int(call_partial_write_address.getOffset()):X}",
            "call_partial_incoming_references": call_partial_references,
            "call_partial_parameter_references": call_partial_parameter_references,
            "branch_partial_string_address": f"0x{int(branch_partial_text_address.getOffset()):X}",
            "branch_partial_decoy_address": f"0x{int(branch_partial_decoy_address.getOffset()):X}",
            "branch_partial_write_address": f"0x{int(branch_partial_write_address.getOffset()):X}",
            "branch_partial_incoming_references": branch_partial_references,
            "branch_partial_parameter_references": branch_partial_parameter_references,
            "branch_partial_decoy_incoming_references": branch_partial_decoy_references,
            "branch_partial_decoy_parameter_references": branch_partial_decoy_parameter_references,
            "branch_no_call_string_address": f"0x{int(branch_no_call_text_address.getOffset()):X}",
            "branch_no_call_decoy_address": f"0x{int(branch_no_call_decoy_address.getOffset()):X}",
            "branch_no_call_write_address": f"0x{int(branch_no_call_write_address.getOffset()):X}",
            "branch_no_call_incoming_references": branch_no_call_references,
            "branch_no_call_parameter_references": branch_no_call_parameter_references,
            "branch_no_call_decoy_incoming_references": branch_no_call_decoy_references,
            "branch_no_call_decoy_parameter_references": branch_no_call_decoy_parameter_references,
            "aligned_reference_string_address": f"0x{int(aligned_reference_text_address.getOffset()):X}",
            "aligned_reference_string_after_reference": reference_stage_snapshot,
            "aligned_reference_string_after_ascii_strings": {
                "datatype": str(aligned_reference_data.getDataType().getName())
                if aligned_reference_data is not None
                else None,
                "length": int(aligned_reference_data.getLength()) if aligned_reference_data is not None else None,
                "value": str(aligned_reference_data.getValue()) if aligned_reference_data is not None else None,
            },
            "aligned_reference_string_incoming_references": aligned_reference_references,
            "lea_overwrite_string_address": f"0x{int(lea_overwrite_text_address.getOffset()):X}",
            "lea_overwrite_string_after_ascii_strings": {
                "datatype": str(lea_overwrite_data.getDataType().getName()) if lea_overwrite_data is not None else None,
                "length": int(lea_overwrite_data.getLength()) if lea_overwrite_data is not None else None,
                "value": str(lea_overwrite_data.getValue()) if lea_overwrite_data is not None else None,
            },
            "lea_overwrite_string_incoming_references": lea_overwrite_references,
            "lea_overwrite_decoy_incoming_references": lea_overwrite_decoy_references,
            "final_string": {
                "datatype": str(data.getDataType().getName()) if data is not None else None,
                "length": int(data.getLength()) if data is not None else None,
                "value": str(data.getValue()) if data is not None else None,
            },
            "partial_final_string": {
                "datatype": str(partial_data.getDataType().getName()) if partial_data is not None else None,
                "length": int(partial_data.getLength()) if partial_data is not None else None,
                "value": str(partial_data.getValue()) if partial_data is not None else None,
            },
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        if not any(row["to"] == f"0x{int(text_address.add(1).getOffset()):X}" for row in parameter_references):
            raise RuntimeError("Ghidra did not add the expected PARAM reference to text + 1")
        if not any(
            row["type"] == "DATA"
            and row["source"] == "ANALYSIS"
            and row["from"] == f"0x{int(aligned_reference_lea_address.getOffset()):X}"
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("LEA R8,")
            for row in aligned_reference_references
        ):
            raise RuntimeError("Ghidra did not preserve the branch-joined absolute R8 LEA DATA target")
        if not any(
            row["type"] == "DATA"
            and row["source"] == "ANALYSIS"
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("LEA RDX,")
            for row in lea_overwrite_references
        ):
            raise RuntimeError("Ghidra did not reference the explicit RDX LEA target after a previous MOV constant")
        if not any(
            row["type"] == "DATA"
            and row["source"] == "ANALYSIS"
            and row["from"] == f"0x{int(branch_lea_address.getOffset()):X}"
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("LEA R8,")
            for row in lea_overwrite_references
        ):
            raise RuntimeError("Ghidra did not preserve the branch's absolute R8 LEA DATA target")
        if any(
            row["type"] == "DATA"
            and row["source"] == "ANALYSIS"
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("LEA RDX,")
            for row in lea_overwrite_decoy_references
        ):
            raise RuntimeError("Ghidra incorrectly carried the pre-LEA RDX constant to the LEA reference")
        partial_target = f"0x{int(partial_text_address.add(1).getOffset()):X}"
        if not any(
            row["to"] == partial_target
            and row["from"] == f"0x{int(partial_write_address.getOffset()):X}"
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("MOV DL,")
            for row in partial_parameter_references
        ):
            raise RuntimeError("Ghidra did not add PARAM from MOV DL,1 to the partial string + 1")
        call_partial_target = f"0x{int(call_partial_text_address.add(1).getOffset()):X}"
        if not any(
            row["to"] == call_partial_target
            and row["from"] == f"0x{int(call_partial_write_address.getOffset()):X}"
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("MOV DL,")
            for row in call_partial_parameter_references
        ):
            raise RuntimeError(
                "Ghidra did not preserve the partial RDX pointer across CALL before MOV DL,1"
            )
        branch_text_pre_partial_target = f"0x{int(branch_partial_text_address.add(0x18).getOffset()):X}"
        branch_decoy_pre_partial_target = f"0x{int(branch_partial_decoy_address.add(0x18).getOffset()):X}"
        if not any(
            row["to"] == branch_text_pre_partial_target
            and row["from"] == f"0x{int(branch_text_add_address.getOffset()):X}"
            and row["type"] == "PARAM"
            and row["operand_index"] == 0
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("ADD RDX,")
            for row in branch_partial_parameter_references
        ):
            raise RuntimeError("Ghidra did not keep the text branch's PARAM at the first joined call")
        if not any(
            row["to"] == branch_decoy_pre_partial_target
            and row["from"] == f"0x{int(branch_decoy_add_address.getOffset()):X}"
            and row["type"] == "PARAM"
            and row["operand_index"] == 0
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("ADD RDX,")
            for row in branch_partial_decoy_parameter_references
        ):
            raise RuntimeError("Ghidra did not keep the decoy branch's PARAM at the first joined call")
        branch_partial_target = f"0x{int(branch_partial_text_address.add(0x19).getOffset()):X}"
        branch_partial_decoy_target = f"0x{int(branch_partial_decoy_address.add(0x19).getOffset()):X}"
        if not any(
            row["to"] == branch_partial_target
            and row["from"] == f"0x{int(branch_partial_write_address.getOffset()):X}"
            and row["operand_index"] == 1
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("MOV DL,")
            for row in branch_partial_parameter_references
        ):
            raise RuntimeError("Ghidra did not carry the selected branch pointer through MOV DL,1")
        if any(
            row["to"] == branch_partial_decoy_target
            and row["from"] == f"0x{int(branch_partial_write_address.getOffset()):X}"
            and row["operand_index"] == 1
            and row["instruction"] is not None
            and row["instruction"].upper().startswith("MOV DL,")
            for row in branch_partial_decoy_parameter_references
        ):
            raise RuntimeError("Ghidra incorrectly fanned the post-join MOV DL PARAM to the other branch")
        branch_no_call_text_target = f"0x{int(branch_no_call_text_address.add(0x19).getOffset()):X}"
        branch_no_call_decoy_target = f"0x{int(branch_no_call_decoy_address.add(0x19).getOffset()):X}"
        for rows, target, label in (
            (branch_no_call_parameter_references, branch_no_call_text_target, "text"),
            (branch_no_call_decoy_parameter_references, branch_no_call_decoy_target, "decoy"),
        ):
            if not any(
                row["to"] == target
                and row["from"] == f"0x{int(branch_no_call_write_address.getOffset()):X}"
                and row["operand_index"] == 1
                and row["instruction"] is not None
                and row["instruction"].upper().startswith("MOV DL,")
                for row in rows
            ):
                raise RuntimeError(f"Ghidra did not preserve the {label} candidate before the first joined CALL")
        if (
            data is None
            or str(data.getDataType().getName()) != "string"
            or str(data.getValue()) != EXPECTED_VALUE
            or int(data.getLength()) != EXPECTED_LENGTH
        ):
            raise RuntimeError(f"Unexpected final string Listing state: {result['final_string']}")
        if (
            partial_data is None
            or str(partial_data.getDataType().getName()) != "string"
            or str(partial_data.getValue()) != EXPECTED_VALUE
            or int(partial_data.getLength()) != PARTIAL_EXPECTED_LENGTH
        ):
            raise RuntimeError(f"Unexpected partial-register string Listing state: {result['partial_final_string']}")
        call_partial_data = full_listing.getDataAt(call_partial_text_address)
        if (
            call_partial_data is None
            or str(call_partial_data.getDataType().getName()) != "string"
            or str(call_partial_data.getValue()) != EXPECTED_VALUE
            or int(call_partial_data.getLength()) != PARTIAL_EXPECTED_LENGTH
        ):
            raise RuntimeError(
                f"Unexpected partial-register-across-call string Listing state: {call_partial_data}"
            )
        if (
            aligned_reference_data is None
            or str(aligned_reference_data.getDataType().getName()) != "string"
            or str(aligned_reference_data.getValue()) != ALIGNED_REFERENCE_VALUE
            or int(aligned_reference_data.getLength()) != ALIGNED_REFERENCE_LENGTH
        ):
            raise RuntimeError(
                "ASCII Strings changed the same-start Reference string extent unexpectedly: "
                f"{result['aligned_reference_string_after_ascii_strings']}"
            )
        if (
            lea_overwrite_data is None
            or str(lea_overwrite_data.getDataType().getName()) != "string"
            or str(lea_overwrite_data.getValue()) != LEA_OVERWRITE_VALUE
            or int(lea_overwrite_data.getLength()) != LEA_OVERWRITE_LENGTH
        ):
            raise RuntimeError(
                "ASCII Strings changed the explicit LEA target unexpectedly: "
                f"{result['lea_overwrite_string_after_ascii_strings']}"
            )
    finally:
        if project is not None:
            project.close()
        if full_project is not None:
            full_project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
        if full_temporary_project is not None:
            shutil.rmtree(full_temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
