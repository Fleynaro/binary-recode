#!/usr/bin/env python3
"""Compare generated C++ functions with matching Ghidra Markdown reports.

The scan opens at most one report/source pair at a time and retains fixed-size score buckets,
the requested lowest-scoring addresses, and a bounded set of published source basenames.
"""

from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import sys
import time
from collections import Counter
from collections.abc import Iterator
from pathlib import Path
from typing import Any


FUNCTION_FILE = re.compile(r"^FUN_([0-9A-Fa-f]+)\.md$", re.IGNORECASE)
TYPE_ALIASES = {
    # Project aliases and Ghidra's common sized scalar names share a canonical width/sign token.
    "void_t": "void",
    "int1": "signed_8",
    "int2": "signed_16",
    "int4": "signed_32",
    "int8": "signed_64",
    "uint1": "unsigned_8",
    "uint2": "unsigned_16",
    "uint4": "unsigned_32",
    "uint8": "unsigned_64",
    "undefined1": "raw_8",
    "undefined2": "raw_16",
    "undefined4": "raw_32",
    "undefined8": "raw_64",
    "byte": "unsigned_8",
    "word": "raw_16",
    "dword": "raw_32",
    "qword": "raw_64",
    "short": "signed_16",
    "ushort": "unsigned_16",
    "int": "signed_32",
    "uint": "unsigned_32",
    "long": "signed_32",
    "ulong": "unsigned_32",
    "longlong": "signed_64",
    "ulonglong": "unsigned_64",
    "int8_t": "signed_8",
    "uint8_t": "unsigned_8",
    "int16_t": "signed_16",
    "uint16_t": "unsigned_16",
    "int32_t": "signed_32",
    "uint32_t": "unsigned_32",
    "int64_t": "signed_64",
    "uint64_t": "unsigned_64",
    # ReCode's sized floating-point aliases are named by their byte width.
    "float4": "float",
    "float8": "double",
}
TOKEN_RE = re.compile(
    r'''(?:u8|u|U|L|LL)?(?:"(?:\\.|[^"\\\r\n])*"|'(?:\\.|[^'\\\r\n])*')'''
    r'''|(?:0[xX][0-9A-Fa-f]+|0[bB][01]+|(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?)(?:[uUlLfF]+)?'''
    r'''|[A-Za-z_]\w*|>>=|<<=|->\*|\.\.\.|->|::|==|!=|<=|>=|&&|\|\||\+\+|--|<<|>>|\+=|-=|\*=|/=|%=|&=|\|=|\^=|[^\s]'''
)
ABI_QUALIFIERS = {"__ptr64", "__unaligned", "__restrict", "__restrict__"}
CONTROL_AND_OPERATOR_TOKENS = {
    "if", "else", "switch", "case", "default", "while", "do", "for", "break", "continue",
    "return", "goto", "throw", "try", "catch", "halt_missing", "halt_baddata", "halt_unimplemented",
    "&&", "||", "!", "==", "!=", "<", ">", "<=", ">=", "+", "-", "*", "/", "%", "&", "|", "^",
    "~", "<<", ">>", "++", "--", "?", ":", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
    "->", ".",
}
STACK_SLOT_RE = re.compile(r"(?i)^(?:local(?:_res)?|[a-z]*StackX?)_?([0-9a-f]+)$")
LOCAL_TEMP_RE = re.compile(
    r"(?i)^(?:[a-z]*var\d+|(?:param|local|local_res|in|out|unaff|extraout|extrain)_[a-z0-9_]+)$"
)


def iter_report_paths(root: Path) -> Iterator[Path]:
    """Yield report paths without building a project-sized file list."""
    for directory, child_directories, filenames in os.walk(root):
        child_directories.sort()
        for filename in filenames:
            if FUNCTION_FILE.match(filename):
                yield Path(directory) / filename


def parse_address(report_path: Path) -> str | None:
    match = FUNCTION_FILE.match(report_path.name)
    return match.group(1).upper() if match else None


def extract_ghidra_function(report_text: str) -> str | None:
    section = re.search(r"(?m)^##\s+Decompiled C\s*$", report_text)
    if section is None:
        return None
    fence = re.search(r"(?ms)^```(?:c|cpp|c\+\+)?\s*\n(.*?)^```\s*$", report_text[section.end() :])
    return fence.group(1) if fence else None


def ghidra_body_extent_mismatch(report_text: str, code: str) -> bool:
    """Detect Ghidra C extending beyond an oracle body with one PUSH instruction."""
    body_count = re.search(r"(?m)^- \*\*Body address count:\*\* `(\d+)`\s*$", report_text)
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if body_count is None or int(body_count.group(1)) > 2 or low_pcode is None:
        return False
    section = low_pcode.group(1)
    instruction_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", section)
    first_instruction = re.search(r"(?m)^### `0x[0-9A-Fa-f]+` `([A-Z][A-Z0-9]*)\b", section)
    if (
        instruction_count is None
        or instruction_count.group(1) != "1"
        or first_instruction is None
        or first_instruction.group(1) != "PUSH"
    ):
        return False
    clean_function = extract_first_function(strip_comments(code))
    opening = clean_function.find("{")
    closing = clean_function.rfind("}")
    if opening < 0 or closing <= opening:
        return False
    # A single PUSH saves a register but cannot account for a conditional call or several C statements. Direct JMP
    # thunks and ordinary one-instruction wrappers are intentionally left to the existing thunk/body logic.
    body = clean_function[opening + 1 : closing]
    statement_count = body.count(";")
    has_control_flow = re.search(r"\b(?:if|for|while|switch)\b", body) is not None
    has_call = re.search(r"\b(?:thunk_)?FUN_[0-9A-Fa-f]+\s*\(", body) is not None
    return statement_count >= 3 or (statement_count >= 2 and (has_control_flow or has_call))


def ghidra_report_status(report_text: str) -> str | None:
    """Classify reports that cannot provide a useful Ghidra-vs-generated comparison."""
    code = extract_ghidra_function(report_text)
    if code is None:
        return "missing_ghidra_code"
    if re.search(
        r"(?i)<decompilation failed\s*:|decompilation failed\b|exception while decompiling|"
        r"low-level error:|forced merge caused intersection|process:\s*timeout",
        code,
    ):
        return "ghidra_decompilation_failed"
    if re.search(
        r"(?i)UNRECOVERED_JUMPTABLE|could not recover\s+(?:the\s+)?jumptable|"
        r"failed to recover\s+(?:the\s+)?jumptable|too many branches.{0,160}treating indirect jump as call",
        code,
    ):
        return "ghidra_unrecovered_control_flow"
    if re.search(r"(?i)WARNING:\s*Ignoring partial resolution of indirect", code):
        return "ghidra_partial_resolution_warning"
    if ghidra_body_extent_mismatch(report_text, code):
        return "ghidra_body_extent_mismatch"
    if re.search(r"(?m)^- \*\*Thunk:\*\* `true`\s*$", report_text):
        return "ghidra_thunk"
    return None


def normalize_linked_local_thunk_aliases(source: str, report_text: str) -> str:
    """Use the linked local function entry name for Ghidra's displayed thunk alias.

    Ghidra may print a local thunk call as ``thunk_FUN_<target>`` while generated code calls the
    thunk's own ``FUN_<entry>`` symbol. Only aliases from the report's local-call links whose
    linked filename and reported entry address agree are normalized; unrelated names are retained.
    """
    called_functions = re.search(
        r"(?ms)^###\s+Functions called\s*\n(.*?)(?=^###\s|\Z)", report_text
    )
    if called_functions is None:
        return source

    linked_function = re.compile(
        r"^\s*-\s+\[FUN_([0-9A-Fa-f]+)\.md\]\([^)]+\).*?`([^`]+)`\s+at\s+`0x([0-9A-Fa-f]+)`\s*$"
    )
    replacements: dict[str, str] = {}
    conflicts: set[str] = set()
    for line in called_functions.group(1).splitlines():
        match = linked_function.match(line)
        if match is None:
            continue
        entry_address, display_name, reported_address = match.groups()
        if entry_address.upper() != reported_address.upper() or not display_name.startswith("thunk_FUN_"):
            continue
        canonical_name = f"FUN_{entry_address.upper()}"
        previous = replacements.setdefault(display_name, canonical_name)
        if previous != canonical_name:
            conflicts.add(display_name)
    for alias in conflicts:
        replacements.pop(alias, None)

    for alias, canonical_name in replacements.items():
        source = re.sub(rf"\b{re.escape(alias)}\b", canonical_name, source)
    return source


def strip_comments(source: str) -> str:
    """Remove C/C++ comments while preserving quoted strings and character literals."""
    result: list[str] = []
    index = 0
    state = "code"
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == '"':
                state = "string"
                result.append(char)
                index += 1
            elif char == "'":
                state = "character"
                result.append(char)
                index += 1
            elif char == "/" and next_char == "/":
                state = "line_comment"
                index += 2
            elif char == "/" and next_char == "*":
                state = "block_comment"
                index += 2
            else:
                result.append(char)
                index += 1
        elif state in {"string", "character"}:
            result.append(char)
            if char == "\\" and index + 1 < len(source):
                result.append(source[index + 1])
                index += 2
            elif char in "\r\n":
                state = "code"
                index += 1
            else:
                if (state == "string" and char == '"') or (state == "character" and char == "'"):
                    state = "code"
                index += 1
        elif state == "line_comment":
            if char == "\n":
                result.append(char)
                state = "code"
            index += 1
        else:
            if char == "*" and next_char == "/":
                state = "code"
                index += 2
            else:
                if char == "\n":
                    result.append(char)
                index += 1
    return "".join(result)


def strip_preprocessor_lines(source: str) -> str:
    output: list[str] = []
    continuing_directive = False
    for line in source.splitlines():
        if continuing_directive:
            continuing_directive = line.rstrip().endswith("\\")
            output.append("")
            continue
        if line.lstrip().startswith("#"):
            continuing_directive = line.rstrip().endswith("\\")
            output.append("")
        else:
            output.append(line)
    return "\n".join(output)


