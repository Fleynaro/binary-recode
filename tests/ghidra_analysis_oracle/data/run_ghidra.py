#!/usr/bin/env python3
"""Export Ghidra analysis artifacts for a selected Windows executable.

This script is the aggregate analysis oracle for the backend test suite. It
uses the analyzer selection from the existing analyzer integration fixture,
then records stable per-function artifacts that can be compared with the
native implementation. Function names never affect artifact filenames; the
entry address is the stable identity used by downstream diff tooling.

For an already-open program in a normal Ghidra GUI instance, use the sibling
RunGhidraMcpReportExport.java GhidraScript through Ghidra MCP. A standard GUI
does not provide the PyGhidra Python provider required to run this file.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import random
import re
import shutil
import sys
import tempfile
import time
from datetime import datetime, timezone
from pathlib import Path


# Keep this registry aligned with the aggregate native analyzer fixture. The
# Ghidra installation may omit optional analyzers, so unavailable requests are
# listed in the summary instead of being mistaken for enabled analysis.
WANTED_ANALYZERS = (
    "Aggressive Instruction Finder",
    "Apply Data Archives",
    "ASCII Strings",
    "Call Convention ID",
    "Call-Fixup Installer",
    "Condense Filler Bytes",
    "Basic Constant Reference Analyzer",
    "Create Address Tables",
    "Data Reference",
    "Decompiler Parameter ID",
    "Decompiler Switch Analysis",
    "Demangler Microsoft",
    "Disassemble Entry Points",
    "Embedded Media",
    "External Entry References",
    "Function ID",
    "Function Start Pre Search",
    "Function Start Search",
    "Function Start Search In Functions",
    "Function Start Search After Code",
    "Function Start Search After Data",
    "Non-Returning Functions - Discovered",
    "Non-Returning Functions - Known",
    "PDB MSDIA",
    "PDB Universal",
    "Reference",
    "Scalar Operand References",
    "Shared Return Calls",
    "Stack",
    "Subroutine References",
    "Variadic Function Signature Override",
    "WindowsPE x86 Propagate External Parameters",
    "WindowsResourceReference",
    "x86 Constant Reference Analyzer",
)

DEFAULT_SAMPLE_LIMIT = 10
DECOMPILER_TIMEOUT_SECONDS = 120
GENERATED_NAME = re.compile(r"^FUN_[0-9A-F]+\.md$")
FUNCTIONS_JSON_NAME = "functions.json"
STRING_INVENTORY_SCHEMA_VERSION = 1
BOOKMARK_INVENTORY_SCHEMA_VERSION = 1
ENTITY_COUNTS_SCHEMA_VERSION = 1


def address_value(address: object) -> int:
    """Return the numeric offset of a Ghidra address for sorting and filenames.

    @param address Ghidra address object whose offset identifies a location.
    @return Non-negative integer offset, independent of the display address space.
    @raises AttributeError when the supplied value is not a Ghidra address.
    """
    return int(address.getOffset())


def address_text(address: object) -> str:
    """Render an address with a conventional hexadecimal prefix.

    @param address Ghidra address object to display in Markdown.
    @return Uppercase hexadecimal address, prefixed with `0x` and unpadded.
    """
    return f"0x{address_value(address):X}"


def inspect_function(program: object, value: str) -> dict[str, object]:
    """Return the current Ghidra listing and function state for one hexadecimal entry.

    @param program Analyzed Ghidra program whose function database is queried.
    @param value Address string accepted by Python's base-aware integer parser; an optional `0x` prefix is allowed.
    @return A compact JSON-ready record that explicitly states whether an exact function entry exists and which
        program symbols Ghidra had attached to the address before or after analysis.
    @raises ValueError when the address is malformed or falls outside Ghidra's default address space.
    """
    from ghidra.app.cmd.function import CreateThunkFunctionCmd

    offset = int(value, 0) if value.lower().startswith("0x") else int(value, 16)
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    try:
        address = address_space.getAddress(offset)
    except (OverflowError, ValueError) as error:
        raise ValueError(f"Function probe address is outside the default address space: {value}") from error

    # Ghidra's command resolver is the direct reference for whether its own
    # thunk heuristic accepts this flow, even when the final Function is ordinary.
    thunk_candidate = CreateThunkFunctionCmd.getThunkedAddr(program, address, True)
    thunk_candidate_function = (
        program.getFunctionManager().getFunctionAt(thunk_candidate) if thunk_candidate is not None else None
    )
    thunk_candidate_owner = (
        program.getFunctionManager().getFunctionContaining(thunk_candidate) if thunk_candidate is not None else None
    )
    thunk_candidate_instruction_decoded = (
        thunk_candidate is not None and program.getListing().getInstructionAt(thunk_candidate) is not None
    )
    is_program_entry_point = bool(program.getSymbolTable().isExternalEntryPoint(address))
    # Names may arrive from PE/PDB import metadata before any selected analyzer runs, so retain symbol provenance
    # beside the function state instead of attributing every observed name to the configured analyzer list.
    symbols_at_address = [
        {
            "name": str(symbol.getName()),
            "source": str(symbol.getSource()),
            "type": str(symbol.getSymbolType()),
            "primary": bool(symbol.isPrimary()),
        }
        for symbol in program.getSymbolTable().getSymbols(address)
    ]
    function = program.getFunctionManager().getFunctionAt(address)
    if function is None:
        containing_function = program.getFunctionManager().getFunctionContaining(address)
        # Absence is a valid differential result and must remain distinguishable from a malformed address.
        return {
            "entry_address": f"0x{offset:X}",
            "present": False,
            "symbols_at_address": symbols_at_address,
            "program_entry_point": is_program_entry_point,
            "containing_function_entry": address_text(containing_function.getEntryPoint())
            if containing_function is not None
            else None,
            "thunk_candidate_target": address_text(thunk_candidate) if thunk_candidate is not None else None,
            "thunk_candidate_instruction_decoded": thunk_candidate_instruction_decoded,
            "thunk_candidate_function_entry": address_text(thunk_candidate_function.getEntryPoint())
            if thunk_candidate_function is not None
            else None,
            "thunk_candidate_owner_entry": address_text(thunk_candidate_owner.getEntryPoint())
            if thunk_candidate_owner is not None
            else None,
        }

    body_ranges = [
        {
            "start": address_text(address_range.getMinAddress()),
            "end": address_text(address_range.getMaxAddress()),
        }
        for address_range in function.getBody().getAddressRanges()
    ]
    return {
        "entry_address": address_text(function.getEntryPoint()),
        "present": True,
        # The import-only probe uses this field to separate loader/PDB naming from names assigned by analyzers.
        "name": str(function.getName()),
        "symbols_at_address": symbols_at_address,
        "program_entry_point": is_program_entry_point,
        "containing_function_entry": address_text(function.getEntryPoint()),
        "is_thunk": bool(function.isThunk()),
        "function_kind": "thunk" if function.isThunk() else "ordinary",
        "body_ranges": body_ranges,
        "body_address_count": int(function.getBody().getNumAddresses()),
        "thunk_candidate_target": address_text(thunk_candidate) if thunk_candidate is not None else None,
        "thunk_candidate_instruction_decoded": thunk_candidate_instruction_decoded,
        "thunk_candidate_function_entry": address_text(thunk_candidate_function.getEntryPoint())
        if thunk_candidate_function is not None
        else None,
        "thunk_candidate_owner_entry": address_text(thunk_candidate_owner.getEntryPoint())
        if thunk_candidate_owner is not None
        else None,
        "thunk_target": address_text(function.getThunkedFunction(True).getEntryPoint())
        if function.isThunk() and function.getThunkedFunction(True) is not None
        else None,
    }


def listing_probe_addresses(value: str) -> list[str]:
    """Normalize one address or a comma-separated list used for listing diagnostics.

    @param value Address text written as hexadecimal, with or without a `0x` prefix; commas may group values.
    @return Unique uppercase hexadecimal addresses in their original order.
    @raises argparse.ArgumentTypeError when an item is empty, malformed, or negative.
    """
    normalized = []
    seen = set()
    for item in value.split(","):
        text = item.strip()
        try:
            address = int(text, 0) if text.lower().startswith("0x") else int(text, 16)
        except ValueError as error:
            raise argparse.ArgumentTypeError(f"Invalid listing probe address: {text!r}") from error
        if address < 0:
            raise argparse.ArgumentTypeError(f"Listing probe addresses must be non-negative: {text!r}")
        rendered = f"0x{address:X}"
        if rendered not in seen:
            normalized.append(rendered)
            seen.add(rendered)
    if not normalized:
        raise argparse.ArgumentTypeError("At least one listing probe address is required")
    return normalized


def inspect_listing_address(program: object, value: str) -> dict[str, object]:
    """Capture Listing facts used by SharedReturnAnalysisCmd's destination guard.

    @param program Ghidra program after the selected analyzers have finished.
    @param value Normalized hexadecimal address produced by `listing_probe_addresses`.
    @return JSON-ready evidence distinguishing exact instructions from interior addresses and reproducing Java's
        `checkIfCouldHaveFallThruTo` inputs, together with the containing Listing CodeUnit, references, memory,
        and function ownership.
    @raises ValueError when the address cannot be represented in the program address space.
    """
    offset = int(value, 16)
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    try:
        address = address_space.getAddress(offset)
    except (OverflowError, ValueError) as error:
        raise ValueError(f"Listing probe address is outside the default address space: {value}") from error

    listing = program.getListing()
    code_unit = listing.getCodeUnitContaining(address)
    code_unit_details = None
    if code_unit is not None:
        code_unit_details = {
            "class": str(code_unit.getClass().getSimpleName()),
            "start": address_text(code_unit.getMinAddress()),
            "end": address_text(code_unit.getMaxAddress()),
        }
        # Data units expose datatype and definition state; instruction units have neither and stay compact.
        if hasattr(code_unit, "getDataType"):
            code_unit_details["data_type"] = str(code_unit.getDataType().getName())
            code_unit_details["data_type_length"] = int(code_unit.getDataType().getLength())
            code_unit_details["defined"] = bool(code_unit.isDefined())
            if hasattr(code_unit, "getNumComponents"):
                # Bounded top-level fields explain loader-owned structures without dumping unbounded nested values.
                fields = []
                for component_index in range(min(int(code_unit.getNumComponents()), 16)):
                    component = code_unit.getComponent(component_index)
                    component_value = None
                    try:
                        raw_value = component.getValue()
                        component_value = str(raw_value) if raw_value is not None else None
                    except Exception:
                        # Composite fields can lack a scalar value; preserve their name and type for context.
                        pass
                    fields.append(
                        {
                            "name": str(component.getFieldName()),
                            "data_type": str(component.getDataType().getName()),
                            "length": int(component.getLength()),
                            "value": component_value,
                        }
                    )
                code_unit_details["top_level_fields"] = fields
    instruction_at = listing.getInstructionAt(address)
    instruction_containing = listing.getInstructionContaining(address)
    # An address can be a branch into the middle of an instruction; preserve the actual containing instruction and
    # query its references from the instruction start so the report does not imply the target is a decoded boundary.
    selected_instruction = instruction_at if instruction_at is not None else instruction_containing
    reference_source = selected_instruction.getAddress() if selected_instruction is not None else address
    reference_manager = program.getReferenceManager()
    relocation_table = program.getRelocationTable()
    function_manager = program.getFunctionManager()
    exact_function = function_manager.getFunctionAt(address)
    containing_function = function_manager.getFunctionContaining(address)
    memory_block = program.getMemory().getBlock(address)

    instruction = None
    fall_from_evidence = None
    if selected_instruction is not None:
        fall_from = selected_instruction.getFallFrom()
        fall_from_instruction = listing.getInstructionContaining(fall_from) if fall_from is not None else None
        fall_from_fall_through = (
            fall_from_instruction.getFallThrough() if fall_from_instruction is not None else None
        )
        # This mirrors the two positive branches in SharedReturnAnalysisCmd.checkIfCouldHaveFallThruTo so a probe
        # can distinguish Ghidra's incoming fall-through metadata from the native adjacent-instruction heuristic.
        java_guard_could_fall_through = (
            instruction_at is None
            or (
                fall_from_instruction is not None
                and fall_from_fall_through is not None
                and address == fall_from_fall_through
            )
            or str(selected_instruction.getFlowType()) == "TERMINATOR"
        )
        fall_from_evidence = {
            "address": address_text(fall_from) if fall_from is not None else None,
            "instruction_address": address_text(fall_from_instruction.getAddress())
            if fall_from_instruction is not None
            else None,
            "instruction_text": str(fall_from_instruction) if fall_from_instruction is not None else None,
            "instruction_fall_through": address_text(fall_from_fall_through)
            if fall_from_fall_through is not None
            else None,
            "fall_through_reaches_probe": fall_from_fall_through == address,
            "java_guard_could_fall_through": java_guard_could_fall_through,
        }
        instruction = {
            "address": address_text(selected_instruction.getAddress()),
            "text": str(selected_instruction),
            "flow_type": str(selected_instruction.getFlowType()),
            "fall_through": address_text(selected_instruction.getFallThrough())
            if selected_instruction.getFallThrough() is not None
            else None,
            "flows": [address_text(flow) for flow in selected_instruction.getFlows()],
        }

    outgoing_references = [
        {
            "from": address_text(reference.getFromAddress()),
            "to": address_text(reference.getToAddress()),
            "type": str(reference.getReferenceType()),
            "operand_index": int(reference.getOperandIndex()),
            "source": str(reference.getSource()),
        }
        for reference in reference_manager.getReferencesFrom(reference_source)
    ]
    incoming_references = [
        {
            "from": address_text(reference.getFromAddress()),
            "to": address_text(reference.getToAddress()),
            "type": str(reference.getReferenceType()),
            "operand_index": int(reference.getOperandIndex()),
            "source": str(reference.getSource()),
        }
        for reference in reference_manager.getReferencesTo(address)
    ]
    pseudo_subroutine_validation = None
    pseudo_flow_diagnostics = None
    try:
        from ghidra.app.util import PseudoDisassembler, PseudoDisassemblerContext
        from jpype import JProxy

        pseudo_disassembler = PseudoDisassembler(program)
        pseudo_context = PseudoDisassemblerContext(program.getProgramContext())
        function_iterator = program.getFunctionManager().getFunctions(True)
        candidate_context = None
        if function_iterator.hasNext():
            context_function = function_iterator.next()
            candidate_context = program.getProgramContext().getDisassemblyContext(context_function.getEntryPoint())
        if candidate_context is not None:
            # AIF reuses the RegisterValue associated with this repeated two-instruction key and seeds it at the
            # candidate before checkValidSubroutine/followSubFlows. The integration PE currently has one such value.
            pseudo_context.setValue(
                candidate_context.getRegister(), address, candidate_context.getUnsignedValueIgnoreMask()
            )
        pseudo_valid = bool(pseudo_disassembler.checkValidSubroutine(address, pseudo_context, True, False))
        pseudo_subroutine_validation = {
            "valid": pseudo_valid,
            "instructions_checked": int(pseudo_disassembler.getLastCheckValidInstructionCount()),
        }
        pseudo_flow = {
            "instruction_count": 0,
            "adds_information": False,
            "instructions": [],
        }

        def process_pseudo_instruction(pseudo_instruction: object) -> bool:
            """Mirror the AIF follow-flow evidence callback for a bounded address probe."""
            if pseudo_instruction is None:
                pseudo_flow["adds_information"] = False
                pseudo_flow["instructions"].append({"decode_failed": True})
                return False
            pseudo_flow["instruction_count"] += 1
            flow_type = pseudo_instruction.getFlowType()
            is_terminal = bool(flow_type.isTerminal())
            flows = list(pseudo_instruction.getFlows())
            first_flow = address_text(flows[0]) if flows else None
            mapped_flow = bool(flows) and bool(program.getMemory().contains(flows[0]))
            known_code_flow = bool(flows) and listing.getInstructionAt(flows[0]) is not None
            if is_terminal:
                keep_going = True
            elif flows and not mapped_flow:
                pseudo_flow["adds_information"] = False
                keep_going = False
            else:
                if bool(flow_type.isCall()):
                    pseudo_flow["adds_information"] = True
                if bool(flow_type.isJump()) and known_code_flow:
                    pseudo_flow["adds_information"] = True
                keep_going = True
            pseudo_flow["instructions"].append(
                {
                    "address": address_text(pseudo_instruction.getAddress()),
                    "text": str(pseudo_instruction),
                    "flow_type": str(flow_type),
                    "terminal": is_terminal,
                    "has_fallthrough": bool(pseudo_instruction.hasFallthrough()),
                    "fall_through": address_text(pseudo_instruction.getFallThrough())
                    if pseudo_instruction.getFallThrough() is not None
                    else None,
                    "first_flow": first_flow,
                    "first_flow_mapped": mapped_flow,
                    "first_flow_is_existing_instruction": known_code_flow,
                    "continues": keep_going,
                }
            )
            return keep_going

        pseudo_processor = JProxy(
            "ghidra.app.util.PseudoFlowProcessor",
            dict(process=process_pseudo_instruction, followFlows=lambda _instruction: True),
        )
        pseudo_flow_body = pseudo_disassembler.followSubFlows(address, pseudo_context, 4000, pseudo_processor)
        defined_data_iterator = program.getListing().getDefinedData(pseudo_flow_body, True)
        defined_data_samples = []
        defined_data_found = bool(defined_data_iterator.hasNext())
        while defined_data_iterator.hasNext() and len(defined_data_samples) < 16:
            data_item = defined_data_iterator.next()
            defined_data_samples.append(
                {
                    "address": address_text(data_item.getAddress()),
                    "end": address_text(data_item.getMaxAddress()),
                    "data_type": str(data_item.getDataType().getName()),
                    "length": int(data_item.getLength()),
                }
            )
        pseudo_flow["body_ranges"] = [
            {"start": address_text(item.getMinAddress()), "end": address_text(item.getMaxAddress())}
            for item in pseudo_flow_body.getAddressRanges()
        ]
        pseudo_flow["defined_data_found"] = defined_data_found
        pseudo_flow["defined_data_sample_count"] = len(defined_data_samples)
        pseudo_flow["defined_data_samples_truncated"] = bool(defined_data_iterator.hasNext())
        pseudo_flow["defined_data_samples"] = defined_data_samples
        if pseudo_flow["instruction_count"] <= 2 or (
            not pseudo_flow["adds_information"] and pseudo_flow["instruction_count"] < 50
        ):
            pseudo_flow["aif_rejection_reason"] = (
                "pseudo_body_too_short"
                if pseudo_flow["instruction_count"] <= 2
                else "insufficient_information_and_start_frequency_below_50"
            )
        pseudo_flow_diagnostics = pseudo_flow
    except Exception as error:
        # Preserve listing evidence even when a language-specific pseudo decoder cannot validate this address.
        pseudo_subroutine_validation = {"error": type(error).__name__, "message": str(error)[:240]}
        pseudo_flow_diagnostics = {"error": type(error).__name__, "message": str(error)[:240]}

    aif_signature_diagnostics = None
    try:
        from ghidra.app.plugin.processors.sleigh import SleighDebugLogger
        from ghidra.app.plugin.processors.sleigh.SleighDebugLogger import SleighDebugMode
        from ghidra.program.model.mem import MemoryBufferImpl
        from ghidra.app.util import PseudoDisassemblerContext

        listing = program.getListing()
        program_context = program.getProgramContext()
        debug_mode = SleighDebugMode.MASKS_ONLY

        def masked_instruction_bytes(
            entry: object, context: object = None, candidate: bool = False, candidate_second: bool = False
        ) -> bytes:
            """Recreate AIF's two instruction signature bytes using SleighDebugLogger masks."""
            if candidate:
                pseudo_context = PseudoDisassemblerContext(program_context)
                if context is not None:
                    pseudo_context.flowStart(entry)
                    pseudo_context.setRegisterValue(context)
                logger = SleighDebugLogger(
                    MemoryBufferImpl(program.getMemory(), entry), pseudo_context, program.getLanguage(), debug_mode
                )
            else:
                logger = SleighDebugLogger(program, entry, debug_mode)
            if logger.parseFailed():
                return b""
            mask = bytearray((int(byte) & 0xFF) for byte in logger.getInstructionMask())
            if len(mask) == 1:
                mask[0] = 0xFF
            first = bytes((int(byte) & 0xFF) for byte in logger.getMaskedBytes(bytes(mask)))
            next_entry = entry.add(len(first))
            if not candidate and listing.getInstructionAt(next_entry) is None:
                # Ghidra's frequency map hashes the following instruction only when it already exists in Listing.
                # Candidate scanning differs: it always decodes a second instruction from the program bytes.
                return first
            if candidate and not candidate_second:
                return first
            next_logger = (
                SleighDebugLogger(
                    MemoryBufferImpl(program.getMemory(), next_entry), pseudo_context, program.getLanguage(), debug_mode
                )
                if candidate
                else SleighDebugLogger(program, next_entry, debug_mode)
            )
            if next_logger.parseFailed():
                return b""
            next_mask = bytearray((int(byte) & 0xFF) for byte in next_logger.getInstructionMask())
            if len(next_mask) == 1:
                next_mask[0] = 0xFF
            second = bytes((int(byte) & 0xFF) for byte in next_logger.getMaskedBytes(bytes(next_mask)))
            return first + second

        def java_big_integer_key(raw: bytes) -> int:
            """Use signed BigInteger(byte[]) semantics from Ghidra's HashMap signature keys."""
            return int.from_bytes(raw, byteorder="big", signed=True) if raw else 0

        function_manager = program.getFunctionManager()
        frequencies: dict[int, int] = {}
        key_contexts: dict[int, object] = {}
        contexts: dict[str, object] = {}
        for function in function_manager.getFunctions(True):
            function_entry = function.getEntryPoint()
            if listing.getInstructionAt(function_entry) is None:
                continue
            raw_key = masked_instruction_bytes(function_entry)
            if not raw_key:
                continue
            key = java_big_integer_key(raw_key)
            frequencies[key] = frequencies.get(key, 0) + 1
            key_contexts.setdefault(key, program_context.getDisassemblyContext(function_entry))
            context_value = program_context.getDisassemblyContext(function_entry)
            context_key = "<null>" if context_value is None else str(context_value)
            contexts.setdefault(context_key, context_value)

        candidate_matches = []
        for context_key, context_value in contexts.items():
            candidate_raw_key = masked_instruction_bytes(
                address, context_value, candidate=True, candidate_second=True
            )
            if not candidate_raw_key:
                candidate_matches.append({"context": context_key, "signature_available": False})
                continue
            candidate_key = java_big_integer_key(candidate_raw_key)
            mapped_context = key_contexts.get(candidate_key)
            candidate_matches.append(
                {
                    "context": context_key,
                    "signature_available": True,
                    "signature_hex": candidate_raw_key.hex(),
                    "start_count": frequencies.get(candidate_key),
                    "mapped_signature_context": "<null>" if mapped_context is None else str(mapped_context),
                    "context_matches_map_value": mapped_context == context_value,
                    "passes_aif_frequency_gate": frequencies.get(candidate_key, 0) >= 4
                    and mapped_context == context_value,
                }
            )
        aif_signature_diagnostics = {
            "known_function_count": int(function_manager.getFunctionCount()),
            "distinct_context_count": len(contexts),
            "candidate_context_matches": candidate_matches,
        }
    except Exception as error:
        # This diagnostic is supplementary; it must not prevent other listing facts from being emitted.
        aif_signature_diagnostics = {"error": type(error).__name__, "message": str(error)[:240]}

    return {
        "address": address_text(address),
        "code_unit": code_unit_details,
        "instruction_at_address": instruction_at is not None,
        "instruction_containing_address": instruction_containing is not None,
        "instruction": instruction,
        "fall_from_evidence": fall_from_evidence,
        "java_guard_could_fall_through": (
            fall_from_evidence["java_guard_could_fall_through"] if fall_from_evidence is not None else True
        ),
        "function_at_address": address_text(exact_function.getEntryPoint()) if exact_function is not None else None,
        "function_containing_address": address_text(containing_function.getEntryPoint())
        if containing_function is not None
        else None,
        "external_entry_point": bool(program.getSymbolTable().isExternalEntryPoint(address)),
        "relocation": {
            "table_is_relocatable": bool(relocation_table.isRelocatable()),
            "table_size": int(relocation_table.getSize()),
            "has_relocation_at_address": bool(relocation_table.hasRelocation(address)),
        },
        "memory_block": {
            "name": str(memory_block.getName()),
            "start": address_text(memory_block.getStart()),
            "end": address_text(memory_block.getEnd()),
            "initialized": bool(memory_block.isInitialized()),
            "executable": bool(memory_block.isExecute()),
        }
        if memory_block is not None
        else None,
        "outgoing_references": outgoing_references,
        "incoming_references": incoming_references,
        "pseudo_subroutine_validation": pseudo_subroutine_validation,
        "pseudo_flow_diagnostics": pseudo_flow_diagnostics,
        "aif_signature_diagnostics": aif_signature_diagnostics,
    }


