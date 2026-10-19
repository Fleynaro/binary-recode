"""Run GTA5's Reference, address-table, and string analyzers in observable phases."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
import time
from pathlib import Path


def load_runner(root: Path):
    """Load shared analyzer selection and inventory helpers from the repository."""
    path = root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load the shared oracle runner from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def code_unit_fact(program, address_text: str) -> dict[str, object]:
    """Return the byte and Listing code-unit facts for one hexadecimal address."""
    from ghidra.program.model.listing import Data

    offset = int(address_text, 16)
    address = program.getAddressFactory().getDefaultAddressSpace().getAddress(offset)
    unit = program.getListing().getCodeUnitContaining(address)
    result: dict[str, object] = {
        "address": address_text,
        "byte": f"0x{program.getMemory().getByte(address) & 0xFF:02X}",
        "unit": None,
    }
    if unit is not None:
        result["unit"] = str(unit.getClass().getSimpleName())
        result["unit_start"] = f"0x{int(unit.getAddress().getOffset()):X}"
        result["unit_end"] = f"0x{int(unit.getMaxAddress().getOffset()):X}"
        if isinstance(unit, Data):
            result["defined"] = bool(unit.isDefined())
            result["datatype"] = str(unit.getDataType().getName())
    return result


def reference_facts(program, address_text: str, end_address_text: str) -> list[dict[str, object]]:
    """Describe bounded incoming Listing references before the standalone string pass.

    Args:
        program: Imported or partially analyzed program whose ReferenceManager is queried.
        address_text: First byte of a candidate range selected from a native/Ghidra mismatch.
        end_address_text: Last byte Ghidra ultimately assigns to the candidate string.

    Returns:
        At most eight incoming reference rows with source code-unit and operand facts.
    """
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    first = address_space.getAddress(int(address_text, 16))
    last_offset = int(end_address_text, 16)
    listing = program.getListing()
    rows = []
    target = first
    while int(target.getOffset()) <= last_offset and len(rows) < 8:
        iterator = program.getReferenceManager().getReferencesTo(target)
        while iterator.hasNext() and len(rows) < 8:
            reference = iterator.next()
            source = reference.getFromAddress()
            instruction = listing.getInstructionAt(source)
            source_unit = listing.getCodeUnitContaining(source)
            rows.append(
                {
                    "source": f"0x{int(source.getOffset()):X}",
                    "target": f"0x{int(target.getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "source_kind": str(reference.getSource()),
                    "operand_index": int(reference.getOperandIndex()),
                    "instruction": str(instruction) if instruction is not None else None,
                    "source_unit": str(source_unit.getClass().getSimpleName()) if source_unit is not None else None,
                }
            )
        target = target.add(1)
    return rows


def candidate_unit_facts(program, address_text: str, end_address_text: str) -> list[dict[str, object]]:
    """Capture each byte's CodeUnit so Reference's all-undefined range check can be reconstructed.

    Args:
        program: Ghidra program whose Listing currently reflects the selected analyzer phase.
        address_text: Inclusive candidate start address rendered as hexadecimal text.
        end_address_text: Inclusive candidate end address rendered as hexadecimal text.

    Returns:
        Ordered per-byte Listing facts from start through end, including each code-unit's full extent.
    """
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    first_offset = int(address_text, 16)
    last_offset = int(end_address_text, 16)
    return [
        code_unit_fact(program, f"0x{offset:X}")
        for offset in range(first_offset, last_offset + 1)
    ]


def reference_source_table_facts(program, source_addresses: set[str]) -> list[dict[str, object]]:
    """Compare callback source addresses with Ghidra's actual address-table ranges.

    Args:
        program: Program after Create Address Tables has completed and recorded its table bookmarks.
        source_addresses: Hexadecimal data-reference source addresses observed at mismatching string targets.

    Returns:
        One row per source, with any recognized table range that contains it. The analyzer uses these table ranges
        to issue Reference's instruction-analyzer callback, so this distinguishes CTA-owned pointers from arbitrary
        data references that belong to the separate Data Reference analyzer.
    """
    manager = program.getBookmarkManager()
    bookmarks = manager.getBookmarksIterator()
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    table_spans = []
    while bookmarks.hasNext():
        bookmark = bookmarks.next()
        if bookmark.getCategory() != "Address Table":
            continue
        comment = str(bookmark.getComment() or "")
        # Ghidra's AddressTableAnalyzer records the entry count in the analysis bookmark comment.
        marker = "Address table["
        if not comment.startswith(marker) or not comment.endswith("] created"):
            continue
        try:
            entry_count = int(comment[len(marker) : comment.index("]")])
        except (ValueError, IndexError):
            continue
        start = int(bookmark.getAddress().getOffset())
        end = start + entry_count * int(program.getDefaultPointerSize()) - 1
        table_spans.append(
            {
                "start": f"0x{start:X}",
                "end": f"0x{end:X}",
                "entry_count": entry_count,
                "comment": comment,
                "start_unit": code_unit_fact(program, f"0x{start:X}"),
            }
        )

    facts = []
    for source_text in sorted(source_addresses, key=lambda value: int(value, 16)):
        source = int(source_text, 16)
        containing_tables = [
            table
            for table in table_spans
            if int(table["start"], 16) <= source <= int(table["end"], 16)
        ]
        source_address = address_space.getAddress(source)
        unit = program.getListing().getCodeUnitContaining(source_address)
        incoming_iterator = program.getReferenceManager().getReferencesTo(source_address)
        incoming_references = []
        while incoming_iterator.hasNext() and len(incoming_references) < 8:
            incoming = incoming_iterator.next()
            incoming_source = incoming.getFromAddress()
            incoming_unit = program.getListing().getCodeUnitContaining(incoming_source)
            incoming_source_offset = int(incoming_source.getOffset())
            incoming_references.append(
                {
                    "source": f"0x{incoming_source_offset:X}",
                    "kind": str(incoming.getReferenceType()),
                    "source_type": str(incoming.getSource()),
                    "source_unit": str(incoming_unit.getClass().getSimpleName())
                    if incoming_unit is not None
                    else None,
                    "source_data_type": str(incoming_unit.getDataType().getName())
                    if incoming_unit is not None and hasattr(incoming_unit, "getDataType")
                    else None,
                    "containing_tables": [
                        table["start"]
                        for table in table_spans
                        if int(table["start"], 16) <= incoming_source_offset <= int(table["end"], 16)
                    ],
                }
            )
        facts.append(
            {
                "source": source_text,
                "source_unit": code_unit_fact(program, source_text),
                # AddressTable.getEntry stops when a later pointer cell has any incoming reference; record the exact
                # sources so the Ghidra/native boundary difference can be traced to code, table data, or loader state.
                "incoming_references": incoming_references,
                "source_unit_references": [
                    {
                        "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                        "type": str(reference.getReferenceType()),
                    }
                    for reference in (unit.getReferencesFrom() if unit is not None else [])
                ],
                "containing_address_tables": containing_tables,
            }
        )
    return facts


def address_table_candidate_facts(program, candidate_starts: set[str], project) -> list[dict[str, object]]:
    """Run Ghidra's read-only pointer-run recognizer at selected native candidate starts.

    Args:
        program: Program after the matched Create Address Tables and Reference phases.
        candidate_starts: Native CTA start addresses to evaluate with Ghidra's own AddressTable.getEntry method.
        project: Ghidra project whose analyzer options determine the real pointer alignment and relocation policy.

    Returns:
        One bounded result per candidate, including Ghidra's accepted entry count or a sanitized exception type.
    """
    from ghidra.app.plugin.core.disassembler import AddressTable
    from ghidra.util.task import TaskMonitor

    analysis_options = project.getAnalysisOptions(program).getOptions("Create Address Tables")
    # The analyzer's start alignment is checked before getEntry(); getEntry's alignment parameter is the separate
    # Pointer Alignment option. Passing Table Alignment here makes this diagnostic reject valid Ghidra tables.
    pointer_alignment = analysis_options.getInt("Pointer Alignment", 1)
    minimum_table_size = analysis_options.getInt("Minimum Table Size", 2)
    minimum_pointer_address = analysis_options.getLong("Minimum Pointer Address", 0x1024)
    relocation_guide = analysis_options.getBoolean("Relocation Table Guide", True)
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    facts = []
    for candidate_text in sorted(candidate_starts, key=lambda value: int(value, 16)):
        address = address_space.getAddress(int(candidate_text, 16))
        try:
            candidate = AddressTable.getEntry(
                program,
                address,
                TaskMonitor.DUMMY,
                True,
                minimum_table_size,
                pointer_alignment,
                0,
                minimum_pointer_address,
                True,
                False,
                relocation_guide,
            )
            facts.append(
                {
                    "candidate_start": candidate_text,
                    "table_start_aligned": int(candidate_text, 16) % analysis_options.getInt("Table Alignment", 4) == 0,
                    "pointer_alignment": pointer_alignment,
                    "minimum_table_size": minimum_table_size,
                    "accepted": candidate is not None,
                    "entry_count": int(candidate.getNumberAddressEntries()) if candidate is not None else 0,
                    "table_start": f"0x{int(candidate.getTopAddress().getOffset()):X}"
                    if candidate is not None
                    else None,
                    "first_targets": [
                        f"0x{int(target.getOffset()):X}"
                        for target in (candidate.getTableElements()[:8] if candidate is not None else [])
                    ],
                }
            )
        except Exception as error:  # PyGhidra exceptions are per-candidate evidence, not a reason to lose the probe.
            facts.append(
                {
                    "candidate_start": candidate_text,
                    "table_start_aligned": int(candidate_text, 16) % analysis_options.getInt("Table Alignment", 4) == 0,
                    "pointer_alignment": pointer_alignment,
                    "minimum_table_size": minimum_table_size,
                    "accepted": False,
                    "error_type": type(error).__name__,
                }
            )
    return facts


def main() -> int:
    """Run the two setup analyzers first, then ASCII Strings, and compare ranges.

    Returns:
        Zero after the analyzer-phase states are written to JSON.
    """
    if len(sys.argv) != 4:
        raise RuntimeError("Usage: probe_gta5_sequential_analysis.py <input.exe> <native-summary.json> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    summary = json.loads(Path(sys.argv[2]).read_text(encoding="utf-8"))
    output_path = Path(sys.argv[3]).resolve()
    rows = summary["runs"][0]["strings_oracle"]["mismatch_samples"]
    samples = []
    for row in rows:
        if row.get("reason") != "native string disagrees with Ghidra's added row":
            continue
        native_end = row.get("native", {}).get("end_address")
        ghidra_end = row.get("ghidra", {}).get("end_address")
        if native_end and ghidra_end and native_end[0] and ghidra_end[0]:
            samples.append(
                {
                    "start": row["address"],
                    "ghidra_end": ghidra_end[0],
                    "native_end": native_end[0],
                    "padding": [
                        f"0x{offset:X}"
                        for offset in range(min(int(ghidra_end[0], 16), int(native_end[0], 16)) + 1,
                                            max(int(ghidra_end[0], 16), int(native_end[0], 16)) + 1)
                    ],
                }
            )

    import pyghidra

    pyghidra.start()
    helpers = load_runner(Path(__file__).resolve().parents[5])
    from ghidra.base.project import GhidraProject
    from java.io import File

    parent = Path(tempfile.mkdtemp(prefix="ghidra_gta5_sequential_"))
    project = None
    started = time.perf_counter()
    try:
        project = GhidraProject.createProject(str(parent), "gta5_sequential", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported GTA5 program")

        first_enabled, _, _, _, _ = helpers.configure_analysis(
            project, program, "Reference,Create Address Tables", [], None
        )
        reference_tables_started = time.perf_counter()
        project.analyze(program)
        reference_tables_seconds = time.perf_counter() - reference_tables_started
        before_strings = [
            {
                "start": row["start"],
                "string_unit": code_unit_fact(program, row["start"]),
                "incoming_references": reference_facts(program, row["start"], row["ghidra_end"]),
                "padding": [code_unit_fact(program, address) for address in row["padding"]],
                # The Java Reference probe rejects an entire candidate if any byte has a non-undefined CodeUnit.
                "candidate_units": candidate_unit_facts(program, row["start"], row["ghidra_end"])
                if row["start"].lower() in {"0x141846100", "0x141875238"}
                else [],
            }
            # Keep the full bounded CLI sample set so common ASCII extent deltas are represented beside reference cases.
            for row in samples[:64]
        ]
        source_addresses = {
            reference["source"]
            for row in before_strings
            for reference in row["incoming_references"]
            if reference["source_unit"] == "DataDB"
        }
        native_candidate_table_starts: set[str] = set()
        # Native Reference may visit a data pointer because its own CTA pass accepted the containing table even when
        # Ghidra did not. Query those exact cells too instead of inferring table membership from incoming refs alone.
        for row in rows:
            for source in row.get("native_address_table_sources", []):
                address = source.get("source_address")
                if address:
                    source_addresses.add(address)
                table_start = source.get("table_start")
                if table_start:
                    native_candidate_table_starts.add(table_start)
        source_table_facts = reference_source_table_facts(program, source_addresses)
        # Inspect the native candidate's actual Ghidra Listing owner as well as its member cells. A table start inside
        # an existing pointer unit, instruction, or a different CTA range can explain why the Java scanner rejects it.
        native_table_start_facts = reference_source_table_facts(program, native_candidate_table_starts)
        native_candidate_get_entry_facts = address_table_candidate_facts(
            program, native_candidate_table_starts, project
        )

        string_enabled, _, _, _, _ = helpers.configure_analysis(
            project, program, "ASCII Strings", [], None
        )
        from ghidra.app.plugin.core.analysis import AutoAnalysisManager
        from ghidra.app.util.importer import MessageLog
        from ghidra.program.model.address import AddressSet
        from ghidra.util.task import TaskMonitor

        target = next(
            (row for row in samples if row["start"].lower() == "0x141846100"),
            samples[0],
        )
        target_address = program.getAddressFactory().getDefaultAddressSpace().getAddress(
            int(target["start"], 16)
        )
        phase_one_row = next(row for row in before_strings if row["start"] == target["start"])
        source_text = phase_one_row["incoming_references"][0]["source"]
        source_address = program.getAddressFactory().getDefaultAddressSpace().getAddress(
            int(source_text, 16)
        )
        # Replaying Reference with exactly the table-cell source range distinguishes a missing scheduler callback
        # from a Java-side rejection of the referenced bytes; rollback keeps the later ASCII phase uncontaminated.
        registered_reference_analyzer = AutoAnalysisManager.getAnalysisManager(program).getAnalyzer(
            "Reference"
        )
        transaction = program.startTransaction("rollback targeted Reference callback probe")
        try:
            reference_callback_changed = bool(
                registered_reference_analyzer.added(
                    program,
                    AddressSet(source_address, source_address),
                    TaskMonitor.DUMMY,
                    MessageLog(),
                )
            )
            target_data = program.getListing().getDataAt(target_address)
            targeted_reference_callback_result = {
                "source": source_text,
            "source_unit": code_unit_fact(program, source_text),
                "changed": reference_callback_changed,
                "target_after_callback": code_unit_fact(program, target["start"]),
                "target_data_length": int(target_data.getLength()) if target_data is not None else None,
            }
        finally:
            program.endTransaction(transaction, False)
        target_after_reference_rollback = code_unit_fact(program, target["start"])

        registered_ascii_analyzer = AutoAnalysisManager.getAnalysisManager(program).getAnalyzer(
            "ASCII Strings"
        )
        transaction = program.startTransaction("rollback targeted ASCII callback probe")
        try:
            targeted_callback_changed = bool(
                registered_ascii_analyzer.added(
                    program,
                    AddressSet(target_address, target_address.add(0x20)),
                    TaskMonitor.DUMMY,
                    MessageLog(),
                )
            )
            target_data = program.getListing().getDataAt(target_address)
            targeted_callback_result = {
                "changed": targeted_callback_changed,
                "length": int(target_data.getLength()) if target_data is not None else None,
                "end": f"0x{int(target_data.getMaxAddress().getOffset()):X}"
                if target_data is not None
                else None,
            }
        finally:
            program.endTransaction(transaction, False)
        target_after_rollback = code_unit_fact(program, target["start"])

        strings_started = time.perf_counter()
        project.analyze(program)
        strings_seconds = time.perf_counter() - strings_started
        address_space = program.getAddressFactory().getDefaultAddressSpace()
        after_strings = []
        for row in samples:
            start = address_space.getAddress(int(row["start"], 16))
            data = program.getListing().getDataAt(start)
            after_strings.append(
                {
                    "start": row["start"],
                    "expected_ghidra_end": row["ghidra_end"],
                    "native_end": row["native_end"],
                    "observed_end": f"0x{int(data.getMaxAddress().getOffset()):X}" if data is not None else None,
                    "length": int(data.getLength()) if data is not None else None,
                    "padding": [code_unit_fact(program, address) for address in row["padding"]],
                }
            )

        result = {
            "phase_1_analyzers": first_enabled,
            "phase_1_seconds": round(reference_tables_seconds, 3),
            "reference_source_table_facts": source_table_facts,
            "native_candidate_table_start_facts": native_table_start_facts,
            "native_candidate_get_entry_facts": native_candidate_get_entry_facts,
            "phase_1_padding_state": before_strings,
            "phase_2_analyzers": string_enabled,
            "targeted_reference_callback_result_after_reference_tables": targeted_reference_callback_result,
            "target_after_reference_callback_rollback": target_after_reference_rollback,
            "targeted_ascii_callback_result_after_reference_tables": targeted_callback_result,
            "target_after_callback_rollback": target_after_rollback,
            "phase_2_seconds": round(strings_seconds, 3),
            "phase_2_results": after_strings,
            "total_seconds": round(time.perf_counter() - started, 3),
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({key: value for key, value in result.items() if key not in {"phase_1_padding_state", "phase_2_results"}}, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