def normalize_this_memory_accesses(source: str, array_stride: int | None = None) -> str:
    """Canonicalize Ghidra class fields and generated raw offsets relative to the same `this` base.

    Ghidra usually models the virtual-table pointer as a separate member and starts its ``*_data`` record at
    object offset 8. ReCode may instead print a byte offset from the object pointer directly. These forms carry the
    same address; the comparator retains that address while hiding the field spelling and cast syntax.
    """

    def object_offset(field_offset: str) -> str:
        return f"0x{int(field_offset, 16) + 8:X}"

    def c_integer_literal(value: str) -> int:
        return int(value, 16) if value.lower().startswith("0x") else int(value, 10)

    if array_stride is not None:
        ghidra_typed_array_field_subaccess = re.compile(
            r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*\(\s*(?:longlong|int8|signed_64)\s*\)\s*&\s*this\s*"
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\.\s*"
            r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)\s*\+\s*"
            r"(?P<addend>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )
        source = ghidra_typed_array_field_subaccess.sub(
            lambda match: (
                f"MEM(this, 0x{c_integer_literal(match.group('index')) * array_stride + 8 + int(match.group('offset'), 16) + c_integer_literal(match.group('addend')):X})"
            ),
            source,
        )
        ghidra_typed_array_vftable_subaccess = re.compile(
            r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*\(\s*(?:longlong|int8|signed_64)\s*\)\s*&\s*this\s*"
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*vftablePtr\s*\+\s*"
            r"(?P<addend>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )
        source = ghidra_typed_array_vftable_subaccess.sub(
            lambda match: (
                f"MEM(this, 0x{c_integer_literal(match.group('index')) * array_stride + c_integer_literal(match.group('addend')):X})"
            ),
            source,
        )
        ghidra_typed_array_vftable = re.compile(
            r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*&\s*\(?\s*this\s*"
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*vftablePtr"
        )
        source = ghidra_typed_array_vftable.sub(
            lambda match: f"MEM(this, 0x{c_integer_literal(match.group('index')) * array_stride:X})",
            source,
        )
        ghidra_typed_array_field = re.compile(
            r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*&\s*\(?\s*this\s*"
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\)?\s*\.\s*"
            r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
        )
        source = ghidra_typed_array_field.sub(
            lambda match: (
                f"MEM(this, 0x{c_integer_literal(match.group('index')) * array_stride + 8 + int(match.group('offset'), 16):X})"
            ),
            source,
        )
        ghidra_array_field = re.compile(
            r"\(?\s*this\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*"
            r"[A-Za-z_]\w*_data\s*\)?\s*\.\s*(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
        )
        source = ghidra_array_field.sub(
            lambda match: (
                f"MEM(this, 0x{c_integer_literal(match.group('index')) * array_stride + 8 + int(match.group('offset'), 16):X})"
            ),
            source,
        )
        source = re.sub(
            r"\bthis\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*vftablePtr\b",
            lambda match: f"MEM(this, 0x{c_integer_literal(match.group('index')) * array_stride:X})",
            source,
        )

    ghidra_typed_field = re.compile(
        r"\*\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\*\s*\)\s*&\s*"
        r"\(\s*this\s*->\s*[A-Za-z_]\w*_data\s*\)\s*\.\s*"
        r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    source = ghidra_typed_field.sub(
        lambda match: f"MEM(this, {object_offset(match.group('offset'))})", source
    )

    ghidra_field = re.compile(
        r"\(\s*this\s*->\s*[A-Za-z_]\w*_data\s*\)\s*\.\s*"
        r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    source = ghidra_field.sub(lambda match: f"MEM(this, {object_offset(match.group('offset'))})", source)

    generated_raw_access = re.compile(
        r"\*\s*\(\s*[A-Za-z_]\w*\s*(?:\*\s*)+\)\s*\(\s*"
        r"\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
    )
    source = generated_raw_access.sub(
        lambda match: f"MEM(this, {match.group('offset')})", source
    )

    ghidra_field_subaccess = re.compile(
        r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*"
        r"\(\s*(?:longlong|int8|signed_64)\s*\)\s*&\s*MEM\s*\(\s*this\s*,\s*"
        r"(?P<base>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
    )

    def normalize_field_subaccess(match: re.Match[str]) -> str:
        base = int(match.group("base"), 0)
        offset = int(match.group("offset"), 0)
        return f"MEM(this, 0x{base + offset:X})"

    source = ghidra_field_subaccess.sub(normalize_field_subaccess, source)

    source = re.sub(r"\bthis\s*->\s*vftablePtr\b", "MEM(this, 0)", source)
    generated_vftable_write = re.compile(
        r"\*\s*\(\s*(?:undefined8|int8|uint8|ulonglong|longlong)\s*\*\s*\)\s*this\b"
    )
    source = generated_vftable_write.sub("MEM(this, 0)", source)
    source = re.sub(
        r"\b(?:LAB_|code_r0x0*)([0-9A-Fa-f]+)\b",
        lambda match: f"LABEL_{match.group(1).upper()}",
        source,
        flags=re.IGNORECASE,
    )
    return source


def infer_this_array_stride(ghidra_source: str, generated_source: str) -> int | None:
    """Infer an array-of-objects stride only when Ghidra offsets strongly match generated raw accesses."""
    def c_integer_literal(value: str) -> int:
        return int(value, 16) if value.lower().startswith("0x") else int(value, 10)

    index_pattern = r"0[xX][0-9A-Fa-f]+|[0-9]+"
    data_field_pattern = re.compile(
        rf"\bthis\s*\[\s*(?P<index>{index_pattern})\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\.\s*"
        r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    data_subaccess_pattern = re.compile(
        rf"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*\(\s*(?:longlong|int8|signed_64)\s*\)\s*&\s*this\s*"
        rf"\[\s*(?P<index>{index_pattern})\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\.\s*"
        r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)\s*\+\s*"
        rf"(?P<addend>{index_pattern})\s*\)"
    )
    data_subaccesses = [
        (
            match.start(),
            match.end(),
            c_integer_literal(match.group("index")),
            8 + int(match.group("offset"), 16) + c_integer_literal(match.group("addend")),
        )
        for match in data_subaccess_pattern.finditer(ghidra_source)
    ]
    array_data_fields = [
        (c_integer_literal(match.group("index")), 8 + int(match.group("offset"), 16))
        for match in data_field_pattern.finditer(ghidra_source)
        if not any(start <= match.start() < end for start, end, _, _ in data_subaccesses)
    ]
    array_data_fields.extend((index, offset) for _, _, index, offset in data_subaccesses)

    vftable_pattern = re.compile(rf"\bthis\s*\[\s*(?P<index>{index_pattern})\s*\]\s*\.\s*vftablePtr\b")
    vftable_subaccess_pattern = re.compile(
        rf"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*\(\s*(?:longlong|int8|signed_64)\s*\)\s*&\s*this\s*"
        rf"\[\s*(?P<index>{index_pattern})\s*\]\s*\.\s*vftablePtr\s*\+\s*"
        rf"(?P<addend>{index_pattern})\s*\)"
    )
    vftable_subaccesses = [
        (match.start(), match.end(), c_integer_literal(match.group("index")), c_integer_literal(match.group("addend")))
        for match in vftable_subaccess_pattern.finditer(ghidra_source)
    ]
    array_vftable_fields = [
        (c_integer_literal(match.group("index")), 0)
        for match in vftable_pattern.finditer(ghidra_source)
        if not any(start <= match.start() < end for start, end, _, _ in vftable_subaccesses)
    ]
    array_vftable_fields.extend((index, offset) for _, _, index, offset in vftable_subaccesses)

    array_data_fields.extend(
        (c_integer_literal(index), 8)
        for index in re.findall(
            rf"\bthis\s*\[\s*({index_pattern})\s*\]\s*\.\s*[A-Za-z_]\w*_data\b"
            r"(?!\s*\.\s*(?:field|offset)_0x)",
            ghidra_source,
        )
    )
    fields = array_data_fields + array_vftable_fields
    if len(fields) < 8 or len({index for index, _ in fields}) < 2:
        return None

    generated = normalize_this_memory_accesses(strip_preprocessor_lines(strip_comments(generated_source)))
    generated_offsets = {
        int(offset, 0)
        for offset in re.findall(r"\bMEM\s*\(\s*this\s*,\s*(0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)", generated)
    }
    generated_offsets.update(
        c_integer_literal(offset)
        for offset in re.findall(
            rf"\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*({index_pattern})",
            generated,
        )
    )
    if not generated_offsets:
        return None

    maximum_index = max(index for index, _ in fields)
    if maximum_index < 2:
        return None
    upper_bound = min(0x4000, max(generated_offsets) // maximum_index + 0x100)
    candidates: list[tuple[float, int]] = []
    for stride in range(0x20, upper_bound + 1, 8):
        matches = sum(index * stride + member_offset in generated_offsets for index, member_offset in fields)
        candidates.append((matches / len(fields), stride))
    candidates.sort(reverse=True)
    if len(candidates) < 2:
        return None
    best_score, best_stride = candidates[0]
    second_score = candidates[1][0]
    if best_score < 0.75 or best_score - second_score < 0.08:
        return None
    return best_stride


def parameter_object_array_fields(source: str, parameter: str) -> list[tuple[int, int]]:
    """Collect Ghidra object-array member offsets, including the non-array element at index zero."""
    root = re.escape(parameter)
    fields = [
        (int(index), 8 + int(offset, 16))
        for index, offset in re.findall(
            rf"\b{root}\s*\[\s*([0-9]+)\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\.\s*"
            rf"(?:field|offset)_0x([0-9A-Fa-f]+)",
            source,
        )
    ]
    fields.extend(
        (0, 8 + int(offset, 16))
        for offset in re.findall(
            rf"\b{root}\s*->\s*[A-Za-z_]\w*_data\s*\.\s*(?:field|offset)_0x([0-9A-Fa-f]+)",
            source,
        )
    )
    fields.extend(
        (0, 8 + int(offset, 16))
        for offset in re.findall(
            rf"\(\s*{root}\s*->\s*[A-Za-z_]\w*_data\s*\)\s*\.\s*"
            rf"(?:field|offset)_0x([0-9A-Fa-f]+)",
            source,
        )
    )
    fields.extend(
        (int(index), 8)
        for index in re.findall(
            rf"\b{root}\s*\[\s*([0-9]+)\s*\]\s*\.\s*[A-Za-z_]\w*_data\b(?!\s*\)?\s*\.)",
            source,
        )
    )
    fields.extend(
        (0, 8)
        for _ in re.findall(rf"\b{root}\s*->\s*[A-Za-z_]\w*_data\b(?!\s*\)?\s*\.)", source)
    )
    return fields


def generated_parameter_pointer_offsets(source: str, parameter: str) -> set[int]:
    """Collect raw byte offsets used in generated pointer arithmetic for one parameter."""
    root = re.escape(parameter)
    generated_function = extract_first_function(source)
    generated_clean = strip_comments(strip_preprocessor_lines(generated_function))
    return {
        int(offset, 0)
        for offset in re.findall(
            rf"\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*{root}\s*\+\s*"
            r"(0[xX][0-9A-Fa-f]+|[0-9]+)",
            generated_clean,
        )
    }


def parameter_object_array_field_offsets(source: str, parameter: str, stride: int) -> set[int]:
    return {index * stride + member_offset for index, member_offset in parameter_object_array_fields(source, parameter)}


def infer_parameter_object_array_strides(ghidra_source: str, generated_source: str) -> dict[str, int]:
    """Infer typed class-array parameter strides when several fields match raw generated offsets."""
    ghidra_function = extract_first_function(ghidra_source)
    generated_function = extract_first_function(generated_source)
    ghidra_signature = ghidra_function.split("{", 1)[0]
    generated_signature = generated_function.split("{", 1)[0]
    generated_parameters = set(parameter_names(generated_signature))
    inferred: dict[str, int] = {}

    for parameter in parameter_names(ghidra_signature):
        if parameter not in generated_parameters:
            continue
        fields = parameter_object_array_fields(ghidra_function, parameter)
        if len(fields) < 8 or len({index for index, _ in fields}) < 2:
            continue
        maximum_index = max(index for index, _ in fields)
        if maximum_index == 0:
            continue

        generated_offsets = generated_parameter_pointer_offsets(generated_function, parameter)
        if not generated_offsets:
            continue

        upper_bound = min(0x4000, max(generated_offsets) // maximum_index + 0x100)
        candidates = [
            (
                sum(index * stride + member_offset in generated_offsets for index, member_offset in fields)
                / len(fields),
                stride,
            )
            for stride in range(0x20, upper_bound + 1, 8)
        ]
        candidates.sort(reverse=True)
        if len(candidates) < 2:
            continue
        best_score, best_stride = candidates[0]
        if best_score >= 0.75 and best_score - candidates[1][0] >= 0.08:
            inferred[parameter] = best_stride
    return inferred


def normalize_parameter_object_array_accesses(
    source: str, parameter: str, stride: int, confirmed_offsets: set[int] | None = None
) -> str:
    """Match typed Ghidra class-array fields to the same byte offsets emitted from pointer arithmetic."""
    root = re.escape(parameter)

    def member_offset(index: str, offset: str) -> int:
        return int(index) * stride + 8 + int(offset, 16)

    def memory(index: str, offset: str, original: str) -> str:
        absolute_offset = member_offset(index, offset)
        if confirmed_offsets is not None and absolute_offset not in confirmed_offsets:
            return original
        return f"MEM({parameter}, 0x{absolute_offset:X})"

    ghidra_typed_array_field = re.compile(
        rf"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*&\s*\(?\s*{root}\s*"
        r"\[\s*(?P<index>[0-9]+)\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\)?\s*\.\s*"
        r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    source = ghidra_typed_array_field.sub(
        lambda match: memory(match.group("index"), match.group("offset"), match.group(0)), source
    )
    ghidra_typed_array_address = re.compile(
        rf"&\s*\(?\s*{root}\s*\[\s*(?P<index>[0-9]+)\s*\]\s*\.\s*"
        r"[A-Za-z_]\w*_data\s*\)?\s*\.\s*(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    source = ghidra_typed_array_address.sub(
        lambda match: memory(match.group("index"), match.group("offset"), match.group(0)), source
    )

    ghidra_typed_arrow_field = re.compile(
        rf"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*&\s*\(?\s*{root}\s*->\s*"
        r"[A-Za-z_]\w*_data\s*\)?\s*\.\s*(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    source = ghidra_typed_arrow_field.sub(
        lambda match: (
            f"MEM({parameter}, 0x{8 + int(match.group('offset'), 16):X})"
            if confirmed_offsets is None or 8 + int(match.group("offset"), 16) in confirmed_offsets
            else match.group(0)
        ),
        source,
    )
    ghidra_typed_arrow_address = re.compile(
        rf"&\s*\(?\s*{root}\s*->\s*[A-Za-z_]\w*_data\s*\)?\s*\.\s*"
        r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    source = ghidra_typed_arrow_address.sub(
        lambda match: (
            f"MEM({parameter}, 0x{8 + int(match.group('offset'), 16):X})"
            if confirmed_offsets is None or 8 + int(match.group("offset"), 16) in confirmed_offsets
            else match.group(0)
        ),
        source,
    )
    ghidra_typed_arrow_base = re.compile(
        rf"&\s*{root}\s*->\s*[A-Za-z_]\w*_data\b"
    )
    source = ghidra_typed_arrow_base.sub(
        f"MEM({parameter}, 0x8)" if confirmed_offsets is None or 8 in confirmed_offsets else r"\g<0>", source
    )

    def normalize_generated_offset(match: re.Match[str]) -> str:
        absolute_offset = int(match.group("offset"), 0)
        if confirmed_offsets is not None and absolute_offset not in confirmed_offsets:
            return match.group(0)
        return f"MEM({parameter}, 0x{absolute_offset:X})"

    generated_typed_dereference = re.compile(
        rf"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*\(\s*"
        rf"(?:int8|longlong|signed_64|int64_t)\s*\)\s*{root}\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
    )
    source = generated_typed_dereference.sub(normalize_generated_offset, source)
    generated_pointer_offset = re.compile(
        rf"\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*{root}\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)"
    )
    source = generated_pointer_offset.sub(normalize_generated_offset, source)
    return source


def extract_first_function(source: str) -> str:
    """Keep a single generated function definition and discard file-level boilerplate."""
    opening = source.find("{")
    if opening < 0:
        return source
    depth = 0
    state = "code"
    index = opening
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == '"':
                state = "string"
            elif char == "'":
                state = "character"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[: index + 1]
        else:
            if char == "\\":
                index += 1
            elif (state == "string" and char == '"') or (state == "character" and char == "'"):
                state = "code"
        index += 1
    return source


def normalize_integer(token: str) -> str:
    match = re.match(r"^(0[xX][0-9A-Fa-f]+|0[bB][01]+|[0-9]+)(?:[uUlLfF]+)?$", token)
    if match is None:
        return token
    value = match.group(1)
    try:
        return f"INT:{int(value, 0)}"
    except ValueError:
        return token


def function_parameter_bounds(prefix: str) -> tuple[int, int] | None:
    """Locate the outermost function parameter list, including nested pointer declarators."""
    close_paren = len(prefix.rstrip()) - 1
    if close_paren < 0 or prefix[close_paren] != ")":
        return None
    depth = 0
    for index in range(close_paren, -1, -1):
        if prefix[index] == ")":
            depth += 1
        elif prefix[index] == "(":
            depth -= 1
            if depth == 0:
                return index, close_paren
    return None


def parameter_names(prefix: str) -> list[str]:
    """Find simple parameter declarator names so harmless naming differences do not dominate scores."""
    bounds = function_parameter_bounds(prefix)
    if bounds is None:
        return []
    open_paren, close_paren = bounds
    parameters = prefix[open_paren + 1 : close_paren]
    chunks: list[str] = []
    start = 0
    nesting = 0
    for index, char in enumerate(parameters):
        if char in "(<[":
            nesting += 1
        elif char in ")>]":
            nesting = max(0, nesting - 1)
        elif char == "," and nesting == 0:
            chunks.append(parameters[start:index])
            start = index + 1
    chunks.append(parameters[start:])
    names: list[str] = []
    for chunk in chunks:
        tokens = TOKEN_RE.findall(chunk)
        identifiers = [token for token in tokens if re.fullmatch(r"[A-Za-z_]\w*", token)]
        if not identifiers or identifiers == ["void"]:
            continue
        # In a simple C declarator the final identifier is the parameter name; type-only arguments are unnamed.
        candidate = identifiers[-1]
        if candidate in {"const", "volatile", "signed", "unsigned", "struct", "class", "enum"}:
            continue
        pointer_or_reference = any(token in {"*", "&", "&&"} for token in tokens)
        if len(identifiers) > 1 or pointer_or_reference or candidate.lower().startswith(("param_", "arg_")):
            names.append(candidate)
    return names


def parameter_chunks(prefix: str) -> list[str]:
    """Split a simple function parameter list while respecting nested declarators."""
    bounds = function_parameter_bounds(prefix)
    if bounds is None:
        return []
    open_paren, close_paren = bounds
    parameters = prefix[open_paren + 1 : close_paren]
    chunks: list[str] = []
    start = 0
    nesting = 0
    for index, char in enumerate(parameters):
        if char in "(<[":
            nesting += 1
        elif char in ")>]":
            nesting = max(0, nesting - 1)
        elif char == "," and nesting == 0:
            chunks.append(parameters[start:index].strip())
            start = index + 1
    chunks.append(parameters[start:].strip())
    return chunks


def pointer_parameter_element_widths(source: str) -> dict[str, int]:
    """Return byte widths only for simple pointer parameters with known scalar element types."""
    signature = source[: source.find("{")] if "{" in source else source
    widths = {
        "undefined1": 1,
        "int1": 1,
        "uint1": 1,
        "byte": 1,
        "char": 1,
        "uchar": 1,
        "undefined2": 2,
        "int2": 2,
        "uint2": 2,
        "short": 2,
        "ushort": 2,
        "undefined4": 4,
        "int4": 4,
        "uint4": 4,
        "int": 4,
        "uint": 4,
        "float": 4,
        "float4": 4,
        "undefined8": 8,
        "int8": 8,
        "uint8": 8,
        "longlong": 8,
        "ulonglong": 8,
        "int64_t": 8,
        "uint64_t": 8,
        "__int64": 8,
        "unsigned__int64": 8,
        "double": 8,
        "float8": 8,
    }
    result: dict[str, int] = {}
    for chunk in parameter_chunks(signature):
        names = parameter_names("(" + chunk + ")")
        if len(names) != 1:
            continue
        name = names[0]
        name_match = re.search(rf"\b{re.escape(name)}\b", chunk)
        if name_match is None or chunk[name_match.end() :].strip():
            continue
        declaration = chunk[: name_match.start()].strip()
        if "(" in declaration or "[" in declaration:
            continue
        pointer_stars = re.search(r"(?:\*\s*)+$", declaration)
        if pointer_stars is None:
            continue
        base_type = declaration[: pointer_stars.start()].strip()
        type_names = re.findall(r"[A-Za-z_]\w*", base_type)
        if not type_names:
            continue
        width = widths.get(type_names[-1].lower())
        if width is not None:
            result[name] = width
    return result


def normalize_pointer_parameter_array_accesses(source: str) -> str:
    """Rewrite constant indexes on known scalar pointers as equivalent byte-offset memory accesses."""
    opening = source.find("{")
    if opening < 0:
        return source
    prefix = source[: opening + 1]
    body = source[opening + 1 :]
    for parameter, element_width in pointer_parameter_element_widths(source).items():
        access = re.compile(
            rf"\b{re.escape(parameter)}\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
        )

        def replace(match: re.Match[str]) -> str:
            index_text = match.group("index")
            index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
            return f"MEM({parameter}, 0x{index * element_width:X})"

        body = access.sub(replace, body)
        dereference = re.compile(rf"(?<![\w*])\*\s*{re.escape(parameter)}\b(?!\s*\[)")
        body = dereference.sub(f"MEM({parameter}, 0x0)", body)
    return prefix + body


def scalar_pointer_element_width(parameter: str) -> int | None:
    """Return the pointee width for a plain scalar pointer parameter declarator."""
    declaration = parameter.strip()
    match = re.fullmatch(r"(?P<base>(?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)\s*\*\s*[A-Za-z_]\w*", declaration)
    if match is None:
        return None
    names = re.findall(r"[A-Za-z_]\w*", match.group("base"))
    if not names:
        return None
    base = names[-1].lower()
    if base in {"float", "int", "uint", "long", "ulong", "int4", "uint4", "undefined4", "dword"}:
        return 4
    return None


def scalar_pointer_element_is_float(parameter: str) -> bool:
    """Return whether a plain pointer parameter points to four-byte floating-point elements."""
    declaration = parameter.strip()
    match = re.fullmatch(r"(?P<base>(?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)\s*\*\s*[A-Za-z_]\w*", declaration)
    if match is None:
        return False
    names = re.findall(r"[A-Za-z_]\w*", match.group("base"))
    return bool(names and names[-1].lower() == "float")


def normalize_generated_vector_lanes(ghidra_source: str, generated_source: str) -> str:
    """Flatten simple generated 16-byte vector aliases into their four-byte scalar memory lanes.

    This is intentionally limited to straight-line, assignment-only functions whose oracle declares each
    pointer-to-16-byte parameter as a four-byte scalar pointer. Vector locals are expanded only when every lane
    has a concrete source expression, so control flow, calls, partial values, and other vector widths keep the
    original text and cannot be normalized away.
    """
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return generated_source
    ghidra_signature = ghidra[:ghidra_open]
    generated_signature = generated[:generated_open]
    ghidra_parameters = parameter_chunks(ghidra_signature)
    generated_parameters = parameter_chunks(generated_signature)
    if len(ghidra_parameters) != len(generated_parameters):
        return generated_source

    generated_vector_parameters: dict[str, int] = {}
    oracle_scalar_pointer_widths: dict[str, int] = {}
    oracle_float_pointer_parameters: set[str] = set()
    normalized_parameters: list[str] = []
    for oracle_parameter, native_parameter in zip(ghidra_parameters, generated_parameters):
        native_names = parameter_names("void _(" + native_parameter + ")")
        if len(native_names) != 1:
            return generated_source
        native_name = native_names[0]
        oracle_width = scalar_pointer_element_width(oracle_parameter)
        if oracle_width is not None:
            oracle_scalar_pointer_widths[native_name] = oracle_width
            if scalar_pointer_element_is_float(oracle_parameter):
                oracle_float_pointer_parameters.add(native_name)
        vector = re.fullmatch(
            r"\s*undefined1\s*\(\s*\*\s*(?P<name>[A-Za-z_]\w*)\s*\)\s*\[\s*16\s*\]\s*",
            native_parameter,
            re.IGNORECASE,
        )
        if vector is None:
            normalized_parameters.append(native_parameter.strip())
            continue
        if oracle_width != 4:
            return generated_source
        oracle_names = parameter_names("void _(" + oracle_parameter + ")")
        if len(oracle_names) != 1:
            return generated_source
        oracle_name = oracle_names[0]
        native_name = vector.group("name")
        normalized_parameters.append(
            re.sub(rf"\b{re.escape(oracle_name)}\b", native_name, oracle_parameter.strip())
        )
        generated_vector_parameters[native_name] = 4
    if not generated_vector_parameters:
        return generated_source

    generated_body_end = generated.rfind("}")
    if generated_body_end < generated_open or "{" in generated[generated_open + 1 : generated_body_end]:
        return generated_source
    body = generated[generated_open + 1 : generated_body_end]
    if re.search(r"\b(?:if|else|switch|case|while|for|do|goto|break|continue|try|catch)\b", body):
        return generated_source

    vector_local_names = set(
        re.findall(r"\b(?:undefined1|float4)\s+([A-Za-z_]\w*)\s*\[\s*16\s*\]\s*;", body)
    )
    if not vector_local_names:
        return generated_source
    scalar_local_names = set(
        re.findall(
            r"\b(?:float|float4|double|undefined[1248]|int[1248]|uint[1248]|char|short|int|uint|long|ulong)"
            r"\s+([A-Za-z_]\w*)\s*;",
            body,
        )
    )
    vector_values: dict[str, list[str | None]] = {name: [None] * 4 for name in vector_local_names}
    scalar_values: dict[str, str] = {}
    scalar_stack_aliases: dict[str, str] = {}
    normalized_statements: list[str] = []
    statements = [statement.strip() for statement in body.split(";") if statement.strip()]

    def stack_lane_name(local: str, lane: int) -> str | None:
        stack_slot = STACK_SLOT_RE.fullmatch(local)
        if stack_slot is None:
            return None
        base_offset = int(stack_slot.group(1), 16)
        lane_offset = lane * 4
        if lane_offset > base_offset:
            return None
        return f"STACK_{base_offset - lane_offset:X}"

    vector_load = re.compile(
        r"(?P<local>[A-Za-z_]\w*)\s*=\s*(?:\*\s*(?P<deref>[A-Za-z_]\w*)|"
        r"(?P<index_base>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])"
    )
    vector_lane_write = re.compile(
        r"(?P<local>[A-Za-z_]\w*)\s*\.\s*_(?P<lane>0|4|8|12)_4_\s*=\s*(?P<value>.+)", re.DOTALL
    )
    vector_store = re.compile(
        r"(?:(?:\*\s*(?P<deref>[A-Za-z_]\w*))|"
        r"(?P<index_base>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])\s*=\s*"
        r"(?P<local>[A-Za-z_]\w*)"
    )
    indirect_scalar_store = re.compile(
        r"\*\s*\(\s*(?P<type>undefined4|undefined8|float4)\s*\*\s*\)\s*"
        r"(?P<address>.+?)\s*=\s*(?P<value>.+)",
        re.DOTALL,
    )
    vector_zero_store = re.compile(
        r"(?:\*\s*(?P<deref>[A-Za-z_]\w*)|"
        r"(?P<index_base>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])"
        r"\s*=\s*ZEXT816\s*\(\s*0\s*\)",
        re.IGNORECASE,
    )
    vector_declaration = re.compile(r"^(?:undefined1|float4)\s+[A-Za-z_]\w*\s*\[\s*16\s*\]$")
    scalar_declaration = re.compile(
        r"^(?:float|float4|double|undefined[1248]|int[1248]|uint[1248]|char|short|int|uint|long|ulong)\s+[A-Za-z_]\w*$"
    )

    def resolve_expression(expression: str) -> str | None:
        call_names = set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", expression))
        if call_names - {"MEM", "SUB164", "CONCAT44", "undefined1"}:
            return None

        sub164 = re.compile(
            r"SUB164\s*\(\s*\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
            r"\(\s*(?P<base>[A-Za-z_]\w*)\s*\+\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*,\s*"
            r"(?P<lane>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )

        def replace_sub164(match: re.Match[str]) -> str:
            base = match.group("base")
            width = oracle_scalar_pointer_widths.get(base)
            if width is None:
                return match.group(0)
            index_text = match.group("index")
            lane_text = match.group("lane")
            index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
            lane = int(lane_text, 16) if lane_text.lower().startswith("0x") else int(lane_text, 10)
            return f"MEM({base}, 0x{index * width + lane:X})"

        resolved = sub164.sub(replace_sub164, expression)
        typed_vector_read = re.compile(
            r"\*\s*\(\s*(?:undefined4|float4)\s*\*\s*\)\s*\(\s*(?:\*\s*(?P<deref>[A-Za-z_]\w*)|"
            r"(?P<indexed>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])\s*\+\s*"
            r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )

        def replace_typed_vector_read(match: re.Match[str]) -> str:
            base = match.group("deref") or match.group("indexed")
            if base not in generated_vector_parameters:
                return match.group(0)
            offset_text = match.group("offset")
            offset = int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)
            index_text = match.groupdict().get("index")
            if index_text is not None:
                index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
                offset += index * 16
            return f"MEM({base}, 0x{offset:X})"

        resolved = typed_vector_read.sub(replace_typed_vector_read, resolved)
        direct_indexed_vector_read = re.compile(
            r"\*\s*\(\s*(?:undefined4|float4)\s*\*\s*\)\s*"
            r"(?P<base>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
        )

        def replace_direct_indexed_vector_read(match: re.Match[str]) -> str:
            base = match.group("base")
            if base not in generated_vector_parameters:
                return match.group(0)
            index_text = match.group("index")
            index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
            return f"MEM({base}, 0x{index * 16:X})"

        resolved = direct_indexed_vector_read.sub(replace_direct_indexed_vector_read, resolved)
        lane_reference = re.compile(r"\b(?P<local>[A-Za-z_]\w*)\s*\.\s*_(?P<lane>0|4|8|12)_4_")

        def replace_lane(match: re.Match[str]) -> str:
            local = match.group("local")
            values = vector_values.get(local)
            value = values[int(match.group("lane")) // 4] if values is not None else None
            return value if value is not None else match.group(0)

        resolved = lane_reference.sub(replace_lane, resolved)
        if lane_reference.search(resolved):
            return None
        for name, value in scalar_values.items():
            resolved = re.sub(rf"\b{re.escape(name)}\b", f"({value})", resolved)
        return resolved

    def vector_memory_lanes(parameter: str, base_offset: int) -> list[str]:
        return [f"MEM({parameter}, 0x{base_offset + lane * 4:X})" for lane in range(4)]

    for statement in statements:
        if vector_declaration.fullmatch(statement) or scalar_declaration.fullmatch(statement):
            continue
        zero_store_match = vector_zero_store.fullmatch(statement)
        if zero_store_match is not None:
            parameter = zero_store_match.group("deref") or zero_store_match.group("index_base")
            if parameter not in generated_vector_parameters or parameter not in oracle_float_pointer_parameters:
                return generated_source
            index_text = zero_store_match.group("index")
            index = (
                int(index_text, 16) if index_text is not None and index_text.lower().startswith("0x")
                else int(index_text) if index_text is not None
                else 0
            )
            base_offset = index * 16
            normalized_statements.extend(
                f"MEM({parameter}, 0x{base_offset + lane * 4:X}) = 0.0" for lane in range(4)
            )
            continue
        vector_match = vector_load.fullmatch(statement)
        if vector_match is not None and vector_match.group("local") in vector_local_names:
            local = vector_match.group("local")
            for alias, target_local in tuple(scalar_stack_aliases.items()):
                if target_local == local:
                    del scalar_stack_aliases[alias]
            if vector_match.group("deref") is not None:
                parameter = vector_match.group("deref")
                if parameter not in generated_vector_parameters:
                    return generated_source
                vector_values[local] = vector_memory_lanes(parameter, 0)
            elif vector_match.group("index_base") in generated_vector_parameters:
                index_text = vector_match.group("index")
                index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
                vector_values[local] = vector_memory_lanes(vector_match.group("index_base"), index * 16)
            elif vector_match.group("index_base") in vector_values:
                vector_values[local] = vector_values[vector_match.group("index_base")].copy()
            else:
                return generated_source
            if stack_lane_name(local, 0) is not None:
                values = vector_values[local]
                if any(value is None for value in values):
                    return generated_source
                for lane, value in enumerate(values):
                    resolved = resolve_expression(value or "")
                    target = stack_lane_name(local, lane)
                    if resolved is None or target is None:
                        return generated_source
                    normalized_statements.append(f"{target} = {resolved}")
            continue

        lane_match = vector_lane_write.fullmatch(statement)
        if lane_match is not None and lane_match.group("local") in vector_local_names:
            local = lane_match.group("local")
            lane = int(lane_match.group("lane")) // 4
            raw_value = lane_match.group("value").strip()
            value = resolve_expression(lane_match.group("value"))
            if value is None:
                return generated_source
            vector_values[local][lane] = value
            target = stack_lane_name(local, lane)
            if target is not None:
                normalized_statements.append(f"{target} = {value}")
            if lane == 0:
                for alias, target_local in tuple(scalar_stack_aliases.items()):
                    if target_local == local:
                        del scalar_stack_aliases[alias]
                if re.fullmatch(r"[A-Za-z_]\w*", raw_value) and raw_value in scalar_values:
                    scalar_stack_aliases[raw_value] = local
            continue

        store_match = vector_store.fullmatch(statement)
        if store_match is not None and store_match.group("local") in vector_values:
            values = vector_values[store_match.group("local")]
            if any(value is None for value in values):
                return generated_source
            if store_match.group("deref") is not None:
                parameter = store_match.group("deref")
                base_offset = 0
            elif store_match.group("index_base") in generated_vector_parameters:
                parameter = store_match.group("index_base")
                index_text = store_match.group("index")
                index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
                base_offset = index * 16
            else:
                return generated_source
            for lane, value in enumerate(values):
                resolved = resolve_expression(value or "")
                if resolved is None:
                    return generated_source
                normalized_statements.append(f"MEM({parameter}, 0x{base_offset + lane * 4:X}) = {resolved}")
            continue

        scalar_store = indirect_scalar_store.fullmatch(statement)
        if scalar_store is not None:
            address_expression = scalar_store.group("address").strip()
            while address_expression.startswith("(") and address_expression.endswith(")"):
                depth = 0
                encloses_expression = True
                for index, character in enumerate(address_expression):
                    depth += character == "("
                    depth -= character == ")"
                    if depth == 0 and index != len(address_expression) - 1:
                        encloses_expression = False
                        break
                if not encloses_expression:
                    break
                address_expression = address_expression[1:-1].strip()

            address = re.fullmatch(
                r"(?P<base>[A-Za-z_]\w*)(?:\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])?"
                r"(?:\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+))?",
                address_expression,
            )
            dereferenced = re.fullmatch(r"\*\s*(?P<base>[A-Za-z_]\w*)(?:\s*\+\s*"
                                        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+))?", address_expression)
            if address is None and dereferenced is None:
                return generated_source
            parsed = address or dereferenced
            assert parsed is not None
            parameter = parsed.group("base")
            if parameter in generated_vector_parameters:
                stride = 16
            elif parameter in oracle_scalar_pointer_widths:
                stride = oracle_scalar_pointer_widths[parameter]
            else:
                return generated_source
            index_text = parsed.groupdict().get("index")
            offset_text = parsed.groupdict().get("offset")
            base_offset = 0
            if index_text is not None:
                base_offset += (int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text)) * stride
            if offset_text is not None:
                base_offset += int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text)
            value = resolve_expression(scalar_store.group("value"))
            if value is None:
                return generated_source
            store_type = scalar_store.group("type").lower()
            store_size = 8 if store_type == "undefined8" else 4
            if store_size == 8:
                if parameter not in oracle_float_pointer_parameters or scalar_store.group("value").strip().lower() not in {
                    "0", "0x0", "0x0000000000000000"
                }:
                    return generated_source
                normalized_statements.extend(
                    (f"MEM({parameter}, 0x{base_offset:X}) = 0.0",
                     f"MEM({parameter}, 0x{base_offset + 4:X}) = 0.0")
                )
            else:
                if parameter in oracle_float_pointer_parameters and value.lower() in {
                    "0", "0x0", "0x00000000"
                }:
                    value = "0.0"
                elif parameter in oracle_float_pointer_parameters and value.lower() == "0x3f800000":
                    value = "1.0"
                normalized_statements.append(f"MEM({parameter}, 0x{base_offset:X}) = {value}")
            continue

        scalar_assignment = re.fullmatch(r"(?P<local>[A-Za-z_]\w*)\s*=\s*(?P<value>.+)", statement, re.DOTALL)
        if scalar_assignment is not None and scalar_assignment.group("local") in scalar_local_names:
            value = resolve_expression(scalar_assignment.group("value"))
            if value is None:
                return generated_source
            scalar_stack_aliases.pop(scalar_assignment.group("local"), None)
            scalar_values[scalar_assignment.group("local")] = value
            continue

        direct_call = re.fullmatch(r"(?P<callee>[A-Za-z_]\w*)\s*\((?P<arguments>.*)\)", statement, re.DOTALL)
        if direct_call is not None:
            arguments = parameter_chunks("void _(" + direct_call.group("arguments") + ")")
            if len(arguments) == 1 and not arguments[0]:
                arguments = []
            normalized_arguments: list[str] = []
            for argument in arguments:
                argument = argument.strip()
                if argument in scalar_stack_aliases:
                    normalized_arguments.append(scalar_stack_aliases[argument])
                elif argument in vector_local_names and stack_lane_name(argument, 0) is not None:
                    normalized_arguments.append("&" + argument)
                elif re.fullmatch(r"[A-Za-z_]\w*|(?:0[xX][0-9A-Fa-f]+|[0-9]+)", argument):
                    normalized_arguments.append(argument)
                else:
                    return generated_source
            normalized_statements.append(direct_call.group("callee") + "(" + ", ".join(normalized_arguments) + ")")
            continue

        if statement.startswith("return"):
            value = statement[len("return") :].strip()
            if value:
                value = resolve_expression(value)
                if value is None:
                    return generated_source
                normalized_statements.append("return " + value)
            else:
                normalized_statements.append("return")
            continue

        return generated_source

    signature_bounds = function_parameter_bounds(generated_signature)
    oracle_signature_bounds = function_parameter_bounds(ghidra_signature)
    if signature_bounds is None or oracle_signature_bounds is None:
        return generated_source
    signature_open, signature_close = signature_bounds
    native_prefix = generated_signature[:signature_open]
    oracle_prefix = ghidra_signature[: oracle_signature_bounds[0]]
    native_name = re.search(r"([A-Za-z_]\w*)\s*$", native_prefix)
    oracle_name = re.search(r"([A-Za-z_]\w*)\s*$", oracle_prefix)
    if native_name is None or oracle_name is None:
        return generated_source
    native_return = native_prefix[: native_name.start()].strip()
    oracle_return = oracle_prefix[: oracle_name.start()].strip()
    if re.fullmatch(r"undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]", native_return, re.IGNORECASE) and (
        scalar_pointer_element_width(oracle_return + " result") == 4
    ):
        native_prefix = oracle_return + " " + native_name.group(1)
    normalized_signature = (
        native_prefix
        + generated_signature[signature_open: signature_open + 1]
        + ", ".join(normalized_parameters)
        + generated_signature[signature_close:]
    )
    normalized_body = "{\n" + ";\n".join(normalized_statements) + (";" if normalized_statements else "") + "\n}"
    return normalized_signature + " " + normalized_body


def normalize_16byte_aggregate_copy(
    ghidra_source: str, generated_source: str
) -> tuple[str, str] | None:
    """Canonicalize a strict 16-byte block copy emitted as two 64-bit Ghidra lanes."""
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    ghidra_close = ghidra.rfind("}")
    generated_close = generated.rfind("}")
    if min(ghidra_open, generated_open, ghidra_close, generated_close) < 0:
        return None
    if "{" in ghidra[ghidra_open + 1 : ghidra_close] or "{" in generated[generated_open + 1 : generated_close]:
        return None

    ghidra_signature = ghidra[:ghidra_open].strip()
    generated_signature = generated[:generated_open].strip()
    ghidra_parameters = parameter_chunks(ghidra_signature)
    generated_parameters = parameter_chunks(generated_signature)
    if len(ghidra_parameters) != 2 or len(generated_parameters) != 2:
        return None

    ghidra_pointer_widths = pointer_parameter_element_widths(ghidra_signature)
    ghidra_names: list[str] = []
    generated_names: list[str] = []
    for ghidra_parameter, generated_parameter in zip(ghidra_parameters, generated_parameters):
        oracle_names = parameter_names("void _(" + ghidra_parameter + ")")
        generated_array = re.fullmatch(
            r"\s*undefined1\s*\(\s*\*\s*(?P<name>[A-Za-z_]\w*)\s*\)\s*\[\s*16\s*\]\s*",
            generated_parameter,
            re.IGNORECASE,
        )
        if len(oracle_names) != 1 or generated_array is None:
            return None
        if ghidra_pointer_widths.get(oracle_names[0]) != 8:
            return None
        ghidra_names.append(oracle_names[0])
        generated_names.append(generated_array.group("name"))

    def element_index(expression: str, parameter: str) -> int | None:
        if re.fullmatch(rf"\*\s*{re.escape(parameter)}", expression):
            return 0
        match = re.fullmatch(
            rf"{re.escape(parameter)}\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]",
            expression,
        )
        if match is None:
            return None
        index = match.group("index")
        return int(index, 16) if index.lower().startswith("0x") else int(index, 10)

    def assignment(statement: str) -> tuple[str, str] | None:
        match = re.fullmatch(r"(?P<left>.+?)\s*=\s*(?P<right>.+)", statement)
        return (match.group("left").strip(), match.group("right").strip()) if match else None

    generated_statements = [
        statement.strip()
        for statement in generated[generated_open + 1 : generated_close].split(";")
        if statement.strip()
    ]
    if not generated_statements or generated_statements[-1] != f"return {generated_names[0]}":
        return None
    generated_copy_indices: list[int] = []
    for statement in generated_statements[:-1]:
        pair = assignment(statement)
        if pair is None:
            return None
        destination_index = element_index(pair[0], generated_names[0])
        source_index = element_index(pair[1], generated_names[1])
        if destination_index is None or destination_index != source_index:
            return None
        generated_copy_indices.append(destination_index)
    if len(generated_copy_indices) < 2 or generated_copy_indices != list(range(len(generated_copy_indices))):
        return None

    ghidra_statements = [
        statement.strip()
        for statement in ghidra[ghidra_open + 1 : ghidra_close].split(";")
        if statement.strip()
    ]
    if not ghidra_statements or ghidra_statements[-1] != f"return {ghidra_names[0]}":
        return None
    temporary_names: set[str] = set()
    while ghidra_statements:
        declaration = re.fullmatch(
            r"(?:undefined8|uint64_t|int64_t|longlong|ulonglong)\s+(?P<name>[A-Za-z_]\w*)",
            ghidra_statements[0],
            re.IGNORECASE,
        )
        if declaration is None:
            break
        temporary_names.add(declaration.group("name"))
        ghidra_statements.pop(0)
    ghidra_statements.pop()  # Return statement, checked above.
    if len(ghidra_statements) != len(generated_copy_indices) * 3:
        return None

    for block_index in generated_copy_indices:
        temporary_read = re.fullmatch(
            rf"(?P<temporary>[A-Za-z_]\w*)\s*=\s*{re.escape(ghidra_names[1])}\s*\[\s*"
            rf"(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]",
            ghidra_statements.pop(0),
        )
        if temporary_read is None or temporary_read.group("temporary") not in temporary_names:
            return None
        temporary_index = temporary_read.group("index")
        temporary_index = (
            int(temporary_index, 16) if temporary_index.lower().startswith("0x") else int(temporary_index, 10)
        )
        if temporary_index != block_index * 2 + 1:
            return None

        even_copy = assignment(ghidra_statements.pop(0))
        if even_copy is None:
            return None
        if element_index(even_copy[0], ghidra_names[0]) != block_index * 2:
            return None
        if element_index(even_copy[1], ghidra_names[1]) != block_index * 2:
            return None

        odd_copy = assignment(ghidra_statements.pop(0))
        if odd_copy is None or element_index(odd_copy[0], ghidra_names[0]) != block_index * 2 + 1:
            return None
        if odd_copy[1] != temporary_read.group("temporary"):
            return None

    normalized_body = [
        f"BLOCK_COPY_16({ghidra_names[0]}, 0x{block_index * 16:X}, "
        f"{ghidra_names[1]}, 0x{block_index * 16:X})"
        for block_index in generated_copy_indices
    ]
    normalized_body.append(f"return {ghidra_names[0]}")
    normalized = ghidra_signature + " {\n" + ";\n".join(normalized_body) + ";\n}"
    return normalized, normalized


def strip_local_declaration_statements(source: str) -> str:
    """Drop standalone local declarations after a vector body has been lowered to scalar memory expressions."""
    source = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    opening = source.find("{")
    closing = source.rfind("}")
    if opening < 0 or closing < opening:
        return source
    declaration = re.compile(
        r"^\s*(?:(?:const|volatile)\s+)*(?:undefined[1248]|int[1248]|uint[1248]|float\d*|double|char|short|ushort|"
        r"int|uint|long|ulong|longlong|ulonglong|byte|word|dword|qword|[A-Za-z_]\w*)\s+"
        r"(?:\*\s*)*[A-Za-z_]\w*(?:\s*\[\s*\d+\s*\])?(?:\s*,\s*(?:\*\s*)*[A-Za-z_]\w*"
        r"(?:\s*\[\s*\d+\s*\])?)*\s*;\s*$"
    )
    body = source[opening + 1 : closing]
    lines = [line for line in body.splitlines() if not declaration.fullmatch(line)]
    return source[: opening + 1] + "\n".join(lines) + source[closing:]


def canonicalize(source: str, this_array_stride: int | None = None) -> list[str]:
    source = strip_preprocessor_lines(strip_comments(source))
    source = extract_first_function(source)
    source = normalize_pointer_parameter_array_accesses(source)
    source = normalize_this_memory_accesses(source, this_array_stride)
    # An address-of Ghidra data symbol and the same literal address emitted by ReCode denote the same pointer.
    source = re.sub(
        r"&\s*_?(?:DAT|UNK)_([0-9A-Fa-f]+)",
        lambda match: f"0x{match.group(1)}",
        source,
        flags=re.IGNORECASE,
    )
    source = re.sub(r"\b(?:[A-Za-z_]\w*::)+(?=[A-Za-z_]\w*)", "", source)
    source = re.sub(r"\b(?:__ptr64|__unaligned|__restrict__?)\b", " ", source)

    brace = source.find("{")
    signature = source[:brace]
    is_thiscall = "__thiscall" in signature
    names = parameter_names(signature)
    if is_thiscall:
        chunks = parameter_chunks(signature)
        explicit_this_index = next(
            (index for index, chunk in enumerate(chunks) if "this" in parameter_names("(" + chunk + ")")),
            None,
        )
        if explicit_this_index is not None:
            chunks[explicit_this_index] = "THIS_PARAM"
        else:
            chunks = [chunk for chunk in chunks if chunk and chunk != "void"]
            chunks.insert(0, "THIS_PARAM")
        bounds = function_parameter_bounds(signature)
        if bounds is None:
            parameter_map = {name: f"ARG{index}" for index, name in enumerate(names)}
        else:
            open_paren, close_paren = bounds
            source = source[:open_paren + 1] + ", ".join(chunks) + source[close_paren:]
            brace = source.find("{")
            signature = source[:brace]
            names = parameter_names(signature)
            parameter_map = {"this": "ARG0"}
            argument_names = [name for name in names if name != "THIS_PARAM"]
            parameter_map.update({name: f"ARG{index + 1}" for index, name in enumerate(argument_names)})
    else:
        parameter_map = {name: f"ARG{index}" for index, name in enumerate(names)}
    local_map: dict[str, str] = {}
    tokens: list[str] = []
    for token in TOKEN_RE.findall(source):
        if token.isspace():
            continue
        lower = token.lower()
        if lower in ABI_QUALIFIERS:
            continue
        if token in parameter_map:
            tokens.append(parameter_map[token])
        elif (stack_slot := STACK_SLOT_RE.fullmatch(token)) is not None:
            tokens.append(f"STACK_{stack_slot.group(1).upper()}")
        elif lower in TYPE_ALIASES:
            tokens.append(TYPE_ALIASES[lower])
        elif LOCAL_TEMP_RE.fullmatch(token):
            tokens.append(local_map.setdefault(token, f"LOCAL_{len(local_map)}"))
        else:
            tokens.append(normalize_integer(token))
    return tokens


def logic_tokens(tokens: list[str]) -> list[str]:
    return [token for token in tokens if token in CONTROL_AND_OPERATOR_TOKENS or token.startswith("INT:")]


def generic_local_tokens(tokens: list[str]) -> list[str]:
    """Ignore compiler-generated local names for structural scoring while retaining their identity metric."""
    return ["LOCAL" if token.startswith("LOCAL_") and token[6:].isdigit() else token for token in tokens]


def token_shingle_similarity(left: list[str], right: list[str]) -> float:
    """Score local token order with bounded-width shingle overlap, without dropping frequent tokens."""
    if not left or not right:
        return 100.0 if not left and not right else 0.0

    weighted_scores: list[tuple[float, float]] = []
    for size, weight in ((2, 0.6), (3, 0.4)):
        if len(left) < size or len(right) < size:
            continue
        left_grams = Counter(zip(*(left[offset:] for offset in range(size))))
        right_grams = Counter(zip(*(right[offset:] for offset in range(size))))
        shared = sum(min(count, right_grams.get(gram, 0)) for gram, count in left_grams.items())
        total = len(left) - size + 1 + len(right) - size + 1
        weighted_scores.append((200.0 * shared / total, weight))

    if not weighted_scores:
        shared = sum((Counter(left) & Counter(right)).values())
        return 200.0 * shared / (len(left) + len(right))
    weight_total = sum(weight for _, weight in weighted_scores)
    return sum(score * weight for score, weight in weighted_scores) / weight_total


def similarity(
    left: list[str], right: list[str], *, precise: bool = False
) -> tuple[float, float, float, float, float]:
    generic_left = generic_local_tokens(left)
    generic_right = generic_local_tokens(right)
    left_logic = logic_tokens(left)
    right_logic = logic_tokens(right)
    if precise:
        named_sequence = difflib.SequenceMatcher(None, left, right, autojunk=False).ratio() * 100.0
        sequence = difflib.SequenceMatcher(None, generic_left, generic_right, autojunk=False).ratio() * 100.0
        logic = difflib.SequenceMatcher(None, left_logic, right_logic, autojunk=False).ratio() * 100.0
    else:
        # SequenceMatcher's autojunk threshold can discard nearly every repeated token in a long function.
        # Two- and three-token shingles retain local order while keeping the all-report scan linear in body size.
        named_sequence = token_shingle_similarity(left, right)
        sequence = token_shingle_similarity(generic_left, generic_right)
        logic = token_shingle_similarity(left_logic, right_logic)
    left_counts = Counter(generic_left)
    right_counts = Counter(generic_right)
    shared = sum((left_counts & right_counts).values())
    token_multiset = 200.0 * shared / (len(generic_left) + len(generic_right)) if generic_left or generic_right else 100.0
    return (
        round(0.8 * sequence + 0.2 * logic, 2),
        round(sequence, 2),
        round(logic, 2),
        round(named_sequence, 2),
        round(token_multiset, 2),
    )


def text_diff(
    left: list[str],
    right: list[str],
    max_blocks: int = 4,
    context_tokens: int = 10,
) -> list[dict[str, str]]:
    if max_blocks <= 0:
        return []
    matcher = difflib.SequenceMatcher(None, left, right, autojunk=False)
    differences: list[dict[str, str]] = []
    for tag, i1, i2, j1, j2 in matcher.get_opcodes():
        if tag == "equal":
            continue
        differences.append(
            {
                "kind": tag,
                "ghidra": " ".join(left[i1:i2][:context_tokens]),
                "generated": " ".join(right[j1:j2][:context_tokens]),
            }
        )
        if len(differences) >= max_blocks:
            break
    return differences


def source_path(source_root: Path, address: str) -> Path:
    name = f"FUN_{address}"
    return source_root / "functions" / name / f"{name}.cpp"


def direct_thunk_target_address(report_text: str) -> str | None:
    """Read Ghidra's explicit default-name target for a reported local thunk."""
    if ghidra_report_status(report_text) != "ghidra_thunk":
        return None
    match = re.search(r"(?m)^# Function `thunk_FUN_([0-9A-Fa-f]+)` at `0x[0-9A-Fa-f]+`\s*$", report_text)
    return match.group(1).upper() if match is not None else None


def direct_single_jmp_target_address(report_text: str) -> str | None:
    """Read a target only when Ghidra's complete low-p-code listing proves a one-instruction direct JMP."""
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    section = low_pcode.group(1)
    instruction_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", section)
    if instruction_count is None or instruction_count.group(1) != "1":
        return None
    instructions = re.findall(
        r"(?m)^### `0x[0-9A-Fa-f]+` `JMP 0x([0-9A-Fa-f]+)`\s*$",
        section,
    )
    return instructions[0].upper() if len(instructions) == 1 else None


def is_direct_forwarding_thunk(source: str, target_address: str) -> bool:
    """Accept only a wrapper whose complete body forwards every argument and returns directly."""
    tokens = canonicalize(source)
    clean_source = strip_preprocessor_lines(strip_comments(source))
    signature = clean_source[: clean_source.find("{")]
    expected_arguments = [f"ARG{index}" for index, _ in enumerate(parameter_names(signature))]
    try:
        opening = tokens.index("{")
    except ValueError:
        return False
    body = tokens[opening + 1 : -1]
    returns_value = bool(body and body[0] == "return")
    cursor = 1 if returns_value else 0
    expected_target = f"FUN_{target_address}".upper()
    if cursor + 2 >= len(body) or body[cursor].upper().removeprefix("THUNK_") != expected_target or body[cursor + 1] != "(":
        return False

    cursor += 2
    arguments: list[str] = []
    if cursor < len(body) and body[cursor] != ")":
        while cursor < len(body):
            argument = body[cursor]
            if re.fullmatch(r"ARG\d+", argument) is None:
                return False
            arguments.append(argument)
            cursor += 1
            if cursor >= len(body):
                return False
            if body[cursor] == ")":
                break
            if body[cursor] != ",":
                return False
            cursor += 1
    if arguments != expected_arguments:
        return False
    if cursor >= len(body) or body[cursor] != ")":
        return False
    tail = body[cursor + 1 :]
    return tail == [";", "return", ";"] or tail == [";"]


def direct_forwarding_target_address(source: str) -> str | None:
    """Return the target only when the whole generated function forwards directly to it."""
    tokens = canonicalize(source)
    try:
        opening = tokens.index("{")
    except ValueError:
        return None
    body = tokens[opening + 1 : -1]
    cursor = 1 if body and body[0] == "return" else 0
    if cursor >= len(body):
        return None
    match = re.fullmatch(r"FUN_([0-9A-F]+)", body[cursor], flags=re.IGNORECASE)
    if match is None or not is_direct_forwarding_thunk(source, match.group(1)):
        return None
    return match.group(1).upper()


def generated_forwarding_chain_reaches(
    generated_path: Path,
    target_address: str,
    source_root: Path,
    max_hops: int = 8,
) -> bool:
    """Follow a bounded chain of exact generated forwarding wrappers to a known target."""
    target_address = target_address.upper()
    current_path = generated_path
    visited: set[str] = set()
    for _ in range(max_hops):
        if not current_path.is_file():
            return False
        next_address = direct_forwarding_target_address(
            current_path.read_text(encoding="utf-8", errors="replace")
        )
        if next_address is None:
            return False
        if next_address == target_address:
            return True
        if next_address in visited:
            return False
        visited.add(next_address)
        current_path = source_path(source_root, next_address)
    return False


def normalized_report_function_tokens(source: str) -> list[str]:
    """Canonicalize an oracle function while ignoring only its entry-point name."""
    source = re.sub(
        r"\b(?:thunk_)?FUN_[0-9A-Fa-f]+\b(?=\s*\()",
        "FUNCTION",
        source,
        count=1,
        flags=re.IGNORECASE,
    )
    return canonicalize(source)


def expanded_thunk_comparison_source(
    report_text: str,
    generated_path: Path,
    source_root: Path,
    reports_root: Path | None = None,
) -> Path | None:
    """Follow exact generated JMP wrappers when Ghidra proves they expand to the same body."""
    target_address = direct_thunk_target_address(report_text)
    if target_address is None:
        target_address = direct_single_jmp_target_address(report_text)
    if target_address is None or not generated_path.is_file():
        return None
    ghidra_source = extract_ghidra_function(report_text)
    if ghidra_source is not None and is_direct_forwarding_thunk(ghidra_source, target_address):
        # Some reports mark a thunk but keep the C output as a short forwarding call. Comparing that wrapper to the
        # target body would manufacture a large mismatch; the target source is appropriate only when Ghidra expanded
        # the thunk body as well.
        return generated_path
    if not generated_forwarding_chain_reaches(generated_path, target_address, source_root):
        return None
    target_path = source_path(source_root, target_address)
    if not target_path.is_file():
        return None

    # Ghidra may inline a chain of exact JMP-only wrappers into the caller's C body. Follow the generated chain only
    # while both the persisted wrapper and the oracle's one-instruction listing prove each edge. A later target is
    # selected only when its own oracle C is token-identical to the caller's oracle C after normalizing entry names.
    # This avoids lowering scores for wrapper-expansion differences without hiding a real body mismatch.
    comparison_path = target_path
    if reports_root is None:
        return comparison_path
    oracle_source = extract_ghidra_function(report_text)
    if oracle_source is None:
        return comparison_path
    oracle_tokens = normalized_report_function_tokens(oracle_source)
    visited = {target_address.upper()}
    current_address = target_address.upper()
    for _ in range(8):
        current_report_path = reports_root / f"FUN_{current_address}.md"
        if not current_report_path.is_file():
            break
        current_report_text = current_report_path.read_text(encoding="utf-8", errors="replace")
        next_address = direct_single_jmp_target_address(current_report_text)
        if next_address is None:
            break
        if (
            ghidra_report_status(current_report_text) == "ghidra_thunk"
            and direct_thunk_target_address(current_report_text) != next_address
        ):
            break
        current_generated_path = source_path(source_root, current_address)
        if not current_generated_path.is_file() or not is_direct_forwarding_thunk(
            current_generated_path.read_text(encoding="utf-8", errors="replace"), next_address
        ):
            break
        next_address = next_address.upper()
        if next_address in visited:
            break
        visited.add(next_address)
        next_generated_path = source_path(source_root, next_address)
        if not next_generated_path.is_file():
            break
        next_report_path = reports_root / f"FUN_{next_address}.md"
        if not next_report_path.is_file():
            break
        next_report_text = next_report_path.read_text(encoding="utf-8", errors="replace")
        next_oracle_source = extract_ghidra_function(next_report_text)
        if (
            next_oracle_source is not None
            and normalized_report_function_tokens(next_oracle_source) == oracle_tokens
        ):
            comparison_path = next_generated_path
        current_address = next_address

    return comparison_path


def normalize_verified_thunk_forwarder_pair(
    report_text: str,
    report_source: str,
    generated_source: str,
    generated_path: Path,
    source_root: Path,
) -> tuple[str, str] | None:
    """Canonicalize names only when both sources prove equivalent forwarding to the same thunk target."""
    if ghidra_report_status(report_text) != "ghidra_thunk":
        return None
    target_address = direct_thunk_target_address(report_text)
    if target_address is None or direct_single_jmp_target_address(report_text) is None:
        return None
    if not is_direct_forwarding_thunk(report_source, target_address):
        return None
    if not generated_forwarding_chain_reaches(generated_path, target_address, source_root):
        return None
    generated_target = direct_forwarding_target_address(generated_source)
    if generated_target is None:
        return None
    if not source_path(source_root, target_address).is_file():
        return None

    def normalize(source: str, first_hop: str) -> str:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        if opening < 0:
            return source
        signature = re.sub(
            r"\b(?:thunk_)?FUN_[0-9A-Fa-f]+\b(?=\s*\()",
            "THUNK_ENTRY",
            function[:opening],
            count=1,
            flags=re.IGNORECASE,
        )
        body = function[opening:]
        body = re.sub(
            rf"\b(?:thunk_)?FUN_{re.escape(first_hop)}\b(?=\s*\()",
            "THUNK_TARGET",
            body,
            count=1,
            flags=re.IGNORECASE,
        )
        return signature + body

    return normalize(report_source, target_address), normalize(generated_source, generated_target)


def available_source_names(source_root: Path) -> set[str]:
    """Index published function basenames to avoid one slow filesystem lookup per oracle report."""
    functions_root = source_root / "functions"
    if not functions_root.is_dir():
        return set()
    return {
        entry.name.upper()
        for entry in os.scandir(functions_root)
        if entry.is_dir(follow_symlinks=False)
        and os.path.isfile(os.path.join(entry.path, f"{entry.name}.cpp"))
    }


def load_pair(
    report_path: Path,
    generated_path: Path,
    report_text: str | None = None,
    source_root: Path | None = None,
) -> tuple[list[str] | None, list[str] | None]:
    if report_text is None:
        report_text = report_path.read_text(encoding="utf-8", errors="replace")
    report = extract_ghidra_function(report_text)
    generated = generated_path.read_text(encoding="utf-8", errors="replace")
    if report is not None:
        if source_root is None and generated_path.parent.parent.name == "functions":
            source_root = generated_path.parent.parent.parent
        normalized_thunk_pair = (
            normalize_verified_thunk_forwarder_pair(report_text, report, generated, generated_path, source_root)
            if source_root is not None
            else None
        )
        if normalized_thunk_pair is not None:
            report, generated = normalized_thunk_pair
        else:
            report = normalize_linked_local_thunk_aliases(report, report_text)
        for parameter, stride in infer_parameter_object_array_strides(report, generated).items():
            confirmed_offsets = parameter_object_array_field_offsets(report, parameter, stride) & (
                generated_parameter_pointer_offsets(generated, parameter)
            )
            report = normalize_parameter_object_array_accesses(report, parameter, stride, confirmed_offsets)
            generated = normalize_parameter_object_array_accesses(generated, parameter, stride, confirmed_offsets)
    if report is not None:
        normalized_aggregate_copy = normalize_16byte_aggregate_copy(report, generated)
        if normalized_aggregate_copy is not None:
            report, generated = normalized_aggregate_copy
        else:
            normalized_vector_source = normalize_generated_vector_lanes(report, generated)
            if normalized_vector_source != generated:
                report = strip_local_declaration_statements(report)
                generated = strip_local_declaration_statements(normalized_vector_source)
    array_stride = infer_this_array_stride(report, generated) if report is not None else None
    return (
        canonicalize(report, array_stride) if report is not None else None,
        canonicalize(generated, array_stride),
    )


def relative(path: Path, root: Path) -> str:
    try:
        return path.relative_to(root).as_posix()
    except ValueError:
        return path.as_posix()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--reports-root",
        type=Path,
        required=True,
        help="Root directory containing Ghidra FUN_<address>.md reports",
    )
    parser.add_argument(
        "--source-root",
        type=Path,
        required=True,
        help="Generated source root containing functions/FUN_<address>/FUN_<address>.cpp",
    )
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--address", help="Compare one address, with or without 0x/FUN_ prefix")
    selection.add_argument(
        "--addresses-file",
        type=Path,
        help="Compare only addresses listed one per line (optional 0x/FUN_ prefixes; blank lines and # comments ignored)",
    )
    parser.add_argument(
        "--precise",
        action="store_true",
        help="Use full token-sequence alignment for a selected address or address list instead of fast 2-/3-token shingle scoring (slower; not allowed for a full scan)",
    )
    parser.add_argument("--top", type=int, default=50, help="Number of lowest-scoring functions to retain (default: 50)")
    parser.add_argument("--show-diff", type=int, default=5, help="Print short text diffs for the lowest scores (default: 5)")
    parser.add_argument(
        "--progress-every",
        type=int,
        default=2500,
        help="Write a streaming progress line to stderr every N reports (0 disables progress; default: 2500)",
    )
    parser.add_argument("--output-jsonl", type=Path, help="Optional streaming per-function results file")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    reports_root: Path = args.reports_root.resolve()
    source_root: Path = args.source_root.resolve()
    if not reports_root.is_dir():
        print(f"Ghidra reports directory does not exist: {reports_root}", file=sys.stderr)
        return 2
    if args.top < 0 or args.show_diff < 0 or args.progress_every < 0:
        print("--top, --show-diff, and --progress-every must be non-negative", file=sys.stderr)
        return 2
    requested_address = None
    requested_addresses: list[str] | None = None
    if args.address:
        requested_address = re.sub(r"^(?:0x|FUN_)", "", args.address.strip(), flags=re.IGNORECASE).upper()
    elif args.addresses_file:
        addresses_path = args.addresses_file.resolve()
        if not addresses_path.is_file():
            print(f"Address list does not exist: {addresses_path}", file=sys.stderr)
            return 2
        requested_addresses = list(
            dict.fromkeys(
                re.sub(r"^(?:0x|FUN_)", "", line.strip(), flags=re.IGNORECASE).upper()
                for line in addresses_path.read_text(encoding="utf-8", errors="replace").splitlines()
                if line.strip() and not line.lstrip().startswith("#")
            )
        )
    if args.precise and requested_address is None and requested_addresses is None:
        print("--precise requires --address or --addresses-file; use a bounded candidate set", file=sys.stderr)
        return 2

    output = args.output_jsonl.open("w", encoding="utf-8", newline="\n") if args.output_jsonl else None
    totals = {
        "reports": 0,
        "matched": 0,
        "missing_source": 0,
        "missing_ghidra_code": 0,
        "ghidra_decompilation_failed": 0,
        "ghidra_unrecovered_control_flow": 0,
        "ghidra_partial_resolution_warning": 0,
        "ghidra_body_extent_mismatch": 0,
        "ghidra_thunk_expanded": 0,
    }
    score_sum = 0.0
    score_histogram = [0] * 101
    top: list[tuple[float, str, Path]] = []
    selected_result: dict[str, Any] | None = None
    started_at = time.perf_counter()
    source_index_started = time.perf_counter()
    if requested_address is None and requested_addresses is None:
        available_sources = available_source_names(source_root)
    elif requested_addresses is not None:
        available_sources = {
            source_path(source_root, address).parent.name.upper()
            for address in requested_addresses
            if source_path(source_root, address).is_file()
        }
    else:
        address_source = source_path(source_root, requested_address)
        available_sources = {address_source.parent.name.upper()} if address_source.is_file() else set()
    print(
        f"Indexed {len(available_sources):,} generated function sources "
        f"in {time.perf_counter() - source_index_started:,.2f} s",
        file=sys.stderr,
        flush=True,
    )
    try:
        if requested_address is not None:
            single_report = reports_root / f"FUN_{requested_address}.md"
            report_paths = [single_report] if single_report.is_file() else []
        elif requested_addresses is not None:
            report_paths = (
                reports_root / f"FUN_{address}.md"
                for address in requested_addresses
                if (reports_root / f"FUN_{address}.md").is_file()
            )
        else:
            report_paths = iter_report_paths(reports_root)
        for report_path in report_paths:
            address = parse_address(report_path)
            if address is None or (requested_address is not None and address != requested_address):
                continue
            totals["reports"] += 1
            generated_path = source_path(source_root, address)
            result: dict[str, Any] = {
                "address": address,
                "report": relative(report_path, reports_root),
                "source": relative(generated_path, source_root),
            }
            if generated_path.parent.name.upper() not in available_sources:
                totals["missing_source"] += 1
                result.update({"status": "missing_source", "similarity_percent": None})
            else:
                report_text = report_path.read_text(encoding="utf-8", errors="replace")
                report_status = ghidra_report_status(report_text)
                if report_status in {
                    "ghidra_decompilation_failed",
                    "ghidra_unrecovered_control_flow",
                    "ghidra_partial_resolution_warning",
                    "ghidra_body_extent_mismatch",
                }:
                    totals[report_status] += 1
                    result.update({"status": report_status, "similarity_percent": None})
                else:
                    comparison_source = expanded_thunk_comparison_source(
                        report_text, generated_path, source_root, reports_root
                    )
                    if comparison_source is None:
                        comparison_source = generated_path
                    elif comparison_source != generated_path:
                        result["comparison_source"] = relative(comparison_source, source_root)
                    ghidra_tokens, generated_tokens = load_pair(
                        report_path, comparison_source, report_text=report_text, source_root=source_root
                    )
                    if ghidra_tokens is None:
                        totals["missing_ghidra_code"] += 1
                        result.update({"status": "missing_ghidra_code", "similarity_percent": None})
                    elif (
                        report_status == "ghidra_thunk"
                        and len(ghidra_tokens) >= max(100, 4 * len(generated_tokens or []))
                    ):
                        totals["ghidra_thunk_expanded"] += 1
                        result.update({"status": "ghidra_thunk_expanded", "similarity_percent": None})
                    else:
                        score, sequence_score, logic_score, named_sequence_score, token_multiset_score = similarity(
                            ghidra_tokens,
                            generated_tokens or [],
                            precise=args.precise,
                        )
                        totals["matched"] += 1
                        score_sum += score
                        score_histogram[min(100, max(0, round(score)))] += 1
                        result.update(
                            {
                                "status": "compared",
                                "comparison_mode": "precise_token_alignment" if args.precise else "fast_token_shingles",
                                "similarity_percent": score,
                                "sequence_similarity_percent": sequence_score,
                                "logic_similarity_percent": logic_score,
                                "token_multiset_similarity_percent": token_multiset_score,
                                "named_local_sequence_similarity_percent": named_sequence_score,
                                "ghidra_token_count": len(ghidra_tokens),
                                "generated_token_count": len(generated_tokens or []),
                            }
                        )
                        if requested_address is not None:
                            result["diff"] = (
                                text_diff(
                                    generic_local_tokens(ghidra_tokens),
                                    generic_local_tokens(generated_tokens or []),
                                    max_blocks=args.show_diff,
                                )
                                if args.show_diff
                                else []
                            )
                            selected_result = result
                        if args.top:
                            entry = (score, address, comparison_source)
                            if len(top) < args.top:
                                top.append(entry)
                                top.sort(reverse=True)
                            elif score < top[-1][0]:
                                top[-1] = entry
                                top.sort(reverse=True)
                if requested_address is not None and selected_result is None:
                    selected_result = result
            if output is not None:
                output.write(json.dumps(result, separators=(",", ":"), ensure_ascii=False) + "\n")
            if args.progress_every and totals["reports"] % args.progress_every == 0:
                elapsed = time.perf_counter() - started_at
                rate = totals["reports"] / elapsed if elapsed > 0 else 0.0
                print(
                    f"Compared {totals['reports']:,} reports: {totals['matched']:,} matched, "
                    f"{totals['missing_source']:,} missing source, "
                    f"{totals['missing_ghidra_code']:,} missing Ghidra code; "
                    f"{rate:,.1f} reports/s, {elapsed:,.1f} s elapsed",
                    file=sys.stderr,
                    flush=True,
                )
    finally:
        if output is not None:
            output.close()

    if totals["reports"] == 0:
        message = f"No matching Ghidra reports found under {reports_root}"
        if requested_address:
            message = f"No Ghidra report found for function address {requested_address} under {reports_root}"
        print(message, file=sys.stderr)
        return 1

    matched = totals["matched"]
    elapsed_seconds = time.perf_counter() - started_at
    cumulative = 0
    median_score: int | None = None
    if matched:
        threshold = (matched + 1) // 2
        for score, count in enumerate(score_histogram):
            cumulative += count
            if cumulative >= threshold:
                median_score = score
                break
    summary = {
        **totals,
        "elapsed_seconds": round(elapsed_seconds, 3),
        "reports_per_second": round(totals["reports"] / elapsed_seconds, 2) if elapsed_seconds > 0 else 0.0,
        "mean_similarity_percent": round(score_sum / matched, 2) if matched else None,
        "median_similarity_percent_approx": median_score,
        "score_buckets": {
            f"{start:02d}-{min(100, start + 9):02d}": sum(score_histogram[start : min(101, start + 10)])
            for start in range(0, 101, 10)
        },
        "top_mismatch_count": len(top),
    }
    print(json.dumps(summary, indent=2))

    if selected_result is not None:
        if selected_result.get("status") != "compared":
            print(f"\nSelected function FUN_{requested_address}: {selected_result.get('status', 'not compared')}")
        else:
            print(
                f"\nSelected function FUN_{requested_address}: "
                f"{selected_result['similarity_percent']}% weighted similarity "
                f"(structure {selected_result['sequence_similarity_percent']}%, "
                f"logic/operators {selected_result['logic_similarity_percent']}%, "
                f"token multiset {selected_result['token_multiset_similarity_percent']}%, "
                f"local-name identity {selected_result['named_local_sequence_similarity_percent']}%)"
            )
            for diff in selected_result.get("diff", []):
                print(f"  {diff['kind']}: Ghidra [{diff['ghidra']}] | generated [{diff['generated']}]")

    print("\nLowest-scoring matched functions:")
    for score, address, comparison_source in sorted(top):
        report_path = reports_root / f"FUN_{address}.md"
        if not report_path.is_file():
            # Reports may live in subdirectories when a caller supplies a nested layout.
            report_path = next((p for p in iter_report_paths(reports_root) if parse_address(p) == address), report_path)
        try:
            ghidra_tokens, generated_tokens = load_pair(report_path, comparison_source, source_root=source_root)
        except OSError as error:
            print(f"  FUN_{address}: {score:.2f}% (could not reopen for diff: {error})")
            continue
        _, sequence_score, logic_score, named_sequence_score, token_multiset_score = similarity(
            ghidra_tokens or [],
            generated_tokens or [],
            precise=args.precise,
        )
        print(f"  FUN_{address}: {score:.2f}% weighted "
              f"(structure {sequence_score:.2f}%, logic/operators {logic_score:.2f}%, "
              f"token multiset {token_multiset_score:.2f}%, "
              f"local-name identity {named_sequence_score:.2f}%)  "
              f"({len(ghidra_tokens or [])} Ghidra tokens, "
              f"{len(generated_tokens or [])} generated tokens)")
        if args.show_diff and score <= sorted(top)[min(args.show_diff, len(top)) - 1][0]:
            for diff in text_diff(
                generic_local_tokens(ghidra_tokens or []),
                generic_local_tokens(generated_tokens or []),
                max_blocks=3,
            ):
                print(f"    {diff['kind']}: Ghidra [{diff['ghidra']}] | generated [{diff['generated']}]")

    if args.output_jsonl:
        print(f"Per-function results: {args.output_jsonl.resolve()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