def markdown_cell(value: object) -> str:
    """Escape arbitrary metadata for a single Markdown table cell.

    @param value Value supplied by Ghidra or the host process.
    @return Text with pipe and newline characters made safe for a table row.
    """
    return str(value).replace("|", r"\|").replace("\r", "").replace("\n", "<br>")


def code_fence(content: str, language: str = "") -> str:
    """Build a Markdown code fence that cannot be closed by its own content.

    @param content Decompiled source or p-code text to enclose.
    @param language Optional Markdown code-language hint.
    @return Complete fenced block, including opening and closing delimiters.
    """
    longest_run = max((len(match.group(0)) for match in re.finditer(r"`+", content)), default=0)
    fence = "`" * max(3, longest_run + 1)
    return f"{fence}{language}\n{content.rstrip()}\n{fence}"


def body_ranges(function: object) -> list[tuple[object, object]]:
    """Return the function's address ranges in ascending entry order.

    @param function Ghidra function whose possibly discontiguous body is read.
    @return Start/end address pairs sorted by numeric start offset.
    """
    ranges = [
        (address_range.getMinAddress(), address_range.getMaxAddress())
        for address_range in function.getBody().getAddressRanges()
    ]
    return sorted(ranges, key=lambda pair: address_value(pair[0]))


def function_rows(program: object) -> list[object]:
    """Return local functions in deterministic entry-address order.

    @param program Imported Ghidra program after the requested analyzers finish.
    @return Non-external functions, including thunks, sorted by entry address.
    """
    functions = [
        function
        for function in program.getFunctionManager().getFunctions(True)
        if not function.isExternal()
    ]
    return sorted(functions, key=lambda function: address_value(function.getEntryPoint()))


