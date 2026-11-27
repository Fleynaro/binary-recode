"""Inspect GTA5 string deltas after the matched Create Address Tables and Reference passes."""

from __future__ import annotations

import importlib.util
import json
import re
import shutil
import sys
import tempfile
import time
from pathlib import Path


GTA5_DEFAULT_ANALYZERS = (
    "ASCII Strings",
    "Call-Fixup Installer",
    "Condense Filler Bytes",
    "Create Address Tables",
    "Data Reference",
    "Decompiler Switch Analysis",
    "Demangler Microsoft",
    "Disassemble Entry Points",
    "Embedded Media",
    "External Entry References",
    "Function ID",
    "Function Start Search",
    "Non-Returning Functions - Discovered",
    "Non-Returning Functions - Known",
    "Reference",
    "Scalar Operand References",
    "Shared Return Calls",
    "Stack",
    "Subroutine References",
    "WindowsPE x86 Propagate External Parameters",
    "WindowsResourceReference",
    "x86 Constant Reference Analyzer",
)

TARGETS = (
    # These same-start extents are shorter in the full Ghidra inventory than in native, although a standalone
    # ASCII-only pass pads them. Capture their Listing state after code-entry, table, and operand-reference phases.
    ("extent", "0x14183B010", "global", 8),
    ("extent", "0x14183CB20", "commoncrc:/data/contentpatch.xml", 36),
    # This Reference-attributed target has a 17-byte preview plus a terminator natively, while the matched Ghidra
    # inventory retains two additional zero bytes in the final string extent.
    ("extent", "0x14183C9F8", "SG_FAILED_ON_QUIT", 20),
    ("native_only", "0x14129C2C3", "Unknown", 8),
    ("native_only", "0x14129C44D", "Unknown", 8),
    ("native_only", "0x1414EC3BC", "balance", 8),
    ("native_only", "0x141536882", "unknown", 8),
    ("native_only", "0x14185EF08", "_root", 6),
    ("ghidra_only", "0x1418E7E10", None, 17),
    ("extent", "0x14190C1C0", "bodyRollUp", 12),
    ("extent", "0x14190C750", "fallOverWallState", 20),
    ("extent", "0x14190CC20", "highFall", 12),
    ("extent", "0x14190D4C0", "pointGun", 12),
    ("extent", "0x14190F020", "handAnimation", 16),
    ("extent", "0x14191AA08", "INTIMIDATION@COP@UNARMED", 28),
    ("extent", "0x14190EB04", "teeter", 8),
    ("extent", "0x14190C740", "fallOverWall", 16),
    ("extent", "0x1419C7920", "smartFall", 12),
)

# These starts bound the code chains that Ghidra listed around the five current string deltas.
CODE_SEED_ADDRESSES = (
    "0x14129C274",
    "0x14129C2A0",
    "0x14129C44B",
    "0x1414611A6",
    "0x141468BC7",
    "0x1414D5805",
    "0x1414D5A09",
)

# These pointer cells appear in the Ghidra incoming-reference dossiers and may be inside accepted CTA bookmarks.
REFERENCE_SOURCE_CELLS = (
    "0x142DC1108",
    "0x142DC1114",
    "0x141CA4340",
    "0x141CA3A70",
    "0x141CA3A78",
    "0x141D2AEE8",
    "0x141CA3358",
    "0x141CA3360",
    "0x141D2AEA8",
    "0x141CA98D8",
)