def string_inventory_rows(program: object) -> list[dict[str, object]]:
    """Collect Ghidra's canonical initialized-memory string instances.

    @param program Analyzed Ghidra program whose listing owns defined data.
    @return Address-sorted rows containing exact start, end, length, and datatype name.
    @raises RuntimeError If Ghidra's defined-string iterator cannot traverse the listing.
    """
    from ghidra.program.util import DefinedStringIterator

    iterator = DefinedStringIterator.forProgram(program)
    rows = []
    while iterator.hasNext():
        data = iterator.next()
        rows.append(
            {
                "address": address_text(data.getAddress()),
                "end_address": address_text(data.getMaxAddress()),
                "length": int(data.getLength()),
                "data_type": str(data.getDataType().getName()),
                "value_preview": str(data.getValue())[:160],
            }
        )
    rows.sort(key=lambda row: int(str(row["address"]), 16))
    return rows


def collect_entity_counts(program: object) -> dict[str, object]:
    """Count final Listing and analysis entities without copying their full payloads.

    @param program Ghidra program before or after the requested analyzers run.
    @return Stable family totals and low-cardinality breakdowns for references, data, symbols, variables, and
        bookmarks. The snapshot separates import-time state from analyzer-produced net changes.
    @remarks These counts expose artifact families that functions.json cannot describe. Native-only transient
        proposals and constant facts have no one-to-one persisted Ghidra table; their observable references and
        defined-data effects are covered by the corresponding Listing families.
    """
    listing = program.getListing()
    local_functions = function_rows(program)
    function_manager = program.getFunctionManager()
    external_function_count = 0
    all_functions = function_manager.getFunctions(True)
    while all_functions.hasNext():
        if all_functions.next().isExternal():
            external_function_count += 1

    data_types: dict[str, int] = {}
    data_iterator = listing.getDefinedData(True)
    while data_iterator.hasNext():
        data = data_iterator.next()
        data_type = str(data.getDataType().getName())
        data_types[data_type] = data_types.get(data_type, 0) + 1

    reference_types: dict[str, int] = {}
    reference_sources: dict[str, int] = {}
    reference_iterator = program.getReferenceManager().getReferenceIterator(program.getMinAddress())
    while reference_iterator.hasNext():
        reference = reference_iterator.next()
        reference_type = str(reference.getReferenceType())
        reference_source = str(reference.getSource())
        reference_types[reference_type] = reference_types.get(reference_type, 0) + 1
        reference_sources[reference_source] = reference_sources.get(reference_source, 0) + 1

    symbol_types: dict[str, int] = {}
    symbol_sources: dict[str, int] = {}
    symbol_iterator = program.getSymbolTable().getAllSymbols(True)
    symbol_count = 0
    while symbol_iterator.hasNext():
        symbol = symbol_iterator.next()
        symbol_count += 1
        symbol_type = str(symbol.getSymbolType())
        symbol_source = str(symbol.getSource())
        symbol_types[symbol_type] = symbol_types.get(symbol_type, 0) + 1
        symbol_sources[symbol_source] = symbol_sources.get(symbol_source, 0) + 1

    stack_variables = 0
    functions_with_stack_variables = 0
    for function in local_functions:
        function_stack_variables = 0
        for variable in function.getAllVariables():
            if variable.isStackVariable():
                stack_variables += 1
                function_stack_variables += 1
        if function_stack_variables != 0:
            functions_with_stack_variables += 1

    bookmark_categories: dict[str, int] = {}
    bookmark_iterator = program.getBookmarkManager().getBookmarksIterator()
    bookmark_count = 0
    while bookmark_iterator.hasNext():
        bookmark = bookmark_iterator.next()
        category = str(bookmark.getCategory())
        bookmark_count += 1
        bookmark_categories[category] = bookmark_categories.get(category, 0) + 1

    external_entry_points = 0
    entry_point_iterator = program.getSymbolTable().getExternalEntryPointIterator()
    while entry_point_iterator.hasNext():
        entry_point_iterator.next()
        external_entry_points += 1

    from ghidra.program.util import DefinedStringIterator

    string_iterator = DefinedStringIterator.forProgram(program)
    string_count = 0
    while string_iterator.hasNext():
        string_iterator.next()
        string_count += 1

    return {
        # Function ID filters libraries against the program's compiler and source-language identity.
        "program_id": {
            "language_id": str(program.getLanguageID()),
            "compiler_spec": str(program.getCompilerSpec().getCompilerSpecID()),
            # ProgramDB persists source-language identities as a program option; reading the
            # option also works on PyGhidra runtimes that do not expose interface default methods.
            "source_language_ids": sorted(
                source.strip()
                for source in str(
                    program.getOptions("Program Information").getString("Source Languages", "")
                ).split(",")
                if source.strip()
            ),
        },
        "instructions": int(listing.getNumInstructions()),
        "local_functions": len(local_functions),
        "external_functions": external_function_count,
        "references": {
            "total": sum(reference_types.values()),
            "by_type": dict(sorted(reference_types.items())),
            "by_source": dict(sorted(reference_sources.items())),
        },
        "defined_data": {
            "total": int(listing.getNumDefinedData()),
            "by_data_type": dict(sorted(data_types.items())),
        },
        "strings": string_count,
        "symbols": {
            "total": symbol_count,
            "by_type": dict(sorted(symbol_types.items())),
            "by_source": dict(sorted(symbol_sources.items())),
        },
        "stack_variables": stack_variables,
        "functions_with_stack_variables": functions_with_stack_variables,
        "bookmarks": {"total": bookmark_count, "by_category": dict(sorted(bookmark_categories.items()))},
        "external_entry_points": external_entry_points,
    }


def render_instruction_inventory_json(input_path: Path, enabled_analyzers: list[str], program: object) -> str:
    """Render the exact post-analysis Listing instruction starts for differential set comparison.

    @param input_path Executable imported for this oracle pass.
    @param enabled_analyzers Analyzer names selected for the pass.
    @param program Analyzed Ghidra program whose Listing owns the instruction units.
    @return Stable JSON with every instruction start and its decoded length.
    """
    instructions = []
    iterator = program.getListing().getInstructions(True)
    while iterator.hasNext():
        instruction = iterator.next()
        instructions.append(
            {
                "address": f"0x{address_value(instruction.getAddress()):X}",
                "length": int(instruction.getLength()),
            }
        )
    return json.dumps(
        {
            "schema_version": 1,
            "input_executable": str(input_path),
            "enabled_analyzers": enabled_analyzers,
            "instruction_count": len(instructions),
            "instructions": instructions,
        },
        indent=2,
        sort_keys=True,
    ) + "\n"


def render_stack_variable_inventory_json(input_path: Path, enabled_analyzers: list[str], program: object) -> str:
    """Render local functions' final stack variables for per-function analyzer comparison.

    @param input_path Executable imported for this oracle pass.
    @param enabled_analyzers Analyzer names selected for the pass.
    @param program Analyzed Ghidra program whose FunctionDB owns stack variables.
    @return Stable JSON rows keyed by function entry, stack offset, and storage size.
    """
    from ghidra.program.model.listing import Parameter

    functions = []
    variable_count = 0
    for function in function_rows(program):
        variables = []
        for variable in function.getAllVariables():
            if not variable.isStackVariable():
                continue
            variables.append(
                {
                    "offset": int(variable.getStackOffset()),
                    "size": int(variable.getLength()),
                    "name": str(variable.getName()),
                    "parameter": isinstance(variable, Parameter),
                    "data_type": str(variable.getDataType().getName()),
                    "storage": str(variable.getVariableStorage()),
                }
            )
        if not variables:
            continue
        variables.sort(key=lambda row: (row["offset"], row["size"], row["name"], row["parameter"]))
        variable_count += len(variables)
        functions.append(
            {
                "entry_address": f"0x{address_value(function.getEntryPoint()):X}",
                "name": str(function.getName()),
                "variables": variables,
            }
        )
    return json.dumps(
        {
            "schema_version": 1,
            "input_executable": str(input_path),
            "enabled_analyzers": enabled_analyzers,
            "variable_count": variable_count,
            "functions": functions,
        },
        indent=2,
        sort_keys=True,
    ) + "\n"


def render_stack_reference_inventory_json(input_path: Path, enabled_analyzers: list[str], program: object) -> str:
    """Render final Listing references that Ghidra classifies as stack references.

    @param input_path Executable imported for this oracle pass.
    @param enabled_analyzers Analyzer names selected for the pass.
    @param program Analyzed Ghidra program whose Listing owns instruction references.
    @return Stable rows keyed by function entry, source instruction, and stack address.
    """
    references = []
    for function in function_rows(program):
        if function.isExternal():
            continue
        function_entry = address_value(function.getEntryPoint())
        function_name = str(function.getName())
        instructions = program.getListing().getInstructions(function.getBody(), True)
        while instructions.hasNext():
            instruction = instructions.next()
            for reference in instruction.getReferencesFrom():
                if not reference.isStackReference():
                    continue
                references.append(
                    {
                        "function_entry": f"0x{function_entry:X}",
                        "function_name": function_name,
                        "source_address": f"0x{address_value(instruction.getMinAddress()):X}",
                        "target": str(reference.getToAddress()),
                    }
                )
    references.sort(
        key=lambda row: (row["function_entry"], row["source_address"], row["target"], row["function_name"])
    )
    return json.dumps(
        {
            "schema_version": 1,
            "input_executable": str(input_path),
            "enabled_analyzers": enabled_analyzers,
            "reference_count": len(references),
            "references": references,
        },
        indent=2,
        sort_keys=True,
    ) + "\n"


def render_entity_counts_json(
    input_path: Path,
    enabled_analyzers: list[str],
    before: dict[str, object],
    after: dict[str, object],
) -> str:
    """Serialize before/after counts for entity families that lack detailed native row-level oracles.

    @param input_path Executable analyzed by the current Ghidra project.
    @param enabled_analyzers Exact analyzer names enabled in that project.
    @param before Import-time family counts captured immediately before analysis.
    @param after Final family counts captured after all selected analyzers complete.
    @return Stable JSON with final counts, import baseline counts, and signed net deltas.
    """
    deltas: dict[str, object] = {}
    for key, after_value in after.items():
        # Program identity is static analysis input metadata, not a count to delta.
        if key == "program_id":
            continue
        before_value = before.get(key)
        if isinstance(after_value, int) and isinstance(before_value, int):
            deltas[key] = after_value - before_value
        elif isinstance(after_value, dict) and isinstance(before_value, dict):
            after_mapping = after_value
            before_mapping = before_value
            if "total" in after_mapping:
                deltas[key] = {"total": int(after_mapping["total"]) - int(before_mapping.get("total", 0))}
                breakdown_key = next(
                    (name for name in after_mapping if name.startswith("by_")), None
                )
                if breakdown_key is not None:
                    after_breakdown = after_mapping[breakdown_key]
                    before_breakdown = before_mapping.get(breakdown_key, {})
                    deltas[key][breakdown_key] = {
                        item: int(after_breakdown.get(item, 0)) - int(before_breakdown.get(item, 0))
                        for item in sorted(set(after_breakdown) | set(before_breakdown))
                    }
            else:
                deltas[key] = {
                    item: int(after_value.get(item, 0)) - int(before_value.get(item, 0))
                    for item in sorted(set(after_value) | set(before_value))
                }
    return json.dumps(
        {
            "schema_version": ENTITY_COUNTS_SCHEMA_VERSION,
            "input_executable": input_path.name,
            "enabled_analyzers": enabled_analyzers,
            "definitions": {
                "references": "All ReferenceManager rows, with totals split by reference kind and Ghidra source",
                "defined_data": "All Listing CodeUnit data objects with total count split by datatype name",
                "symbols": "All SymbolTable rows including dynamic symbols, split by symbol kind and source",
                "stack_variables": "Stack variables returned by getAllVariables for each non-external function",
                "external_entry_points": "Addresses returned by SymbolTable.getExternalEntryPointIterator",
                "program_id": "Compiler and source-language identity used by Function ID library filters",
                "native_only": [
                    "address-table candidates are observable through references and defined data but are transient in Ghidra",
                    "constant-propagation facts and function-candidate proposals are transient analyzer state",
                    "embedded-media classifications have no one-to-one persisted Listing category",
                ],
            },
            "before_analysis": before,
            "after_analysis": after,
            "net_count_changes": deltas,
        },
        indent=2,
        sort_keys=True,
    ) + "\n"


def render_string_inventory_json(
    input_path: Path,
    enabled_analyzers: list[str],
    before_rows: list[dict[str, object]],
    after_rows: list[dict[str, object]],
) -> str:
    """Serialize Ghidra string counts and address ranges for entity-level comparison.

    @param input_path Executable analyzed by the current Ghidra project.
    @param enabled_analyzers Exact analyzer names enabled in that project.
    @param before_rows Defined strings captured immediately before project analysis.
    @param after_rows Defined strings captured immediately after project analysis.
    @return Stable, indented JSON containing complete before/after inventories and their deltas.
    """
    before_by_address = {str(row["address"]): row for row in before_rows}
    after_by_address = {str(row["address"]): row for row in after_rows}
    added = [
        row
        for address, row in after_by_address.items()
        if address not in before_by_address
    ]
    removed = [
        row
        for address, row in before_by_address.items()
        if address not in after_by_address
    ]
    changed = [
        {"before": before_by_address[address], "after": after_by_address[address]}
        for address in sorted(
            before_by_address.keys() & after_by_address.keys(),
            key=lambda value: int(value, 16),
        )
        if before_by_address[address] != after_by_address[address]
    ]
    return json.dumps(
        {
            "schema_version": STRING_INVENTORY_SCHEMA_VERSION,
            "input_executable": input_path.name,
            "enabled_analyzers": enabled_analyzers,
            "definition": "Ghidra DefinedStringIterator.forProgram after analysis",
            "before_count": len(before_rows),
            "after_count": len(after_rows),
            "added_count": len(added),
            "removed_count": len(removed),
            "changed_count": len(changed),
            "before": before_rows,
            "after": after_rows,
            "added": added,
            "removed": removed,
            "changed": changed,
        },
        indent=2,
        sort_keys=True,
    ) + "\n"


def render_bookmark_inventory_json(input_path: Path, enabled_analyzers: list[str], program: object) -> str:
    """Serialize every post-analysis bookmark with its exact address and category.

    @param input_path Executable analyzed by the current Ghidra project.
    @param enabled_analyzers Exact analyzer names enabled in that project.
    @param program Analyzed Ghidra program whose bookmark manager owns the result set.
    @return Stable JSON rows sorted by address and category for analyzer-output comparisons.
    """
    bookmarks = []
    iterator = program.getBookmarkManager().getBookmarksIterator()
    while iterator.hasNext():
        bookmark = iterator.next()
        bookmarks.append(
            {
                "address": address_text(bookmark.getAddress()),
                "category": str(bookmark.getCategory()),
                "comment": str(bookmark.getComment() or ""),
                "type": str(bookmark.getTypeString()),
            }
        )
    bookmarks.sort(
        key=lambda row: (
            int(str(row["address"]), 16),
            str(row["category"]),
            str(row["comment"]),
        )
    )
    counts_by_category = {}
    for bookmark in bookmarks:
        category = str(bookmark["category"])
        counts_by_category[category] = counts_by_category.get(category, 0) + 1
    return json.dumps(
        {
            "schema_version": BOOKMARK_INVENTORY_SCHEMA_VERSION,
            "input_executable": input_path.name,
            "enabled_analyzers": enabled_analyzers,
            "definition": "All bookmarks returned by BookmarkManager after analysis",
            "count": len(bookmarks),
            "counts_by_category": counts_by_category,
            "bookmarks": bookmarks,
        },
        indent=2,
        sort_keys=True,
    ) + "\n"


def option_value(options: object, name: str, option_type: object) -> str:
    """Read one analyzer option using Ghidra's canonical text serialization.

    @param options Ghidra options object owning the named parameter.
    @param name Exact option name from the installed Ghidra analyzer.
    @param option_type Ghidra OptionType value used to select a typed accessor.
    @return Stable string form of the option value, or an explicit marker if
        this Ghidra release exposes an unsupported option type.
    """
    type_name = str(option_type).upper()
    try:
        # Options owns type-specific serialization, including files and enums
        # that cannot be faithfully read through primitive getters.
        return str(options.getValueAsString(name))
    except Exception:
        pass

    accessors = (
        ("BOOLEAN", "getBoolean", False),
        ("INT", "getInt", 0),
        ("LONG", "getLong", 0),
        ("SHORT", "getShort", 0),
        ("BYTE", "getByte", 0),
        ("FLOAT", "getFloat", 0.0),
        ("DOUBLE", "getDouble", 0.0),
        ("STRING", "getString", ""),
    )
    for marker, accessor_name, default_value in accessors:
        if marker in type_name:
            try:
                value = getattr(options, accessor_name)(name, default_value)
                return str(value).lower() if isinstance(default_value, bool) else str(value)
            except Exception:
                # Fall through to the generic accessor because some option
                # providers expose compatibility types through object values.
                break

    for accessor_name in ("getObject", "getOption", "getValue"):
        try:
            accessor = getattr(options, accessor_name)
            try:
                value = accessor(name, None)
            except TypeError:
                value = accessor(name)
            if value is not None:
                return str(value)
        except Exception:
            continue
    return f"<value unavailable for {type_name}>"


def analyzer_parameters(analysis_options: object, enabled: list[str]) -> dict[str, list[tuple[str, str, str]]]:
    """Collect each enabled analyzer's options after analyzer selection.

    @param analysis_options Program-level Ghidra analysis options container.
    @param enabled Analyzer names confirmed enabled by Ghidra.
    @return Analyzer name to ordered (option, type, value) parameter rows.
        An empty list means that the analyzer declares no extra parameters.
    """
    parameters: dict[str, list[tuple[str, str, str]]] = {}
    for analyzer_name in enabled:
        analyzer_options = analysis_options.getOptions(analyzer_name)
        rows = []
        for option_name in sorted(str(name) for name in analyzer_options.getOptionNames()):
            option_type = analyzer_options.getType(option_name)
            rows.append(
                (option_name, str(option_type), option_value(analyzer_options, option_name, option_type))
            )
        parameters[analyzer_name] = rows
    return parameters


def analyzer_name_list(value: str, argument_name: str) -> list[str]:
    """Parse a comma-separated list while preserving exact Ghidra analyzer names.

    @param value User-supplied comma-separated analyzer names.
    @param argument_name CLI option name used in validation diagnostics.
    @return Unique analyzer names in their first-occurrence order.
    @raises argparse.ArgumentTypeError when a list contains an empty item.
    """
    if not value.strip():
        return []
    names = [name.strip() for name in value.split(",")]
    if any(not name for name in names):
        raise argparse.ArgumentTypeError(f"{argument_name} must contain non-empty comma-separated names")
    return list(dict.fromkeys(names))


def read_differential_address_filter(path: Path) -> list[str]:
    """Read function entry addresses from functions.json without materializing its large JSON document.

    @param path Existing function inventory used to restrict noisy decision events to known oracle entries.
    @return Original hexadecimal entry spellings in inventory order.
    @raises ValueError when the document has no top-level functions array or contains an invalid entry address.
    """
    addresses = []
    inside_functions = False
    found_functions_array = False
    with path.open("r", encoding="utf-8") as filter_file:
        for line in filter_file:
            stripped = line.strip()
            if not inside_functions:
                if stripped.startswith('"functions"') and "[" in stripped:
                    inside_functions = True
                    found_functions_array = True
                continue
            if stripped.startswith("]"):
                break
            if not stripped.startswith('"entry_address"'):
                continue
            value = stripped.split(":", 1)[1].strip().rstrip(",").strip('"')
            try:
                int(value, 0)
            except ValueError as error:
                raise ValueError(f"Invalid function entry address in differential filter: {value!r}") from error
            addresses.append(value)
    if not found_functions_array:
        raise ValueError("Differential address filter must contain a top-level functions array")
    return addresses


def configure_analysis(
    project: object,
    program: object,
    analyzer_selection: str,
    excluded_analyzers: list[str],
    create_thunks_early: bool | None,
) -> tuple[list[str], list[str], dict[str, list[tuple[str, str, str]]], str, list[str]]:
    """Apply a named preset or exact analyzer list and snapshot its parameters.

    @param project Open Ghidra project that owns the imported program.
    @param program Imported program to configure before auto-analysis starts.
    @param analyzer_selection `default`, `all`, or a comma-separated exact-name list.
    @param excluded_analyzers Exact names removed from the requested set.
    @param create_thunks_early Optional override for the Subroutine References nested thunk pass.
    @return Enabled names, unavailable requested names, parameter values,
        normalized selection mode, and the exclusions supplied by the caller.
    @raises RuntimeError when Ghidra provides no analyzer configuration or the
        selection enables no analyzer.
    """
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    # Dotted option names belong to an analyzer's settings, not to additional
    # analyzers. Restrict selection to root Boolean toggles so `all` does not
    # accidentally force options such as bookmark creation on.
    available = set()
    for name in options.getOptionNames():
        rendered_name = str(name)
        if "." not in rendered_name and options.getType(name) == OptionType.BOOLEAN_TYPE:
            available.add(rendered_name)
    selection_text = analyzer_selection.strip()
    if selection_text.lower() == "default":
        selection_mode = "default"
        requested = set(WANTED_ANALYZERS)
    elif selection_text.lower() == "all":
        selection_mode = "all"
        requested = set(available)
    else:
        selection_mode = "explicit list"
        requested = set(analyzer_name_list(selection_text, "--analyzers"))

    exclusions = set(excluded_analyzers)
    requested -= exclusions
    if create_thunks_early is not None:
        if "Subroutine References" not in requested or "Subroutine References" not in available:
            raise RuntimeError("--create-thunks-early requires Subroutine References to be selected and available")
        # This nested option controls Ghidra's priority-202 thunk pass independently of the priority-399 normal
        # Subroutine References callback, matching the native manager's separate early-thunk descriptor.
        options.getOptions("Subroutine References").setBoolean("Create Thunks Early", create_thunks_early)
    for name in available:
        # Set only analyzer switches; leave each selected analyzer's own
        # parameter values at Ghidra's defaults unless configured separately.
        options.setBoolean(name, name in requested)

    enabled = sorted(
        str(name)
        for name in options.getOptionNames()
        if "." not in str(name)
        and options.getType(name) == OptionType.BOOLEAN_TYPE
        and options.getBoolean(name, False)
    )
    if not enabled:
        available_names = ", ".join(repr(name) for name in sorted(available))
        raise RuntimeError(
            "Ghidra exposed no enabled analyzers after configuration. "
            f"Available analyzer names: {available_names}"
        )
    missing = sorted(requested - available)
    parameters = analyzer_parameters(options, enabled)
    return enabled, missing, parameters, selection_mode, sorted(excluded_analyzers)


def attach_fid_databases(paths: list[Path]) -> dict[str, object]:
    """Temporarily attach packed Function ID databases to the current Ghidra process.

    @param paths Packed `.fidb` files whose library inventory should be visible to Function ID analysis.
    @return State required to restore this process's FID registry and preferences after analysis.
    @raises RuntimeError when Ghidra rejects any requested FID database.
    """
    if not paths:
        return {}

    from ghidra.feature.fid.db import FidFileManager
    from ghidra.framework.preferences import Preferences
    from java.io import File

    manager = FidFileManager.getInstance()
    old_user_files = Preferences.getProperty("FID.USER.ADDED")
    known_paths = {
        Path(str(fid_file.getPath())).resolve()
        for fid_file in manager.getUserAddedFiles()
    }
    added_files = []
    state = {
        "manager": manager,
        "added_files": added_files,
        "old_user_files": old_user_files,
    }
    try:
        for path in paths:
            resolved = path.resolve()
            if resolved in known_paths:
                continue
            fid_file = manager.addUserFidFile(File(str(resolved)))
            if fid_file is None:
                raise RuntimeError(f"Ghidra rejected Function ID database: {resolved}")
            added_files.append(fid_file)
            known_paths.add(resolved)
    except Exception:
        restore_fid_databases(state)
        raise

    return state


def restore_fid_databases(state: dict[str, object]) -> None:
    """Remove only FID files attached by this run and restore the prior preference value.

    @param state Temporary registration state returned by `attach_fid_databases`.
    """
    if not state:
        return

    from ghidra.framework.preferences import Preferences

    manager = state["manager"]
    for fid_file in reversed(state["added_files"]):
        manager.removeUserFile(fid_file)
    Preferences.setProperty("FID.USER.ADDED", state["old_user_files"])


def function_signature(function: object) -> str:
    """Return Ghidra's display signature with a safe fallback for provider errors.

    @param function Ghidra function to render.
    @return C-like signature, or a diagnostic marker when the API cannot supply it.
    """
    try:
        return str(function.getSignature())
    except Exception as error:
        return f"<signature unavailable: {error}>"