def load_oracle_helpers(repo_root: Path):
    """Load the shared runner that applies the standard Ghidra analyzer-selection contract.

    Args:
        repo_root: Repository root that contains the generic Ghidra inventory script.

    Returns:
        Imported helper module exposing configure_analysis and string inventory utilities.

    Raises:
        RuntimeError: If Python cannot load the shared runner module from the repository.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra oracle helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def listing_fact(program, address_text: str) -> dict[str, object]:
    """Describe one target byte's current Ghidra Listing owner and memory value.

    Args:
        program: Program after the selected analysis phase.
        address_text: Hexadecimal byte address to inspect.

    Returns:
        Address, byte, and containing code-unit details, including defined-data state when applicable.
    """
    from ghidra.program.model.listing import Data

    address = program.getAddressFactory().getDefaultAddressSpace().getAddress(int(address_text, 16))
    unit = program.getListing().getCodeUnitContaining(address)
    result: dict[str, object] = {
        "address": address_text,
        "byte": f"0x{program.getMemory().getByte(address) & 0xFF:02X}",
        "unit": None,
    }
    if unit is None:
        return result
    result["unit"] = type(unit).__name__
    result["unit_start"] = f"0x{int(unit.getAddress().getOffset()):X}"
    result["unit_end"] = f"0x{int(unit.getMaxAddress().getOffset()):X}"
    if isinstance(unit, Data):
        result["defined"] = bool(unit.isDefined())
        result["datatype"] = str(unit.getDataType().getName())
    instruction = program.getListing().getInstructionContaining(address)
    if instruction is not None:
        result.update(instruction_fact(instruction))
    return result


def incoming_reference_facts(program, address_text: str, length: int) -> list[dict[str, str]]:
    """Capture references already present before selected analyzers mutate the Listing.

    Args:
        program: Imported program before the selected CTA and Reference phase.
        address_text: First byte of the candidate string.
        length: Number of candidate bytes whose existing incoming edges should be recorded.

    Returns:
        Bounded source, target, reference-kind, and source-kind rows in memory order.
    """
    address = program.getAddressFactory().getDefaultAddressSpace().getAddress(int(address_text, 16))
    incoming = []
    for offset in range(min(length, 64)):
        target = address.add(offset)
        iterator = program.getReferenceManager().getReferencesTo(target)
        while iterator.hasNext() and len(incoming) < 24:
            reference = iterator.next()
            incoming.append(
                {
                    "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                    "target": f"0x{int(target.getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "source_kind": str(reference.getSource()),
                }
            )
    return incoming


def instruction_fact(instruction: object) -> dict[str, object]:
    """Return an instruction's exact Listing range, displayed operation, bytes, and flow type.

    Args:
        instruction: Ghidra Listing instruction whose code unit blocks a candidate or references a string.

    Returns:
        Stable scalar evidence that identifies the complete instruction independent of an interior byte address.
    """
    return {
        "instruction": str(instruction),
        "instruction_start": f"0x{int(instruction.getMinAddress().getOffset()):X}",
        "instruction_end": f"0x{int(instruction.getMaxAddress().getOffset()):X}",
        "instruction_bytes": " ".join(f"0x{byte & 0xFF:02X}" for byte in instruction.getBytes()),
        "instruction_flow": str(instruction.getFlowType()),
    }


def source_fact(program, source_address: object) -> dict[str, object]:
    """Capture source Listing and nearby-code entry evidence for one reference.

    Args:
        program: Program after the selected prerequisite analyzer phase.
        source_address: Address at which the reference was recorded.

    Returns:
        Bounded source Listing, nearby instruction, function, and incoming-edge facts used to compare discovery.
    """
    listing = program.getListing()
    unit = listing.getCodeUnitContaining(source_address)
    result: dict[str, object] = {
        "source": f"0x{int(source_address.getOffset()):X}",
        "listing_unit": type(unit).__name__ if unit is not None else None,
        "listing_start": f"0x{int(unit.getMinAddress().getOffset()):X}" if unit is not None else None,
        "listing_end": f"0x{int(unit.getMaxAddress().getOffset()):X}" if unit is not None else None,
        "instruction": None,
        "instruction_start": None,
        "instruction_end": None,
        "instruction_bytes": None,
        "instruction_flow": None,
        "nearby_instructions": [],
        "incoming_references_to_nearby_instructions": [],
        "function_entry": None,
        "function_name": None,
    }
    instruction = listing.getInstructionContaining(source_address)
    if instruction is not None:
        result.update(instruction_fact(instruction))
        preceding = []
        cursor = listing.getInstructionBefore(instruction.getMinAddress())
        while cursor is not None and len(preceding) < 3:
            preceding.append(instruction_fact(cursor))
            cursor = listing.getInstructionBefore(cursor.getMinAddress())
        result["nearby_instructions"].extend(reversed(preceding))
        result["nearby_instructions"].append(instruction_fact(instruction))
        cursor = listing.getInstructionAfter(instruction.getMaxAddress())
        while cursor is not None and len(result["nearby_instructions"]) < 7:
            result["nearby_instructions"].append(instruction_fact(cursor))
            cursor = listing.getInstructionAfter(cursor.getMaxAddress())
        # The source instruction may be reached by fall-through from an earlier seed. Capture bounded incoming edges
        # for every nearby instruction start so a missing direct edge to the operand source does not hide its block root.
        for nearby in result["nearby_instructions"]:
            nearby_start = int(nearby["instruction_start"], 16)
            nearby_end = int(nearby["instruction_end"], 16)
            nearby_incoming = []
            truncated = False
            for target_offset in range(nearby_start, nearby_end + 1):
                target = source_address.getAddressSpace().getAddress(target_offset)
                iterator = program.getReferenceManager().getReferencesTo(target)
                while iterator.hasNext():
                    reference = iterator.next()
                    nearby_incoming.append(
                        {
                            "from_address": f"0x{int(reference.getFromAddress().getOffset()):X}",
                            "target_address": f"0x{int(target.getOffset()):X}",
                            "type": str(reference.getReferenceType()),
                            "source_kind": str(reference.getSource()),
                        }
                    )
                    if len(nearby_incoming) >= 16:
                        truncated = iterator.hasNext()
                        break
                if truncated or len(nearby_incoming) >= 16:
                    break
            result["incoming_references_to_nearby_instructions"].append(
                {
                    "instruction_start": f"0x{nearby_start:X}",
                    "instruction_end": f"0x{nearby_end:X}",
                    "instruction": nearby["instruction"],
                    "incoming_references": nearby_incoming,
                    "incoming_reference_count_truncated": truncated,
                }
            )
    function = program.getFunctionManager().getFunctionContaining(source_address)
    if function is not None:
        result.update(
            {
                "function_entry": f"0x{int(function.getEntryPoint().getOffset()):X}",
                "function_name": str(function.getName()),
            }
        )
    incoming = []
    iterator = program.getReferenceManager().getReferencesTo(source_address)
    while iterator.hasNext() and len(incoming) < 16:
        reference = iterator.next()
        origin = reference.getFromAddress()
        origin_unit = listing.getCodeUnitContaining(origin)
        origin_instruction = listing.getInstructionContaining(origin)
        incoming.append(
            {
                "from_address": f"0x{int(origin.getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "source_kind": str(reference.getSource()),
                "origin_unit": type(origin_unit).__name__ if origin_unit is not None else None,
                "origin_unit_start": (
                    f"0x{int(origin_unit.getMinAddress().getOffset()):X}" if origin_unit is not None else None
                ),
                "origin_unit_end": (
                    f"0x{int(origin_unit.getMaxAddress().getOffset()):X}" if origin_unit is not None else None
                ),
                "origin_instruction": str(origin_instruction) if origin_instruction is not None else None,
            }
        )
    result["incoming_references_to_source"] = incoming
    result["incoming_reference_count_truncated"] = iterator.hasNext()
    return result


def address_table_seed_facts(program) -> dict[str, object]:
    """Map accepted Ghidra address-table bookmarks to the residual code seeds and source cells.

    Args:
        program: Ghidra program after the matched Create Address Tables and Reference phases.

    Returns:
        Bounded table bookmark rows plus source-code contexts for the candidate seed addresses.
    """
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    listing = program.getListing()
    references = program.getReferenceManager()
    bookmarks = program.getBookmarkManager().getBookmarksIterator("Analysis")
    pointer_size = int(program.getDefaultPointerSize())
    seed_offsets = {int(value, 16): value for value in CODE_SEED_ADDRESSES}
    source_offsets = {int(value, 16): value for value in REFERENCE_SOURCE_CELLS}
    matched_tables: dict[str, dict[str, object]] = {}

    while bookmarks.hasNext():
        bookmark = bookmarks.next()
        if str(bookmark.getCategory()) != "Address Table":
            continue
        comment = str(bookmark.getComment())
        match = re.search(r"Address table\[(\d+)\] created", comment, re.IGNORECASE)
        if match is None:
            continue
        entry_count = int(match.group(1))
        table_address = bookmark.getAddress()
        table_start = int(table_address.getOffset())
        table_end = table_start + entry_count * pointer_size
        table_key = f"0x{table_start:X}"
        row: dict[str, object] = {
            "table_start": table_key,
            "entry_count": entry_count,
            "comment": comment,
            "source_cells": [],
            "code_targets": [],
        }

        for source_offset, source_text in source_offsets.items():
            if table_start <= source_offset < table_end:
                source_address = address_space.getAddress(source_offset)
                destinations = []
                for reference in references.getReferencesFrom(source_address):
                    destinations.append(
                        {
                            "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                            "type": str(reference.getReferenceType()),
                        }
                    )
                row["source_cells"].append({"address": source_text, "references": destinations})

        for index in range(entry_count):
            source_address = address_space.getAddress(table_start + index * pointer_size)
            for reference in references.getReferencesFrom(source_address):
                target_offset = int(reference.getToAddress().getOffset())
                if target_offset in seed_offsets:
                    row["code_targets"].append(
                        {
                            "entry_index": index,
                            "source": f"0x{int(source_address.getOffset()):X}",
                            "target": seed_offsets[target_offset],
                            "type": str(reference.getReferenceType()),
                            "listing_instruction": str(listing.getInstructionAt(reference.getToAddress()))
                            if listing.getInstructionAt(reference.getToAddress()) is not None
                            else None,
                        }
                    )

        if row["source_cells"] or row["code_targets"]:
            matched_tables[table_key] = row

    seed_contexts = []
    for seed_text in CODE_SEED_ADDRESSES:
        seed_address = address_space.getAddress(int(seed_text, 16))
        seed_contexts.append(source_fact(program, seed_address))
    return {
        "pointer_size": pointer_size,
        "code_seed_addresses": list(CODE_SEED_ADDRESSES),
        "reference_source_cells": list(REFERENCE_SOURCE_CELLS),
        "accepted_table_matches": [matched_tables[key] for key in sorted(matched_tables)],
        "code_seed_contexts": seed_contexts,
    }


def listing_unit_context(program, address: object) -> dict[str, object]:
    """Explain why Ghidra owns the candidate address after prerequisite analysis.

    Args:
        program: Program after the selected CTA and Reference phase.
        address: Candidate start whose containing code unit controls ASCII eligibility.

    Returns:
        The owning unit, its containing function, and bounded incoming references to the local instruction chain.
    """
    listing = program.getListing()
    unit = listing.getCodeUnitContaining(address)
    result: dict[str, object] = {
        "unit": type(unit).__name__ if unit is not None else None,
        "unit_start": f"0x{int(unit.getMinAddress().getOffset()):X}" if unit is not None else None,
        "unit_end": f"0x{int(unit.getMaxAddress().getOffset()):X}" if unit is not None else None,
        "instruction": None,
        "instruction_start": None,
        "instruction_end": None,
        "incoming_references_to_instruction": [],
        "incoming_reference_count_truncated": False,
        "nearby_instructions": [],
        "function_entry": None,
        "function_name": None,
        "function_body_ranges": [],
    }
    instruction = listing.getInstructionContaining(address)
    if instruction is not None:
        result.update(instruction_fact(instruction))
        incoming = []
        truncated = False
        start_offset = int(instruction.getMinAddress().getOffset())
        end_offset = int(instruction.getMaxAddress().getOffset())
        # References can target an instruction's interior byte, so checking only its start would hide a code seed.
        for target_offset in range(start_offset, end_offset + 1):
            iterator = program.getReferenceManager().getReferencesTo(
                instruction.getMinAddress().getAddressSpace().getAddress(target_offset)
            )
            while iterator.hasNext():
                reference = iterator.next()
                if len(incoming) >= 16:
                    truncated = True
                    break
                incoming.append(
                    {
                        "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                        "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                        "target_offset": f"+0x{target_offset - start_offset:X}",
                        "type": str(reference.getReferenceType()),
                        "source_kind": str(reference.getSource()),
                        "source_context": source_fact(program, reference.getFromAddress()),
                    }
                )
            if truncated:
                break
        result["incoming_references_to_instruction"] = incoming
        result["incoming_reference_count_truncated"] = truncated
        preceding = []
        cursor = listing.getInstructionBefore(instruction.getMinAddress())
        # A code seed can be many fall-through instructions before an immediate that resembles an ASCII string.
        # Keep this bounded backward window so the report can locate the first explicit branch/call into the chain.
        while cursor is not None and len(preceding) < 24:
            preceding.append(instruction_fact(cursor))
            cursor = listing.getInstructionBefore(cursor.getMinAddress())
        nearby = list(reversed(preceding))
        nearby.append(instruction_fact(instruction))
        cursor = listing.getInstructionAfter(instruction.getMaxAddress())
        while cursor is not None and len(nearby) < 7:
            nearby.append(instruction_fact(cursor))
            cursor = listing.getInstructionAfter(cursor.getMaxAddress())
        result["nearby_instructions"] = nearby
        nearby_incoming = []
        for nearby_fact in nearby:
            nearby_start = int(nearby_fact["instruction_start"], 16)
            nearby_end = int(nearby_fact["instruction_end"], 16)
            references = []
            truncated = False
            for target_offset in range(nearby_start, nearby_end + 1):
                target = address.getAddressSpace().getAddress(target_offset)
                iterator = program.getReferenceManager().getReferencesTo(target)
                while iterator.hasNext():
                    reference = iterator.next()
                    if len(references) >= 8:
                        truncated = True
                        break
                    references.append(
                        {
                            "from_address": f"0x{int(reference.getFromAddress().getOffset()):X}",
                            "target_address": f"0x{int(target.getOffset()):X}",
                            "type": str(reference.getReferenceType()),
                            "source_kind": str(reference.getSource()),
                        }
                    )
                if truncated:
                    break
            nearby_incoming.append(
                {
                    "instruction_start": nearby_fact["instruction_start"],
                    "instruction_end": nearby_fact["instruction_end"],
                    "instruction": nearby_fact["instruction"],
                    "incoming_references": references,
                    "incoming_reference_count_truncated": truncated,
                }
            )
        result["incoming_references_to_nearby_instructions"] = nearby_incoming
    function = program.getFunctionManager().getFunctionContaining(address)
    if function is not None:
        body_ranges = []
        body_iterator = function.getBody().getAddressRanges(True)
        while body_iterator.hasNext() and len(body_ranges) < 16:
            address_range = body_iterator.next()
            body_ranges.append(
                {
                    "start": f"0x{int(address_range.getMinAddress().getOffset()):X}",
                    "end": f"0x{int(address_range.getMaxAddress().getOffset()):X}",
                }
            )
        result.update(
            {
                "function_entry": f"0x{int(function.getEntryPoint().getOffset()):X}",
                "function_name": str(function.getName()),
                "function_body_ranges": body_ranges,
            }
        )
    return result


def target_fact(
    program,
    kind: str,
    address_text: str,
    expected_value: str | None,
    expected_length: int,
    listing_after_import: dict[str, object],
    references_after_import: list[dict[str, str]],
    enabled_analyzers: list[str],
) -> dict[str, object]:
    """Inspect bytes, references, and a targeted ASCII callback in a disposable Ghidra project.

    Args:
        program: Program after Create Address Tables and Reference have completed.
        kind: Mismatch category from the matching native/Ghidra summary.
        address_text: Start address from that summary.
        expected_value: Native or Ghidra preview when the delta provides one.
        expected_length: Candidate byte count used to bound Listing and incoming-reference probes.
        listing_after_import: Listing owner captured before any selected analyzer was run.
        references_after_import: Incoming references captured before any selected analyzer was run.
        enabled_analyzers: Exact full-profile analyzer switches enabled for the Ghidra run.

    Returns:
        Pre-callback Listing facts and the result of Ghidra's own targeted ASCII Strings callback. The caller deletes
        the temporary project after all target rows are written, so callback mutations never alter a saved oracle.
    """
    from ghidra.app.plugin.core.analysis import AutoAnalysisManager
    from ghidra.app.util.importer import MessageLog
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor

    address_space = program.getAddressFactory().getDefaultAddressSpace()
    address = address_space.getAddress(int(address_text, 16))
    memory = program.getMemory()
    byte_values = []
    for offset in range(min(expected_length + 8, 64)):
        byte = int(memory.getByte(address.add(offset))) & 0xFF
        byte_values.append(byte)
        if byte == 0:
            break
    preview = bytes(byte_values).split(b"\0", 1)[0].decode("ascii", errors="replace")
    incoming = []
    for offset in range(min(expected_length, 64)):
        target = address.add(offset)
        iterator = program.getReferenceManager().getReferencesTo(target)
        while iterator.hasNext() and len(incoming) < 24:
            reference = iterator.next()
            incoming.append(
                {
                    "source": f"0x{int(reference.getFromAddress().getOffset()):X}",
                    "target": f"0x{int(target.getOffset()):X}",
                    "type": str(reference.getReferenceType()),
                    "source_kind": str(reference.getSource()),
                    "source_context": source_fact(program, reference.getFromAddress()),
                }
            )

    analyzer = AutoAnalysisManager.getAnalysisManager(program).getAnalyzer("ASCII Strings")
    # Capture the real post-Reference state before touching the candidate; the callback's own command transactions
    # can commit Listing changes independently of a surrounding diagnostic transaction.
    before_ascii = listing_fact(program, address_text)
    listing_owner_before_ascii = listing_unit_context(program, address)
    before_data = program.getListing().getDataAt(address)
    before_ascii_data = {
        "length": int(before_data.getLength()) if before_data is not None else None,
        "datatype": str(before_data.getDataType().getName()) if before_data is not None else None,
    }
    changed = bool(
        analyzer.added(
            program,
            AddressSet(address, address.add(expected_length + 8)),
            TaskMonitor.DUMMY,
            MessageLog(),
        )
    )
    data = program.getListing().getDataAt(address)
    after_callback = {
        "changed": changed,
        "data_length": int(data.getLength()) if data is not None else None,
        "data_type": str(data.getDataType().getName()) if data is not None else None,
    }
    # Preserve the first callback result before the optional clear-and-replay mutates this disposable Listing again.
    after_callback_listing = listing_fact(program, address_text)
    range_listing_after_callback = [
        listing_fact(program, f"0x{int(address.getOffset()) + offset:X}") for offset in range(expected_length)
    ]
    replay_after_clear = None
    replay_after_clear_listing = None
    if before_data is not None and before_data.isDefined() and "string" in str(before_data.getDataType().getName()).lower():
        # Re-run the exact Java ASCII callback after removing only this pre-existing string, isolating scanner/model
        # acceptance from the earlier analyzer's Listing mutation in the disposable diagnostic project.
        program.getListing().clearCodeUnits(address, before_data.getMaxAddress(), False)
        cleared_before = listing_fact(program, address_text)
        replay_changed = bool(
            analyzer.added(
                program,
                AddressSet(address, address.add(expected_length + 8)),
                TaskMonitor.DUMMY,
                MessageLog(),
            )
        )
        replay_data = program.getListing().getDataAt(address)
        replay_after_clear_listing = listing_fact(program, address_text)
        replay_after_clear = {
            "listing_before_callback": cleared_before,
            "changed": replay_changed,
            "data_length": int(replay_data.getLength()) if replay_data is not None else None,
            "data_type": str(replay_data.getDataType().getName()) if replay_data is not None else None,
            "value": str(replay_data.getValue()) if replay_data is not None else None,
        }

    return {
        "kind": kind,
        "address": address_text,
        "expected_value": expected_value,
        "expected_length": expected_length,
        "observed_value": preview,
        "bytes": [f"0x{byte:02X}" for byte in byte_values],
        "listing_after_import_before_analysis": listing_after_import,
        "references_after_import_before_analysis": references_after_import,
        "enabled_analyzers": enabled_analyzers,
        "listing_before_ascii_callback": before_ascii,
        "listing_unit_context_before_ascii_callback": listing_owner_before_ascii,
        "data_before_ascii_callback": before_ascii_data,
        "listing_after_ascii_callback": after_callback_listing,
        "listing_after_replay_callback": replay_after_clear_listing,
        "range_listing": range_listing_after_callback,
        "incoming_references": incoming,
        "targeted_ascii_callback": after_callback,
        "replay_ascii_callback_after_clearing_existing_string": replay_after_clear,
    }


def main() -> int:
    """Run the matched GTA5 analyzer profile and inspect Listing ownership for known string deltas.

    Returns:
        Zero after the diagnostic file has been written.

    Raises:
        RuntimeError: If the executable cannot be opened or Ghidra cannot import it.
    """
    if len(sys.argv) != 3:
        raise RuntimeError("Usage: probe_gta5_unmatched_candidates.py <input.exe> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    output_path = Path(sys.argv[2]).resolve()
    import pyghidra

    pyghidra.start()
    repo_root = Path(__file__).resolve().parents[5]
    helpers = load_oracle_helpers(repo_root)
    from ghidra.base.project import GhidraProject
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_gta5_string_candidates_"))
    project = None
    total_started = time.perf_counter()
    try:
        project = GhidraProject.createProject(str(project_parent), "gta5_string_candidates", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the imported executable")

        # Distinguish importer-created rows from rows first defined by the selected analyzer phase.
        imported_listing = {target[1]: listing_fact(program, target[1]) for target in TARGETS}
        imported_references = {
            target[1]: incoming_reference_facts(program, target[1], target[3]) for target in TARGETS
        }
        enabled, _, parameters, _, _ = helpers.configure_analysis(
            project, program, ",".join(GTA5_DEFAULT_ANALYZERS), [], None
        )
        if set(enabled) != set(GTA5_DEFAULT_ANALYZERS):
            raise RuntimeError(f"Ghidra enabled a different profile: {enabled}")
        phase_started = time.perf_counter()
        project.analyze(program)
        analysis_seconds = time.perf_counter() - phase_started
        ascii_options = project.getAnalysisOptions(program).getOptions("ASCII Strings")
        ascii_parameters = [
            (
                str(name),
                str(ascii_options.getType(name)),
                helpers.option_value(ascii_options, str(name), ascii_options.getType(name)),
            )
            for name in sorted(str(option_name) for option_name in ascii_options.getOptionNames())
        ]
        candidates = [
            target_fact(
                program,
                *target,
                imported_listing[target[1]],
                imported_references[target[1]],
                enabled,
            )
            for target in TARGETS
        ]
        # Relate missing source instructions back to the accepted CTA tables that can schedule their disassembly.
        table_seed_context = address_table_seed_facts(program)
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "analyzer_parameters": parameters,
            "ascii_strings_parameters_for_targeted_callback": ascii_parameters,
            "analysis_seconds": round(analysis_seconds, 3),
            "total_seconds": round(time.perf_counter() - total_started, 3),
            "target_count": len(candidates),
            "targets": candidates,
            "address_table_seed_context": table_seed_context,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({key: value for key, value in result.items() if key != "targets"}, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