def render_function_information(function: object) -> list[str]:
    """Render the identity, prototype, and body metadata for one function.

    @param function Function whose analyzed properties are recorded.
    @return Markdown lines for the function's metadata section.
    """
    entry = function.getEntryPoint()
    ranges = body_ranges(function)
    range_text = ", ".join(
        f"{address_text(start)}-{address_text(end)}" for start, end in ranges
    ) or "<empty body>"
    # Ghidra's FunctionDB has no general getFunctionType accessor; thunk status
    # is the stable classification the listing API exposes for local functions.
    function_kind = "thunk" if function.isThunk() else "ordinary"
    lines = [
        "## Function information",
        "",
        f"- **Entry address:** `{address_text(entry)}`",
        f"- **Name:** `{markdown_cell(function.getName())}`",
        f"- **Namespace:** `{markdown_cell(function.getParentNamespace())}`",
        f"- **Signature:** `{markdown_cell(function_signature(function))}`",
        f"- **Body ranges:** `{range_text}`",
        f"- **Body address count:** `{function.getBody().getNumAddresses()}`",
        f"- **Function kind:** `{function_kind}`",
        f"- **Thunk:** `{str(function.isThunk()).lower()}`",
        f"- **No return:** `{str(function.hasNoReturn()).lower()}`",
        f"- **Calling convention:** `{markdown_cell(function.getCallingConventionName())}`",
        "",
    ]
    return lines


def function_instruction_counts(program: object, function: object) -> tuple[int, int, int]:
    """Count original instructions and readable p-code operations in a function.

    @param program Analyzed program whose listing owns the instruction data.
    @param function Function whose body is counted.
    @return Original instruction count, successfully read p-code operation
        count, and number of instructions whose p-code could not be read.
    """
    instructions = program.getListing().getInstructions(function.getBody(), True)
    instruction_count = 0
    operation_count = 0
    pcode_error_count = 0
    while instructions.hasNext():
        instruction = instructions.next()
        instruction_count += 1
        try:
            operation_count += sum(1 for _ in instruction.getPcode())
        except Exception:
            # Preserve a usable inventory while exposing partial p-code counts
            # through the error count in the aggregate JSON.
            pcode_error_count += 1
    return instruction_count, operation_count, pcode_error_count


def function_inventory_entry(
    program: object, function: object, relationships: dict[str, object]
) -> dict[str, object]:
    """Create compact JSON metadata for one analyzed local function.

    @param program Analyzed program supplying the instruction listing.
    @param function Non-external function whose report metadata is summarized.
    @param relationships Cached local caller/callee sets and query diagnostics.
    @return JSON-serializable identity, prototype/call-fixup, body, and instruction counts.
    """
    instruction_count, operation_count, pcode_error_count = function_instruction_counts(
        program, function
    )
    ranges = [
        {"start": address_text(start), "end": address_text(end)}
        for start, end in body_ranges(function)
    ]
    is_thunk = bool(function.isThunk())
    call_fixup = function.getCallFixup()
    called_functions = relationships["called_functions"]
    calling_functions = relationships["calling_functions"]
    entry = {
        "entry_address": address_text(function.getEntryPoint()),
        "name": str(function.getName()),
        "namespace": str(function.getParentNamespace()),
        "signature": function_signature(function),
        "body_ranges": ranges,
        "body_address_count": int(function.getBody().getNumAddresses()),
        "function_kind": "thunk" if is_thunk else "ordinary",
        "is_thunk": is_thunk,
        "no_return": bool(function.hasNoReturn()),
        "call_fixup": str(call_fixup) if call_fixup is not None else None,
        "calling_convention": str(function.getCallingConventionName()),
        "original_instruction_count": instruction_count,
        "pcode_operation_count": operation_count,
        "pcode_extraction_error_count": pcode_error_count,
        "called_function_count": len(called_functions) if called_functions is not None else None,
        "calling_function_count": len(calling_functions) if calling_functions is not None else None,
    }
    errors = {
        key: relationships[f"{key}_error"]
        for key in ("called_functions", "calling_functions")
        if relationships[f"{key}_error"]
    }
    if errors:
        # A null count plus its query error distinguishes unavailable graph
        # data from a confirmed function with no local relationships.
        entry["call_relationship_errors"] = errors
    return entry


def render_function_inventory_json(
    input_path: Path, repo_root: Path, program: object, entries: list[dict[str, object]]
) -> str:
    """Serialize the complete local function inventory without code bodies.

    @param input_path Executable analyzed by Ghidra.
    @param repo_root Repository root used to keep in-repository paths portable.
    @param program Fully analyzed program providing architecture metadata.
    @param entries Compact metadata for every discovered local function.
    @return Indented UTF-8 JSON text ending with a newline.
    """
    binary_path = input_path.resolve()
    try:
        relative_input = binary_path.relative_to(repo_root.resolve()).as_posix()
    except ValueError:
        # External binaries have no repository-relative identity, so retain
        # only their filename instead of embedding a machine-specific path.
        relative_input = binary_path.name
    payload = {
        "schema_version": 1,
        "generated_at_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "input": {
            "path": relative_input,
            "sha256": file_sha256(binary_path),
            "format": str(program.getExecutableFormat()),
            "language_id": str(program.getLanguageID()),
        },
        "function_count": len(entries),
        "functions": entries,
    }
    return json.dumps(payload, ensure_ascii=False, indent=2) + "\n"


def function_report_filename(function: object) -> str:
    """Return the stable address-based Markdown filename for a Ghidra function.

    @param function Function whose entry point identifies its report.
    @return Uppercase `FUN_<address>.md` filename independent of the symbol name.
    """
    return f"FUN_{address_value(function.getEntryPoint()):X}.md"


def function_call_relationships(function: object) -> dict[str, object]:
    """Query unique local callees and callers once for reuse in all artifacts.

    Ghidra owns call-reference semantics, so these rows use its caller/callee
    queries. External functions are omitted because this exporter creates
    function reports and inventory counts only for local functions.

    @param function Local function whose outgoing and incoming relationships are queried.
    @return Called/calling function lists and per-query diagnostics. A failed
        query has a null list so it cannot be mistaken for a confirmed zero.
    """
    from ghidra.util.task import TaskMonitor

    relationships = {}
    relationship_queries = (
        ("called_functions", function.getCalledFunctions),
        ("calling_functions", function.getCallingFunctions),
    )
    for key, query in relationship_queries:
        try:
            related_functions = [
                related for related in query(TaskMonitor.DUMMY) if not related.isExternal()
            ]
            related_functions.sort(
                key=lambda related: (
                    address_value(related.getEntryPoint()),
                    str(related.getName()),
                )
            )
            relationships[key] = related_functions
            relationships[f"{key}_error"] = None
        except Exception as error:
            # Keep caller and callee failures independent so one successful
            # direction remains useful when the other Ghidra query fails.
            relationships[key] = None
            relationships[f"{key}_error"] = str(error) or error.__class__.__name__
    return relationships


def render_function_call_relationships(
    exported_addresses: set[int],
    relationships: dict[str, object],
) -> list[str]:
    """Render relationship counts and collapsible address-based report links.

    @param exported_addresses Entry offsets with reports in the current sample.
    @param relationships Cached local caller/callee sets and query diagnostics.
    @return Markdown lines with counts outside the collapsible function lists.
    """
    lines = [
        "## Call relationships",
        "",
        f"- **Called local functions:** `{len(relationships['called_functions']) if relationships['called_functions'] is not None else 'unavailable'}`",
        f"- **Calling local functions:** `{len(relationships['calling_functions']) if relationships['calling_functions'] is not None else 'unavailable'}`",
        "",
        "<details>",
        "<summary>Show called and calling functions</summary>",
        "",
    ]
    relationship_queries = (
        ("### Functions called", "called_functions"),
        ("### Calling functions", "calling_functions"),
    )
    for heading, key in relationship_queries:
        lines.extend([heading, ""])
        related_functions = relationships[key]
        if related_functions is None:
            error = relationships[f"{key}_error"]
            lines.extend([f"- <call-reference query failed: {markdown_cell(error)}>", ""])
            continue

        if not related_functions:
            lines.extend(["- None", ""])
            continue
        for related in related_functions:
            related_address = address_value(related.getEntryPoint())
            filename = function_report_filename(related)
            export_note = " *(report not included in this sample)*" if related_address not in exported_addresses else ""
            lines.append(
                f"- [{filename}]({filename}) — `{markdown_cell(related.getName())}` at "
                f"`{address_text(related.getEntryPoint())}`{export_note}"
            )
        lines.append("")
    lines.extend(["</details>", ""])
    return lines


def pcode_varnode_text(program: object, varnode: object) -> str:
    """Format a p-code varnode with register names and explicit address spaces.

    @param program Ghidra program used to resolve architecture register names.
    @param varnode P-code input or output value to format.
    @return Readable register, constant, unique, or address-space expression.
    """
    address = varnode.getAddress()
    offset = int(address.getOffset())
    size = int(varnode.getSize())
    if varnode.isConstant():
        return f"0x{offset:X}:{size}"
    if varnode.isRegister():
        try:
            register = program.getRegister(varnode)
            if register is not None:
                return str(register.getName())
        except Exception:
            # Register aliases may not resolve at a partial-width subregister;
            # the address-space form still preserves the exact p-code operand.
            pass
    if varnode.isUnique():
        return f"unique_{offset:X}:{size}"
    space_name = str(address.getAddressSpace().getName())
    return f"{space_name}[0x{offset:X}]:{size}"


def pretty_pcode_operation(program: object, operation: object) -> str:
    """Format one low p-code operation without hiding its opcode or operands.

    @param program Ghidra program used for register-name resolution.
    @param operation Instruction-level PcodeOp to serialize.
    @return Assignment-like operation text with an explicit opcode and operands.
    """
    mnemonic = str(operation.getMnemonic())
    output = operation.getOutput()
    inputs = [
        pcode_varnode_text(program, operation.getInput(index))
        for index in range(operation.getNumInputs())
    ]
    expression = f"{mnemonic}({', '.join(inputs)})"
    if output is not None:
        return f"{pcode_varnode_text(program, output)} = {expression}"
    return expression


def render_low_pcode(program: object, function: object) -> tuple[list[str], int, int]:
    """Render every instruction and its p-code in a collapsible Markdown block.

    @param program Analyzed program supplying the instruction listing.
    @param function Function body whose instruction semantics are exported.
    @return Markdown lines, original machine-instruction count, and successfully
        extracted low p-code operation count. Extraction errors remain visible.
    """
    instructions = program.getListing().getInstructions(function.getBody(), True)
    instruction_rows = []
    operation_count = 0
    while instructions.hasNext():
        instruction = instructions.next()
        try:
            operations = [pretty_pcode_operation(program, operation) for operation in instruction.getPcode()]
            if not operations:
                operations = ["<instruction has no p-code operations>"]
            else:
                operation_count += len(operations)
        except Exception as error:
            operations = [f"<p-code extraction failed: {error}>"]
        instruction_rows.append((instruction, operations))

    lines = [
        "## Low p-code",
        "",
        f"- **Original instructions:** `{len(instruction_rows)}`",
        f"- **P-code instructions (operations):** `{operation_count}`",
        "",
        "<details>",
        "<summary>Expand low p-code</summary>",
        "",
    ]
    for instruction, operations in instruction_rows:
        lines.append(f"### `{address_text(instruction.getAddress())}` `{instruction}`")
        lines.append("")
        lines.append(code_fence("\n".join(operations), "text"))
        lines.append("")
    lines.extend(["</details>", ""])
    return lines, len(instruction_rows), operation_count


def decompile_function(decompiler: object, function: object, task_monitor: object) -> str:
    """Return one Ghidra C decompilation or a visible per-function diagnostic.

    @param decompiler Open DecompInterface associated with the analyzed program.
    @param function Function to decompile after analysis completes.
    @param task_monitor Ghidra monitor shared with the decompiler operation.
    @return Decompiled C source, or an explicit failure status for the report.
    """
    result = decompiler.decompileFunction(function, DECOMPILER_TIMEOUT_SECONDS, task_monitor)
    if result is None:
        return f"<decompiler returned no result: {decompiler.getLastMessage()}>"
    if not result.decompileCompleted():
        return f"<decompilation failed: {result.getErrorMessage()}>"
    decompiled = result.getDecompiledFunction()
    if decompiled is None:
        return f"<decompiler produced no C source: {decompiler.getLastMessage()}>"
    return str(decompiled.getC())


def render_function_report(
    program: object,
    function: object,
    decompiler: object,
    exported_addresses: set[int],
    relationships: dict[str, object],
) -> str:
    """Assemble one complete Markdown artifact for a local function.

    @param program Analyzed Ghidra program containing the function body.
    @param function Function to render, identified by its entry point.
    @param decompiler Open Ghidra decompiler for this program.
    @param exported_addresses Entry offsets whose reports are written by this run.
    @param relationships Cached local caller/callee sets for this function.
    @return UTF-8-ready Markdown report with metadata, low p-code, and C output.
    """
    from ghidra.util.task import TaskMonitor

    lines = [
        f"# Function `{markdown_cell(function.getName())}` at `{address_text(function.getEntryPoint())}`",
        "",
    ]
    lines.extend(render_function_information(function))
    lines.extend(render_function_call_relationships(exported_addresses, relationships))
    pcode_lines, _, _ = render_low_pcode(program, function)
    lines.extend(pcode_lines)
    lines.extend(["## Decompiled C", "", code_fence(decompile_function(decompiler, function, TaskMonitor.DUMMY), "c"), ""])
    return "\n".join(lines)


def file_sha256(path: Path) -> str:
    """Compute the input executable's SHA-256 using bounded-memory chunks.

    @param path Existing executable to identify in the global summary.
    @return Lowercase 64-character SHA-256 digest.
    """
    digest = hashlib.sha256()
    with path.open("rb") as executable:
        for chunk in iter(lambda: executable.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def ghidra_properties() -> dict[str, str]:
    """Read public Ghidra version metadata without recording install paths.

    @return Selected key/value properties, or an empty mapping when the install
        metadata is absent or unreadable.
    """
    install_dir = os.environ.get("GHIDRA_INSTALL_DIR")
    if not install_dir:
        return {}
    properties_path = Path(install_dir) / "Ghidra" / "application.properties"
    if not properties_path.is_file():
        return {}
    selected = {}
    for line in properties_path.read_text(encoding="utf-8", errors="replace").splitlines():
        if not line or line.startswith(("#", "!")) or "=" not in line:
            continue
        key, value = line.split("=", 1)
        if key in {"application.version", "application.release.name", "application.build.date", "application.revision.ghidra"}:
            selected[key] = value.strip()
    return selected


def format_analyzers(
    enabled: list[str],
    missing: list[str],
    parameters: dict[str, list[tuple[str, str, str]]],
    selection_mode: str,
    excluded: list[str],
) -> list[str]:
    """Render enabled analyzer names and all options exposed by this Ghidra build.

    @param enabled Analyzer names confirmed active before analysis.
    @param missing Requested names absent from the current Ghidra install.
    @param parameters Captured option type and value rows per active analyzer.
    @param selection_mode Preset or explicit-list mode selected by the caller.
    @param excluded Exact analyzer names removed from the requested set.
    @return Markdown lines for complete analyzer configuration disclosure.
    """
    lines = [
        "## Analyzer configuration",
        "",
        f"- **Selection:** `{markdown_cell(selection_mode)}`",
        f"- **Enabled analyzers:** `{len(enabled)}`",
        f"- **Excluded by request:** `{len(excluded)}`",
        f"- **Requested but unavailable:** `{len(missing)}`",
        "",
    ]
    lines.extend(["### Excluded by request", ""])
    lines.extend(f"- `{markdown_cell(name)}`" for name in excluded or ["None"])
    lines.append("")
    for analyzer_name in enabled:
        lines.extend([f"### `{markdown_cell(analyzer_name)}`", ""])
        rows = parameters.get(analyzer_name, [])
        if rows:
            lines.extend(["| Parameter | Type | Value |", "| --- | --- | --- |"])
            lines.extend(
                f"| `{markdown_cell(name)}` | `{markdown_cell(option_type)}` | `{markdown_cell(value)}` |"
                for name, option_type, value in rows
            )
        else:
            lines.append("No additional parameters are exposed by this analyzer in the current Ghidra build.")
        lines.append("")
    lines.extend(["### Requested but unavailable", ""])
    lines.extend(f"- `{markdown_cell(name)}`" for name in missing or ["None"])
    lines.append("")
    return lines


def render_summary(
    input_path: Path,
    repo_root: Path,
    program: object,
    before_count: int,
    functions: list[object],
    selected: list[object],
    enabled: list[str],
    missing: list[str],
    parameters: dict[str, list[tuple[str, str, str]]],
    analyzer_selection: str,
    excluded_analyzers: list[str],
    shuffle: bool,
    functions_json: bool,
    function_reports_enabled: bool,
    additional_fid_databases: list[Path],
    timings: dict[str, float],
) -> str:
    """Render the run manifest and index of generated function reports.

    @param input_path Executable imported into the temporary Ghidra project.
    @param repo_root Repository root for stable relative input identification.
    @param program Fully analyzed Ghidra program.
    @param before_count Non-external function count before analyzer execution.
    @param functions All non-external functions discovered after analysis.
    @param selected Address-ordered functions included in this export.
    @param enabled Analyzer names enabled for the analysis pass.
    @param missing Requested analyzer names unavailable in this installation.
    @param parameters Captured analyzer parameter values by analyzer name.
    @param analyzer_selection Normalized selection mode used for this run.
    @param excluded_analyzers Analyzer names explicitly excluded from selection.
    @param shuffle Whether the selected subset was sampled randomly.
    @param functions_json Whether the complete JSON inventory was generated.
    @param function_reports_enabled Whether individual per-function Markdown files were generated.
    @param additional_fid_databases Packed Function ID databases attached only for this process.
    @param timings Measured stage durations in seconds for analysis and export.
    @return Summary Markdown including environment, binary, architecture, and index.
    """
    properties = ghidra_properties()
    language = program.getLanguage()
    compiler_spec = program.getCompilerSpec()
    json_timing = f"{timings['functions_json_seconds']:.2f}" if functions_json else "disabled"
    analysis_pipeline_seconds = (
        timings["program_setup_seconds"]
        + timings["analyzer_configuration_seconds"]
        + timings["auto_analysis_seconds"]
    )
    binary_path = input_path.resolve()
    try:
        relative_input = binary_path.relative_to(repo_root.resolve()).as_posix()
    except ValueError:
        relative_input = binary_path.name
    generated_at = datetime.now(timezone.utc).isoformat(timespec="seconds")
    # These Listing aggregates expose disassembly-only analyzer output that a function inventory cannot represent.
    listing = program.getListing()
    bookmark_count = 0
    aggressive_bookmark_count = 0
    bookmark_iterator = program.getBookmarkManager().getBookmarksIterator()
    while bookmark_iterator.hasNext():
        bookmark = bookmark_iterator.next()
        bookmark_count += 1
        if str(bookmark.getCategory()) == "Aggressive Instruction Finder":
            aggressive_bookmark_count += 1
    lines = [
        "# Ghidra Analyzer Integration Snapshot",
        "",
        "> Generated for backend differential analysis. `--max-functions 0` exports all local functions; `--shuffle` randomizes a limited sample.",
        "",
        "## Run and input",
        "",
        f"- **Generated at (UTC):** `{generated_at}`",
        f"- **Input executable:** `{markdown_cell(relative_input)}`",
        f"- **File size:** `{binary_path.stat().st_size}` bytes",
        f"- **SHA-256:** `{file_sha256(binary_path)}`",
        f"- **Executable format:** `{markdown_cell(program.getExecutableFormat())}`",
        f"- **Ghidra version:** `{properties.get('application.version', '<unknown>')}`",
        f"- **Ghidra release:** `{properties.get('application.release.name', '<unknown>')}`",
        f"- **Ghidra build date:** `{properties.get('application.build.date', '<unknown>')}`",
        f"- **Ghidra revision:** `{properties.get('application.revision.ghidra', '<unknown>')}`",
        "",
        "## Timing (seconds)",
        "",
        "The Ghidra auto-analysis duration is the measured `project.analyze()` call. Report generation includes metadata/call-graph collection, per-function Markdown, and JSON generation when enabled; it excludes writing this summary file. Pipeline timing begins after PyGhidra startup.",
        "",
        f"- **Project creation, executable import, and program setup:** `{timings['program_setup_seconds']:.2f}`",
        f"- **Pre-analysis inventory and analyzer configuration:** `{timings['analyzer_configuration_seconds']:.2f}`",
        f"- **Ghidra automatic analysis (`project.analyze`):** `{timings['auto_analysis_seconds']:.2f}`",
        f"- **Total Ghidra setup, configuration, and automatic analysis:** `{analysis_pipeline_seconds:.2f}`",
        f"- **Function metadata and call-graph collection:** `{timings['function_metadata_seconds']:.2f}`",
        f"- **Per-function Markdown reports:** `{timings['markdown_reports_seconds']:.2f}`",
        f"- **Complete functions.json:** `{json_timing}`",
        f"- **Total report generation (metadata, Markdown, JSON):** `{timings['report_generation_seconds']:.2f}`",
        f"- **Analyzed program database save:** `{timings['program_save_seconds']:.2f}`",
        f"- **Total Ghidra project pipeline through report artifacts (summary write excluded):** `{timings['pipeline_seconds']:.2f}`",
        "",
        "## Architecture",
        "",
        f"- **Processor:** `{markdown_cell(language.getProcessor())}`",
        f"- **Language ID:** `{markdown_cell(program.getLanguageID())}`",
        f"- **Compiler specification:** `{markdown_cell(compiler_spec.getCompilerSpecID())}`",
        f"- **Pointer size:** `{program.getDefaultPointerSize()}` bytes",
        f"- **Byte order:** `{'big-endian' if program.getLanguage().isBigEndian() else 'little-endian'}`",
        f"- **Image base:** `{address_text(program.getImageBase())}`",
        "",
        "## Function counts",
        "",
        f"- **Local functions before analysis:** `{before_count}`",
        f"- **Local functions after analysis:** `{len(functions)}`",
        f"- **Functions selected by sample limit:** `{len(selected)}`",
        f"- **Individual function reports written:** `{len(selected) if function_reports_enabled else 0}`",
        f"- **Functions omitted by sample limit:** `{len(functions) - len(selected)}`",
        f"- **Sample selection:** `{'random subset, displayed by entry address' if shuffle and len(selected) < len(functions) else 'ascending entry address'}`",
        f"- **Complete function JSON:** `{'functions.json' if functions_json else 'disabled'}`",
        "",
        "## Additional analyzer inputs",
        "",
        "These are packed Function ID databases attached for this process; the runner removes the temporary registrations before exit.",
        "",
    ]
    if additional_fid_databases:
        lines.extend(f"- **Function ID database:** `{markdown_cell(path.name)}`" for path in additional_fid_databases)
    else:
        lines.append("- No additional Function ID databases were attached.")
    lines.append("")
    lines.extend(
        [
            "## Listing artifacts",
            "",
            f"- **Listing instruction count:** `{listing.getNumInstructions()}`",
            f"- **Listing defined-data count:** `{listing.getNumDefinedData()}`",
            f"- **Total bookmark count:** `{bookmark_count}`",
            f"- **Aggressive Instruction Finder bookmark count:** `{aggressive_bookmark_count}`",
            "",
        ]
    )
    if function_reports_enabled:
        lines.extend(["## Exported functions", "", "| Entry address | Name | Report |", "| --- | --- | --- |"])
        for function in selected:
            address = address_value(function.getEntryPoint())
            filename = f"FUN_{address:X}.md"
            lines.append(
                f"| `{address_text(function.getEntryPoint())}` | `{markdown_cell(function.getName())}` | [{filename}]({filename}) |"
            )
        lines.extend(
            [
                "",
                "## Complete local function inventory",
                "",
                "| Entry address | Name | Body ranges | Individual report |",
                "| --- | --- | --- | --- |",
            ]
        )
        selected_addresses = {address_value(function.getEntryPoint()) for function in selected}
        for function in functions:
            address = address_value(function.getEntryPoint())
            ranges = ", ".join(
                f"{address_text(start)}-{address_text(end)}" for start, end in body_ranges(function)
            ) or "<empty body>"
            report_name = f"FUN_{address:X}.md"
            report_status = f"[{report_name}]({report_name})" if address in selected_addresses else "not exported in this sample"
            lines.append(
                f"| `{address_text(function.getEntryPoint())}` | `{markdown_cell(function.getName())}` | `{ranges}` | {report_status} |"
            )
        lines.extend(
            [
                "",
                "## Sample link coverage",
                "",
                "Call-relationship links to local functions omitted by the sample limit keep their expected `FUN_<address>.md` target and are marked as not exported in this sample.",
                "",
            ]
        )
    else:
        lines.extend(
            [
                "## Function report export",
                "",
                "Individual per-function Markdown output was skipped for this inventory run. The complete `functions.json` file is the function oracle; per-function differential reports are generated by the native analyzer CLI.",
                "",
            ]
        )
    lines.extend(format_analyzers(enabled, missing, parameters, analyzer_selection, excluded_analyzers))
    return "\n".join(lines)


def parse_arguments() -> argparse.Namespace:
    """Parse executable, report destinations, and function or listing probe controls.

    @return Parsed input path, report destinations, and analyzer or listing inspection settings.
    @raises SystemExit when an option is malformed or conflicts with another.
    """
    script_dir = Path(__file__).resolve().parent
    repo_root = script_dir.parents[2]
    default_input = repo_root / "services" / "analyzers" / "tests" / "data" / "test_analyzers_integration.exe"
    # Response files keep long headless invocations intact through the shared
    # Windows wrapper, whose batch argument forwarding has a nine-slot limit.
    parser = argparse.ArgumentParser(description=__doc__, fromfile_prefix_chars="@")
    parser.add_argument("--input", type=Path, default=default_input, help="Executable to import; defaults to the all-analyzers integration binary.")
    parser.add_argument(
        "--analyzers",
        default="default",
        help="Analyzer preset: default, all, or comma-separated exact Ghidra analyzer names (default: default).",
    )
    parser.add_argument(
        "--exclude-analyzers",
        type=lambda value: analyzer_name_list(value, "--exclude-analyzers"),
        default=[],
        metavar="NAMES",
        help="Comma-separated analyzer names to exclude from the selected preset or explicit list.",
    )
    parser.add_argument(
        "--fid-database",
        type=Path,
        action="append",
        default=[],
        metavar="PATH",
        help="Temporarily attach a packed .fidb database to Ghidra's Function ID service; may be repeated.",
    )
    parser.add_argument(
        "--create-thunks-early",
        action=argparse.BooleanOptionalAction,
        default=None,
        help="Override Subroutine References' nested early-thunk pass setting; omit to keep the Ghidra default.",
    )
    output_group = parser.add_mutually_exclusive_group()
    output_group.add_argument("--report-name", help="Name under data/report/ for generated artifacts (default: analyzers_integration).")
    output_group.add_argument("--output-dir", type=Path, help="Write artifacts to this explicit directory instead of data/report/{name}.")
    parser.add_argument(
        "--max-functions",
        type=int,
        default=DEFAULT_SAMPLE_LIMIT,
        help="Export this many local functions; use 0 to export all (default: 10).",
    )
    parser.add_argument(
        "--shuffle",
        action="store_true",
        help="Randomly choose the limited function sample instead of taking the lowest entry addresses.",
    )
    parser.add_argument(
        "--functions-json",
        action=argparse.BooleanOptionalAction,
        default=True,
        help="Generate functions.json with compact metadata for every local function (default: enabled).",
    )
    parser.add_argument(
        "--strings-json",
        type=Path,
        help="Export Ghidra's before/after defined-string counts and address ranges to this JSON file.",
    )
    parser.add_argument(
        "--bookmarks-json",
        type=Path,
        help="Export all post-analysis bookmark categories and addresses to this JSON file.",
    )
    parser.add_argument(
        "--entity-counts-json",
        type=Path,
        help="Export before/after counts and breakdowns for references, defined data, symbols, stack variables, and other Listing entities.",
    )
    parser.add_argument(
        "--instruction-addresses-json",
        type=Path,
        help="Export every final Listing instruction start and length for exact native/Ghidra inventory comparison.",
    )
    parser.add_argument(
        "--stack-variables-json",
        type=Path,
        help="Export final per-function stack-variable rows for exact native/Ghidra inventory comparison.",
    )
    parser.add_argument(
        "--stack-references-json",
        type=Path,
        help="Export final per-instruction Ghidra Stack references for focused analyzer differential analysis.",
    )
    parser.add_argument(
        "--analysis-only",
        action="store_true",
        help="Import and analyze the executable, then exit without creating reports or JSON.",
    )
    parser.add_argument(
        "--inspect-function-address",
        help="Print the final exact-entry, thunk, and body state for one address after analysis; useful with --analysis-only.",
    )
    parser.add_argument(
        "--inspect-imported-function-address",
        help="Inspect one exact function entry immediately after import and exit before configuring or running analyzers.",
    )
    parser.add_argument(
        "--pseudo-subroutine-addresses",
        type=listing_probe_addresses,
        metavar="ADDRESSES",
        help="Probe comma-separated addresses with Ghidra PseudoDisassembler.isValidSubroutine immediately after import.",
    )
    parser.add_argument(
        "--listing-probe-addresses",
        type=listing_probe_addresses,
        nargs="+",
        help="One or more addresses (comma grouping also accepted) whose Listing, reference, memory, function, and pseudo-flow evidence should be exported after analysis.",
    )
    parser.add_argument(
        "--listing-probes-json",
        type=Path,
        help="Write --listing-probe-addresses evidence to this JSON file; without it, print the evidence to stdout.",
    )
    parser.add_argument(
        "--shared-return-trace-owner",
        help="Enable the installed Shared Return Calls runtime trace for one owning function entry.",
    )
    parser.add_argument(
        "--shared-return-trace-source",
        help="Enable the installed Shared Return Calls runtime trace for one jump source address.",
    )
    parser.add_argument(
        "--shared-return-trace-target",
        help="Enable the installed Shared Return Calls runtime trace for one destination address.",
    )
    parser.add_argument(
        "--skip-function-reports",
        action="store_true",
        help="Skip per-function Markdown and decompilation while still writing the complete functions.json inventory.",
    )
    parser.add_argument(
        "--differential-trace",
        type=Path,
        help="Write Java analyzer lifecycle, function mutation, and filtered decision events as JSONL.",
    )
    parser.add_argument(
        "--differential-address-filter",
        type=Path,
        help="functions.json whose entries filter noisy function-start and call-target decision events.",
    )
    arguments = parser.parse_args()
    if arguments.listing_probe_addresses is not None:
        arguments.listing_probe_addresses = [
            address
            for address_group in arguments.listing_probe_addresses
            for address in address_group
        ]
    if arguments.listing_probes_json is not None and arguments.listing_probe_addresses is None:
        parser.error("--listing-probes-json requires --listing-probe-addresses")
    if arguments.analysis_only and arguments.entity_counts_json is not None:
        parser.error("--entity-counts-json cannot be used with --analysis-only")
    if arguments.analysis_only and arguments.instruction_addresses_json is not None:
        parser.error("--instruction-addresses-json cannot be used with --analysis-only")
    if arguments.analysis_only and arguments.stack_variables_json is not None:
        parser.error("--stack-variables-json cannot be used with --analysis-only")
    if arguments.analysis_only and arguments.stack_references_json is not None:
        parser.error("--stack-references-json cannot be used with --analysis-only")
    return arguments


def main() -> int:
    """Import the executable, run analysis, and optionally write reports or address-scoped diagnostics.

    @return Zero after completing analysis and any requested exports; non-zero
        for invalid input or a failed Ghidra project/decompiler lifecycle.
    """
    arguments = parse_arguments()
    input_path = arguments.input.resolve()
    script_dir = Path(__file__).resolve().parent
    repo_root = Path(__file__).resolve().parents[3]
    report_name = arguments.report_name or "analyzers_integration"
    if arguments.max_functions < 0:
        print("--max-functions must be zero (all functions) or a positive count", file=sys.stderr)
        return 2
    if arguments.inspect_function_address is not None or arguments.inspect_imported_function_address is not None:
        try:
            for probe_value in (arguments.inspect_function_address, arguments.inspect_imported_function_address):
                if probe_value is None:
                    continue
                probe_offset = (
                    int(probe_value, 0) if probe_value.lower().startswith("0x") else int(probe_value, 16)
                )
                if probe_offset < 0:
                    raise ValueError("address must be nonnegative")
        except ValueError:
            print("function inspection addresses must be nonnegative hexadecimal values", file=sys.stderr)
            return 2
    # The report name contributes exactly one directory component; reject path
    # syntax and Windows-reserved names before constructing the generated path.
    invalid_report_chars = '<>:"/\\|?*'
    reserved_report_names = {"CON", "PRN", "AUX", "NUL"} | {
        f"{prefix}{index}" for prefix in ("COM", "LPT") for index in range(1, 10)
    }
    if arguments.output_dir is None and (
        not report_name
        or report_name in {".", ".."}
        or any(character in invalid_report_chars or ord(character) < 32 for character in report_name)
        or report_name.endswith((" ", "."))
        or report_name.split(".", 1)[0].upper() in reserved_report_names
    ):
        print("--report-name must be a single valid Windows folder name", file=sys.stderr)
        return 2
    if not input_path.is_file():
        print(f"Input executable does not exist: {input_path}", file=sys.stderr)
        return 2
    if input_path.suffix.lower() != ".exe":
        print(f"Input must be a .exe file: {input_path}", file=sys.stderr)
        return 2
    for fid_database in arguments.fid_database:
        if not fid_database.is_file():
            print(f"Function ID database does not exist: {fid_database}", file=sys.stderr)
            return 2
        if fid_database.suffix.lower() != ".fidb":
            print(f"Function ID database must be a packed .fidb file: {fid_database}", file=sys.stderr)
            return 2
    output_dir = (
        arguments.output_dir.resolve()
        if arguments.output_dir is not None
        else script_dir / "report" / report_name
    )

    import pyghidra

    # Pass the validated installation explicitly. The PyGhidra launcher falls back to its saved
    # "lastrun" location when this is omitted; that can silently select a different Ghidra tree
    # when multiple versions or source worktrees have been used on the same machine.
    ghidra_install_dir = os.environ.get("GHIDRA_INSTALL_DIR")
    if not ghidra_install_dir:
        print("GHIDRA_INSTALL_DIR must point to the selected Ghidra installation.", file=sys.stderr)
        return 2
    selected_install_dir = Path(ghidra_install_dir).resolve()
    os.environ["GHIDRA_INSTALL_DIR"] = str(selected_install_dir)
    launcher = pyghidra.start(install_dir=selected_install_dir)
    print(f"[+] PyGhidra selected installation: {selected_install_dir}")
    if launcher is not None and Path(str(launcher.install_dir)).resolve() != selected_install_dir:
        raise RuntimeError(
            f"PyGhidra selected {launcher.install_dir}, expected {selected_install_dir}"
        )
    shared_return_trace_values = {
        "owner": arguments.shared_return_trace_owner,
        "source": arguments.shared_return_trace_source,
        "target": arguments.shared_return_trace_target,
    }
    if any(value is not None for value in shared_return_trace_values.values()):
        # The optional Java instrumentation reads these properties when its analyzer callbacks begin; keeping the
        # filter address-scoped prevents its detailed candidate logs from flooding ordinary oracle runs.
        from java.lang import System

        for role, value in shared_return_trace_values.items():
            if value is not None:
                System.setProperty(f"recode.sharedreturn.trace.{role}", value)
    differential_telemetry = None
    if arguments.differential_trace is not None:
        from ghidra.app.plugin.core.analysis import AnalyzerTelemetry
        from java.util import ArrayList

        trace_path = arguments.differential_trace.resolve()
        trace_addresses = ArrayList()
        if arguments.differential_address_filter is not None:
            filter_path = arguments.differential_address_filter.resolve()
            if not filter_path.is_file():
                print(f"Differential address filter does not exist: {filter_path}", file=sys.stderr)
                return 2
            try:
                addresses = read_differential_address_filter(filter_path)
            except (OSError, UnicodeError, ValueError) as error:
                print(f"Could not read differential address filter: {error}", file=sys.stderr)
                return 2
            for address in addresses:
                trace_addresses.add(address)
        AnalyzerTelemetry.configureDifferentialTrace(str(trace_path), trace_addresses)
        differential_telemetry = AnalyzerTelemetry
    from ghidra.app.decompiler import DecompInterface
    from ghidra.app.script import GhidraScriptUtil
    from ghidra.base.project import GhidraProject
    from ghidra.util.task import TaskMonitor
    from java.io import File

    started = time.perf_counter()
    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_analysis_oracle_"))
    project = None
    program = None
    decompiler = None
    fid_database_registration = {}
    script_host_acquired = False
    analyzer_jsonl_trace = None
    if not arguments.analysis_only and arguments.inspect_imported_function_address is None and arguments.pseudo_subroutine_addresses is None:
        output_dir.mkdir(parents=True, exist_ok=True)
    try:
        # The resource analyzer can invoke GhidraScript modules. The bundle host
        # reference keeps those modules available in a standalone PyGhidra run.
        GhidraScriptUtil.acquireBundleHostReference()
        script_host_acquired = True
        program_setup_started = time.perf_counter()
        project = GhidraProject.createProject(str(project_parent), "analyzers_integration", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the analyzer integration executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.close(imported)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported analyzer integration executable")
        program_setup_seconds = time.perf_counter() - program_setup_started

        if arguments.inspect_imported_function_address is not None:
            try:
                probe = inspect_function(program, arguments.inspect_imported_function_address)
            except ValueError as error:
                print(str(error), file=sys.stderr)
                return 2
            print("[+] Imported function probe: " + json.dumps(probe, sort_keys=True))
            print(f"[+] Import and program setup: {program_setup_seconds:.2f} seconds")
            print("[+] Imported-program inspection only; analyzers were not configured or run")
            return 0

        if arguments.pseudo_subroutine_addresses is not None:
            from ghidra.app.util import PseudoDisassembler

            pseudo_disassembler = PseudoDisassembler(program)
            symbol_table = program.getSymbolTable()
            execute_set = program.getMemory().getExecuteSet()
            probes = []
            for probe_text in arguments.pseudo_subroutine_addresses:
                probe = inspect_function(program, probe_text)
                address = program.getAddressFactory().getDefaultAddressSpace().getAddress(
                    int(probe_text, 16)
                )
                valid = bool(pseudo_disassembler.isValidSubroutine(address))
                primary_symbol = symbol_table.getPrimarySymbol(address)
                probes.append(
                    {
                        "entry_address": probe["entry_address"],
                        "imported_function_present": probe["present"],
                        "containing_function_entry": probe.get("containing_function_entry"),
                        "executable": bool(execute_set.contains(address)),
                        "is_external_entry_point": bool(symbol_table.isExternalEntryPoint(address)),
                        "primary_symbol_is_external_entry_point": (
                            bool(primary_symbol.isExternalEntryPoint()) if primary_symbol else None
                        ),
                        "primary_symbol_source": str(primary_symbol.getSource()) if primary_symbol else None,
                        "primary_symbol_type": str(primary_symbol.getSymbolType()) if primary_symbol else None,
                        "pseudo_valid_subroutine": valid,
                        "pseudo_valid_instruction_count": int(
                            pseudo_disassembler.getLastCheckValidInstructionCount()
                        ),
                    }
                )
            print("[+] Imported pseudo-subroutine probes: " + json.dumps(probes, sort_keys=True))
            print(f"[+] Import and program setup: {program_setup_seconds:.2f} seconds")
            print("[+] Imported-program inspection only; analyzers were not configured or run")
            return 0

        analyzer_configuration_started = time.perf_counter()
        before_count = len(function_rows(program))
        try:
            enabled, missing, parameters, analyzer_selection, excluded_analyzers = configure_analysis(
                project,
                program,
                arguments.analyzers,
                arguments.exclude_analyzers,
                arguments.create_thunks_early,
            )
        except (argparse.ArgumentTypeError, RuntimeError) as error:
            print(f"Analyzer configuration failed: {error}", file=sys.stderr)
            return 2
        analyzer_configuration_seconds = time.perf_counter() - analyzer_configuration_started
        try:
            fid_database_registration = attach_fid_databases(arguments.fid_database)
        except Exception as error:
            print(f"Function ID database configuration failed: {error}", file=sys.stderr)
            return 2
        if arguments.fid_database:
            print(f"[+] Temporarily attached {len(arguments.fid_database)} Function ID database(s)")

        # Keep the pre-analysis string snapshot so callers can distinguish
        # strings created or changed by the selected analyzers from imported data.
        strings_before = (
            string_inventory_rows(program) if arguments.strings_json is not None else []
        )
        entity_counts_before = (
            collect_entity_counts(program) if arguments.entity_counts_json is not None else None
        )

        # Keep the exact Ghidra auto-analysis call separate from import and
        # export work so the resulting value is comparable with ReCode analysis.
        if os.environ.get("RECODE_ANALYZER_JSONL_TRACE_DIR"):
            # Use the same invocation/detail trace writer as the headless Java integration runner. This is opt-in so
            # ordinary oracle generation does not add per-mutation disk traffic or alter its runtime behavior.
            from ghidra.app.plugin.core.analysis import AnalyzerJsonlTrace

            trace_directory = AnalyzerJsonlTrace.configureFromEnvironment()
            if trace_directory is None:
                raise RuntimeError("Analyzer JSONL tracing was requested but could not be initialized")
            analyzer_jsonl_trace = AnalyzerJsonlTrace
            from java.lang import Class

            trace_class_location = Class.forName(
                "ghidra.app.plugin.core.analysis.AnalyzerJsonlTrace"
            ).getProtectionDomain().getCodeSource().getLocation()
            from java.io import File

            trace_class_path = Path(str(File(trace_class_location.toURI()).getCanonicalPath())).resolve()
            try:
                trace_class_path.relative_to(selected_install_dir)
            except ValueError as error:
                raise RuntimeError(
                    f"Analyzer JSONL tracer loaded outside selected Ghidra installation: {trace_class_path}"
                ) from error
            print(f"[+] Analyzer JSONL tracer loaded from selected installation: {trace_class_path}")
            print(f"[+] Analyzer JSONL trace: {trace_directory}")
        analysis_started = time.perf_counter()
        project.analyze(program)
        auto_analysis_seconds = time.perf_counter() - analysis_started

        if arguments.entity_counts_json is not None:
            # Before/after counts separate PE import state from analyzer output without storing redundant entity rows.
            entity_counts_after = collect_entity_counts(program)
            entity_counts_path = arguments.entity_counts_json.resolve()
            entity_counts_path.parent.mkdir(parents=True, exist_ok=True)
            entity_counts_path.write_text(
                render_entity_counts_json(
                    input_path,
                    enabled,
                    entity_counts_before,
                    entity_counts_after,
                ),
                encoding="utf-8",
                newline="\n",
            )
            print(f"[+] Wrote entity counts {entity_counts_path}")

        if arguments.instruction_addresses_json is not None:
            # Preserve exact Listing membership so global code-count drift can be localized by address.
            instruction_addresses_path = arguments.instruction_addresses_json.resolve()
            instruction_addresses_path.parent.mkdir(parents=True, exist_ok=True)
            instruction_addresses_path.write_text(
                render_instruction_inventory_json(input_path, enabled, program),
                encoding="utf-8",
                newline="\n",
            )
            print(f"[+] Wrote Listing instruction addresses {instruction_addresses_path}")

        if arguments.stack_variables_json is not None:
            # The row-level inventory is opt-in because large programs can have many stack-variable records.
            stack_variables_path = arguments.stack_variables_json.resolve()
            stack_variables_path.parent.mkdir(parents=True, exist_ok=True)
            stack_variables_path.write_text(
                render_stack_variable_inventory_json(input_path, enabled, program),
                encoding="utf-8",
                newline="\n",
            )
            print(f"[+] Wrote stack-variable inventory {stack_variables_path}")

        if arguments.stack_references_json is not None:
            # Stack references localize missing variables to the exact instruction that supplied each stack access.
            stack_references_path = arguments.stack_references_json.resolve()
            stack_references_path.parent.mkdir(parents=True, exist_ok=True)
            stack_references_path.write_text(
                render_stack_reference_inventory_json(input_path, enabled, program),
                encoding="utf-8",
                newline="\n",
            )
            print(f"[+] Wrote stack-reference inventory {stack_references_path}")

        if arguments.bookmarks_json is not None:
            # Bookmark addresses expose analyzer products that the function inventory cannot account for.
            bookmarks_path = arguments.bookmarks_json.resolve()
            bookmarks_path.parent.mkdir(parents=True, exist_ok=True)
            bookmarks_path.write_text(
                render_bookmark_inventory_json(input_path, enabled, program),
                encoding="utf-8",
                newline="\n",
            )
            print(f"[+] Wrote {bookmarks_path}")

        if arguments.strings_json is not None:
            # This optional entity inventory complements functions.json because
            # function parity alone cannot validate string-producing analyzers.
            strings_after = string_inventory_rows(program)
            strings_path = arguments.strings_json.resolve()
            strings_path.parent.mkdir(parents=True, exist_ok=True)
            strings_path.write_text(
                render_string_inventory_json(
                    input_path,
                    enabled,
                    strings_before,
                    strings_after,
                ),
                encoding="utf-8",
                newline="\n",
            )
            before_addresses = {str(row["address"]) for row in strings_before}
            added_count = sum(
                1 for row in strings_after if str(row["address"]) not in before_addresses
            )
            print(
                f"[+] Defined strings: before={len(strings_before)}, after={len(strings_after)}, "
                f"new_addresses={added_count}"
            )
            print(f"[+] Wrote {strings_path}")

        if arguments.inspect_function_address is not None:
            try:
                probe = inspect_function(program, arguments.inspect_function_address)
            except ValueError as error:
                print(str(error), file=sys.stderr)
                return 2
            print("[+] Function probe: " + json.dumps(probe, sort_keys=True))

        if arguments.listing_probe_addresses is not None:
            try:
                probes = [inspect_listing_address(program, value) for value in arguments.listing_probe_addresses]
            except ValueError as error:
                print(str(error), file=sys.stderr)
                return 2
            probe_document = {
                "input": str(input_path),
                "enabled_analyzers": enabled,
                "probes": probes,
            }
            rendered_probes = json.dumps(probe_document, indent=2, sort_keys=True)
            if arguments.listing_probes_json is None:
                # Stdout keeps the option useful in redirected CLI investigations; a JSON file is better for larger probe sets.
                print("[+] Listing probes: " + rendered_probes)
            else:
                probes_path = arguments.listing_probes_json.resolve()
                probes_path.parent.mkdir(parents=True, exist_ok=True)
                probes_path.write_text(rendered_probes + "\n", encoding="utf-8", newline="\n")
                print(f"[+] Wrote {probes_path}")

        if arguments.analysis_only:
            # This mode exercises the same import, analyzer configuration, and
            # Ghidra analysis path while avoiding every report and JSON writer.
            function_count = len(function_rows(program))
            print(f"[+] Ghidra auto-analysis: {auto_analysis_seconds:.2f} seconds")
            print(f"[+] Analyzed {function_count} local functions")
            print("[+] Analysis-only mode; no function reports or JSON written")
            return 0

        function_metadata_started = time.perf_counter()
        functions = function_rows(program)
        # A zero limit requests the full ordered inventory; shuffle applies
        # only when the limit would otherwise omit functions from the reports.
        if arguments.max_functions == 0:
            selected = functions
        elif arguments.shuffle and arguments.max_functions < len(functions):
            # Randomize sample membership, then restore address ordering so
            # generated indexes remain stable and easy to compare.
            selected = sorted(
                random.sample(functions, arguments.max_functions),
                key=lambda function: address_value(function.getEntryPoint()),
            )
        else:
            selected = functions[: arguments.max_functions]
        relationships_by_address = {}
        function_entries = []
        metadata_functions = functions if arguments.functions_json else selected
        for function in metadata_functions:
            address = address_value(function.getEntryPoint())
            relationships = function_call_relationships(function)
            relationships_by_address[address] = relationships
            if arguments.functions_json:
                function_entries.append(function_inventory_entry(program, function, relationships))
        function_metadata_seconds = time.perf_counter() - function_metadata_started
        exported_addresses = {address_value(function.getEntryPoint()) for function in selected}

        markdown_reports_started = time.perf_counter()
        if not arguments.skip_function_reports:
            decompiler = DecompInterface()
            if not decompiler.openProgram(program):
                raise RuntimeError(f"Ghidra decompiler could not open the program: {decompiler.getLastMessage()}")

        expected_names = (
            {f"FUN_{address_value(function.getEntryPoint()):X}.md" for function in selected}
            if not arguments.skip_function_reports
            else set()
        )
        # The output folder is script-owned: discard stale generated files so an inventory-only pass cannot leave
        # reports from an older sample that appear to belong to the current analyzer set.
        for existing in output_dir.iterdir():
            if existing.is_file() and GENERATED_NAME.fullmatch(existing.name) and existing.name not in expected_names:
                existing.unlink()
        inventory_json_path = output_dir / FUNCTIONS_JSON_NAME
        if not arguments.functions_json and inventory_json_path.exists():
            # Do not leave a stale complete inventory after the user disabled
            # JSON generation for the current output folder.
            inventory_json_path.unlink()

        if not arguments.skip_function_reports:
            for function in selected:
                address = address_value(function.getEntryPoint())
                report_path = output_dir / f"FUN_{address:X}.md"
                report_path.write_text(
                    render_function_report(
                        program,
                        function,
                        decompiler,
                        exported_addresses,
                        relationships_by_address[address],
                    ),
                    encoding="utf-8",
                    newline="\n",
                )
                print(f"[+] Wrote {report_path}")
        markdown_reports_seconds = time.perf_counter() - markdown_reports_started

        program_save_started = time.perf_counter()
        project.save(program)
        program_save_seconds = time.perf_counter() - program_save_started
        functions_json_seconds = 0.0
        if arguments.functions_json:
            functions_json_started = time.perf_counter()
            inventory_json_path.write_text(
                render_function_inventory_json(input_path, repo_root, program, function_entries),
                encoding="utf-8",
                newline="\n",
            )
            functions_json_seconds = time.perf_counter() - functions_json_started
            print(f"[+] Wrote {inventory_json_path}")
        report_generation_seconds = (
            function_metadata_seconds + markdown_reports_seconds + functions_json_seconds
        )
        timings = {
            "program_setup_seconds": program_setup_seconds,
            "analyzer_configuration_seconds": analyzer_configuration_seconds,
            "auto_analysis_seconds": auto_analysis_seconds,
            "function_metadata_seconds": function_metadata_seconds,
            "markdown_reports_seconds": markdown_reports_seconds,
            "functions_json_seconds": functions_json_seconds,
            "report_generation_seconds": report_generation_seconds,
            "program_save_seconds": program_save_seconds,
            "pipeline_seconds": time.perf_counter() - started,
        }
        summary_path = output_dir / "SUMMARY.md"
        summary_path.write_text(
            render_summary(
                input_path,
                repo_root,
                program,
                before_count,
                functions,
                selected,
                enabled,
                missing,
                parameters,
                analyzer_selection,
                excluded_analyzers,
                arguments.shuffle,
                arguments.functions_json,
                not arguments.skip_function_reports,
                arguments.fid_database,
                timings,
            ),
            encoding="utf-8",
            newline="\n",
        )
        report_count = len(selected) if not arguments.skip_function_reports else 0
        print(f"[+] Analyzed {len(functions)} local functions; wrote {report_count} per-function reports")
        print(f"[+] Ghidra auto-analysis: {auto_analysis_seconds:.2f} seconds")
        print(f"[+] Report generation: {report_generation_seconds:.2f} seconds")
        print(f"[+] Wrote {summary_path}")
        return 0
    finally:
        # Close the decompiler before the program and project release their
        # shared database handles; then remove only the temporary project.
        if analyzer_jsonl_trace is not None:
            analyzer_jsonl_trace.close()
        restore_fid_databases(fid_database_registration)
        if differential_telemetry is not None:
            differential_telemetry.closeDifferentialTrace()
        if decompiler is not None:
            decompiler.closeProgram()
            decompiler.dispose()
        if project is not None:
            if program is not None:
                project.close(program)
            project.close()
        if script_host_acquired:
            GhidraScriptUtil.releaseBundleHostReference()
        shutil.rmtree(project_parent, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
