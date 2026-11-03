#!/usr/bin/env python3
"""Compare generated C++ functions with matching Ghidra Markdown reports.

The scan opens at most one report/source pair at a time and retains fixed-size score buckets,
the requested lowest-scoring addresses, and a bounded set of published source basenames.
"""

from __future__ import annotations

import argparse
import ast
import difflib
from dataclasses import dataclass
from functools import lru_cache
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


def read_fast_scan_report(report_path: Path) -> str:
    """Read report metadata and its trailing C listing without loading the Low-P-code dump.

    The complete Ghidra Markdown report may be several hundred KiB because every instruction and P-code operation is
    included before the decompiled C section. The corpus ranking needs the short function header and the C listing;
    seeking backward to the final section avoids reading that unrelated middle for the common case. Tiny PUSH-only
    bodies retain the full report because ``ghidra_body_extent_mismatch`` relies on their Low-P-code instruction.
    """
    decompiled_heading = b"## Decompiled C"
    chunk_size = 64 * 1024

    def decode_report(data: bytes) -> str:
        return data.decode("utf-8", errors="replace").replace("\r\n", "\n").replace("\r", "\n")

    with report_path.open("rb") as stream:
        prefix = stream.read(4096)
        body_count = re.search(rb"(?m)^- \*\*Body address count:\*\* `(\d+)`\s*$", prefix)
        if body_count is None or int(body_count.group(1)) <= 2:
            stream.seek(0)
            return decode_report(stream.read())

        stream.seek(0, 2)
        position = stream.tell()
        later_chunks: list[bytes] = []
        right_boundary = b""
        while position > 0:
            chunk_start = max(0, position - chunk_size)
            stream.seek(chunk_start)
            chunk = stream.read(position - chunk_start)
            window = chunk + right_boundary
            heading_index = window.rfind(decompiled_heading)
            while heading_index >= 0:
                heading_end = heading_index + len(decompiled_heading)
                if heading_index > 0:
                    at_line_start = window[heading_index - 1] in b"\r\n"
                elif chunk_start == 0:
                    at_line_start = True
                else:
                    stream.seek(chunk_start - 1)
                    at_line_start = stream.read(1) in (b"\r", b"\n")
                followed_by_newline = window[heading_end : heading_end + 1] in (b"\r", b"\n")
                if at_line_start and followed_by_newline:
                    break
                heading_index = window.rfind(decompiled_heading, 0, heading_index)
            if heading_index >= 0 and heading_index < len(chunk):
                heading_offset = chunk_start + heading_index
                if heading_offset < len(prefix):
                    stream.seek(0)
                    return decode_report(stream.read())
                suffix = b"".join((chunk[heading_index:], *later_chunks))
                return decode_report(prefix + b"\n" + suffix)
            later_chunks.insert(0, chunk)
            right_boundary = (chunk + right_boundary)[: len(decompiled_heading) - 1]
            position = chunk_start

        stream.seek(0)
        return decode_report(stream.read())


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
    """Classify reports with failures or warnings relevant to Ghidra-vs-generated comparison."""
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


GHIDRA_COMPARISON_WARNING_STATUSES = frozenset(
    {
        "ghidra_unrecovered_control_flow",
        "ghidra_partial_resolution_warning",
        "ghidra_body_extent_mismatch",
    }
)


def ghidra_report_is_scoreable(status: str | None) -> bool:
    """Only reports without C output or with a true Ghidra failure lack a scoreable oracle."""
    return status not in {"missing_ghidra_code", "ghidra_decompilation_failed"}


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


def primitive_type_width(declaration: str) -> int | None:
    """Return a known x64 primitive or pointer width from a generated field declaration."""
    if "*" in declaration:
        return 8
    names = re.findall(r"[A-Za-z_]\w*", declaration)
    if not names:
        return None
    leaf = names[-1].lower()
    return {
        "bool": 1, "char": 1, "signed_char": 1, "unsigned_char": 1, "byte": 1, "uint8_t": 1,
        "undefined1": 1, "int1": 1, "uint1": 1,
        "short": 2, "ushort": 2, "word": 2, "uint16_t": 2,
        "undefined2": 2, "int2": 2, "uint2": 2,
        "int": 4, "uint": 4, "float": 4, "dword": 4, "uint32_t": 4,
        "undefined4": 4, "int4": 4, "uint4": 4,
        "double": 8, "longlong": 8, "ulonglong": 8, "qword": 8, "size_t": 8,
        "uint64_t": 8, "undefined8": 8, "int8": 8, "uint8": 8,
    }.get(leaf)


@lru_cache(maxsize=2)
def cached_verified_type_layouts(
    source_root: str,
) -> tuple[
    dict[str, int],
    dict[tuple[str, str], int],
    dict[tuple[str, str], int],
    dict[tuple[str, str], int],
]:
    """Index unique type sizes and offsets proven by matching declarations and static assertions.

    Each type header is read once per cached source root. Only bounded scalar maps are retained; full header text is
    released after each file is parsed.
    """
    class_data_root = Path(source_root) / "types" / "ghidra" / "classdatatypes"
    if not class_data_root.is_dir():
        return {}, {}, {}, {}

    assertion_pattern = re.compile(
        r"static_assert\s*\(\s*offsetof\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*,\s*"
        r"(?P<member>[^)]+?)\s*\)\s*==\s*(?P<offset>\d+)\s*,"
    )
    size_assertion_pattern = re.compile(
        r"static_assert\s*\(\s*sizeof\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\)\s*==\s*(?P<size>\d+)\s*,"
    )
    struct_pattern = re.compile(
        r"\bstruct(?:\s+alignas\s*\(\s*\d+\s*\))?\s+"
        r"(?P<type>[A-Za-z_]\w*)\s*\{(?P<body>[^{}]*)\}\s*;",
        re.DOTALL,
    )
    declaration_pattern = re.compile(
        r"(?P<member>[A-Za-z_]\w*(?:<[^<>]+>)?_data|[A-Za-z_]\w*)"
        r"\s*(?:\[[^\]]+\])?\s*$"
    )
    offset_comment_pattern = re.compile(r";\s*//\s*offset\s+(?P<offset>\d+)\b")
    type_leaf_pattern = re.compile(r"([A-Za-z_]\w*)\s*$")
    asserted_offsets: dict[tuple[str, str], set[int]] = {}
    asserted_sizes: dict[str, set[int]] = {}
    defined_structs: set[str] = set()
    verified_type_members: dict[tuple[str, str], set[int]] = {}
    outer_members: dict[tuple[str, str], set[int]] = {}
    data_fields: dict[tuple[str, str], set[int]] = {}
    data_field_widths: dict[tuple[str, str], set[int]] = {}

    for header in sorted(class_data_root.glob("types_*.h")):
        try:
            contents = header.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        for assertion in assertion_pattern.finditer(contents):
            key = (assertion.group("type").strip(), assertion.group("member").strip())
            asserted_offsets.setdefault(key, set()).add(int(assertion.group("offset")))
        for assertion in size_assertion_pattern.finditer(contents):
            asserted_sizes.setdefault(assertion.group("type"), set()).add(int(assertion.group("size")))

        for structure in struct_pattern.finditer(contents):
            type_name = structure.group("type")
            defined_structs.add(type_name)
            for line in structure.group("body").splitlines():
                offset_comment = offset_comment_pattern.search(line)
                if offset_comment is None:
                    continue
                declaration = line[: offset_comment.start()].strip()
                declared_offset = int(offset_comment.group("offset"))
                vtable_method = (
                    re.search(r"\*\s*(?P<member>vfunction\d+)\s*\)\s*\(", declaration)
                    if type_name.endswith("_vftable")
                    else None
                )
                if vtable_method is not None:
                    member_name = vtable_method.group("member")
                    if asserted_offsets.get((type_name, member_name)) == {declared_offset}:
                        verified_type_members.setdefault((type_name, member_name), set()).add(declared_offset)
                    continue
                member_match = declaration_pattern.search(declaration)
                if member_match is None:
                    continue
                member_name = member_match.group("member")
                if asserted_offsets.get((type_name, member_name)) != {declared_offset}:
                    continue
                verified_type_members.setdefault((type_name, member_name), set()).add(declared_offset)

                if type_name.endswith("_data") and re.fullmatch(
                    r"(?:field|offset)_0x[0-9A-Fa-f]+", member_name
                ):
                    suffix_offset = int(member_name.rsplit("0x", 1)[1], 16)
                    if suffix_offset == declared_offset:
                        data_fields.setdefault((type_name, member_name.lower()), set()).add(declared_offset)
                        declared_type = declaration[: member_match.start()].strip()
                        width = primitive_type_width(declared_type)
                        if width is not None:
                            data_field_widths.setdefault((type_name, member_name.lower()), set()).add(width)
                    continue

                if not member_name.endswith("_data"):
                    continue
                declared_type = declaration[: member_match.start()].rstrip().rstrip("*").rstrip()
                type_leaf = type_leaf_pattern.search(declared_type)
                if type_leaf is None or not type_leaf.group(1).endswith("_data"):
                    continue
                outer_members.setdefault((member_name, type_leaf.group(1)), set()).add(declared_offset)

    class_sizes = {
        type_name: next(iter(sizes))
        for type_name, sizes in asserted_sizes.items()
        if type_name in defined_structs and len(sizes) == 1
    }
    class_members = {
        key: next(iter(offsets))
        for key, offsets in verified_type_members.items()
        if len(offsets) == 1
    }
    verified: dict[tuple[str, str], set[int]] = {}
    verified_widths: dict[tuple[str, str], set[int]] = {}
    for (member_name, data_type), outer_offsets in outer_members.items():
        if len(outer_offsets) != 1:
            continue
        outer_offset = next(iter(outer_offsets))
        for (field_type, field_name), inner_offsets in data_fields.items():
            if field_type == data_type and len(inner_offsets) == 1:
                verified.setdefault((member_name, field_name), set()).add(
                    outer_offset + next(iter(inner_offsets))
                )
                field_widths = data_field_widths.get((field_type, field_name), set())
                if len(field_widths) == 1:
                    verified_widths.setdefault((member_name, field_name), set()).update(field_widths)
    nested_member_fields = {
        (member, field): next(iter(offsets))
        for (member, field), offsets in verified.items()
        if len(offsets) == 1
    }
    nested_member_field_widths = {
        (member, field): next(iter(widths))
        for (member, field), widths in verified_widths.items()
        if len(widths) == 1 and (member, field) in nested_member_fields
    }
    return class_sizes, class_members, nested_member_fields, nested_member_field_widths


def cached_verified_this_member_field_offsets(source_root: str) -> dict[tuple[str, str], int]:
    """Return the nested field-offset view of the shared verified type-header index."""
    return cached_verified_type_layouts(source_root)[2]


@lru_cache(maxsize=2)
def cached_verified_class_data_members_by_type(source_root: str) -> dict[str, dict[str, int]]:
    """Index only verified ``*_data`` members by class for bounded repeated `this`-layout lookups.

    The cache retains at most two source roots and one compact name/offset map for each verified class data member.
    This avoids rescanning the complete verified member table once per function during a full binary comparison.
    """
    _, class_members, _, _ = cached_verified_type_layouts(source_root)
    members_by_type: dict[str, dict[str, int]] = {}
    for (type_name, member_name), offset in class_members.items():
        if member_name.endswith("_data"):
            members_by_type.setdefault(type_name, {})[member_name] = offset
    return members_by_type


def verified_this_member_field_offsets(source_root: Path | None) -> dict[tuple[str, str], int] | None:
    """Return the bounded, verified nested-field map for a generated-source root, when available."""
    if source_root is None:
        return None
    return cached_verified_this_member_field_offsets(str(source_root.resolve()))


def verified_class_layout_name(
    class_name: str,
    class_sizes: dict[str, int],
    class_data_members: dict[str, dict[str, int]],
) -> str | None:
    """Resolve a simple Ghidra template class name to its statically verified generated type name."""
    if class_name in class_sizes or class_name in class_data_members:
        return class_name
    template = re.fullmatch(
        r"(?P<name>[A-Za-z_]\w*)\s*<\s*(?P<arguments>(?:[+-]?\d+|[A-Za-z_]\w*)"
        r"(?:\s*,\s*(?:[+-]?\d+|[A-Za-z_]\w*))*)\s*>",
        class_name,
    )
    if template is None:
        return None
    arguments = "_".join(argument.strip() for argument in template.group("arguments").split(","))
    candidate = f"{template.group('name')}_{arguments}_"
    return candidate if candidate in class_sizes or candidate in class_data_members else None


def verified_this_class_layout(
    source_root: Path | None, function_source: str
) -> tuple[int | None, dict[str, int]]:
    """Return the `this` class size and asserted member offsets from generated type headers."""
    if source_root is None or re.search(r"\*\s*this\b", function_source) is None:
        return None, {}
    function = extract_first_function(strip_preprocessor_lines(strip_comments(function_source)))
    signature = function.split("{", 1)[0]
    this_type = re.search(
        r"\b(?P<type>(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*(?:<[^<>]*>)?)\s*\*\s*this\b",
        signature,
    )
    if this_type is None:
        return None, {}
    class_name = this_type.group("type").rsplit("::", 1)[-1]
    source_root_key = str(source_root.resolve())
    class_sizes, _, _, _ = cached_verified_type_layouts(source_root_key)
    class_data_members = cached_verified_class_data_members_by_type(source_root_key)
    layout_name = verified_class_layout_name(class_name, class_sizes, class_data_members)
    if layout_name is None:
        return None, {}
    return class_sizes.get(layout_name), class_data_members.get(layout_name, {})


def verified_this_root_member_offsets(source_root: Path | None, function_source: str) -> dict[str, int]:
    """Return every asserted field offset of the root `this` type, not just its `*_data` members."""
    if source_root is None or re.search(r"\*\s*this\b", function_source) is None:
        return {}
    function = extract_first_function(strip_preprocessor_lines(strip_comments(function_source)))
    signature = function.split("{", 1)[0]
    this_type = re.search(
        r"\b(?P<type>(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*(?:<[^<>]*>)?)\s*\*\s*this\b",
        signature,
    )
    if this_type is None:
        return {}
    class_name = this_type.group("type").rsplit("::", 1)[-1]
    source_root_key = str(source_root.resolve())
    class_sizes, class_members, _, _ = cached_verified_type_layouts(source_root_key)
    class_data_members = cached_verified_class_data_members_by_type(source_root_key)
    layout_name = verified_class_layout_name(class_name, class_sizes, class_data_members)
    if layout_name is None or layout_name not in class_sizes:
        return {}
    return {
        member: offset
        for (owner, member), offset in class_members.items()
        if owner == layout_name
    }


def verified_direct_this_field_offsets(
    ghidra_source: str, generated_source: str, report_text: str, class_stride: int | None
) -> dict[str, int]:
    """Map synthetic direct Ghidra fields only when raw instructions and generated byte offsets agree."""
    if (
        re.search(
            r"\bthis\s*(?:\[\s*-?(?:0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*)?"
            r"(?:->|\.)\s*field_0x[0-9A-Fa-f]+\b",
            ghidra_source,
        ) is None
        or re.search(
            r"(?:\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*)?"
            r"this\s*\+\s*-?(?:0[xX][0-9A-Fa-f]+|[0-9]+)\b",
            generated_source,
        ) is None
    ):
        return {}
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return {}

    oracle_offsets: set[int] = set()
    for instruction in re.findall(r"(?m)^### `0x[^`]+` `([^`]+)`\s*$", low_pcode.group(1)):
        for memory_operand in re.finditer(
            r"\[\s*[A-Za-z][A-Za-z0-9]*\s*(?P<operator>[+-])\s*"
            r"(?P<offset>-?(?:0[xX][0-9A-Fa-f]+|[0-9]+))\s*\]",
            instruction,
        ):
            offset = int(memory_operand.group("offset"), 0)
            oracle_offsets.add(offset if memory_operand.group("operator") == "+" else -offset)

    generated_offsets = {
        int(match.group("offset"), 0)
        for match in re.finditer(
            r"(?:\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*)?this\s*\+\s*"
            r"(?P<offset>-?(?:0[xX][0-9A-Fa-f]+|[0-9]+))",
            generated,
        )
    }
    shared_offsets = oracle_offsets & generated_offsets
    if not shared_offsets:
        return {}

    verified: dict[str, int] = {}
    for field in re.findall(r"\bthis\s*->\s*(?P<field>field_0x[0-9A-Fa-f]+)\b", ghidra):
        offset = int(field.rsplit("0x", 1)[1], 16)
        if offset in shared_offsets:
            verified[field] = offset

    if class_stride is not None:
        for match in re.finditer(
            r"\bthis\s*\[\s*(?P<index>-?(?:0[xX][0-9A-Fa-f]+|[0-9]+))\s*\]"
            r"\s*\.\s*(?P<field>field_0x[0-9A-Fa-f]+)\b",
            ghidra,
        ):
            index = int(match.group("index"), 0)
            field_offset = int(match.group("field").rsplit("0x", 1)[1], 16)
            absolute_offset = index * class_stride + field_offset
            if absolute_offset in shared_offsets:
                verified[match.group("field")] = field_offset
    return verified


def _local_pointer_allocation_identity(source: str, variable: str) -> tuple[str, str] | None:
    """Return the exact direct `FUN_*` allocation assigned to one local pointer, when present."""
    assignment = re.compile(rf"\b{re.escape(variable)}\s*=\s*(?P<value>[^;]+);", re.IGNORECASE)
    call = re.compile(
        r"\b(?P<callee>(?:thunk_)?FUN_[0-9A-Fa-f]+)\s*\(\s*(?P<arguments>[^()]*)\s*\)\s*$",
        re.IGNORECASE,
    )
    for match in assignment.finditer(source):
        allocation = call.search(match.group("value"))
        if allocation is not None:
            arguments = re.sub(r"\s+", "", allocation.group("arguments")).casefold()
            return allocation.group("callee").casefold(), arguments
    return None


def _generated_scalar_pointer_alias_for_local(
    ghidra_source: str, ghidra_local: str, generated_source: str
) -> str | None:
    """Match differently named local pointers only when both receive one exact allocator result."""
    identity = _local_pointer_allocation_identity(ghidra_source, ghidra_local)
    if identity is None:
        return None
    declaration = re.compile(
        r"(?m)^\s*(?P<type>(?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)\s*\*\s*"
        r"(?P<name>[A-Za-z_]\w*)\s*;\s*$"
    )
    matches: list[str] = []
    for match in declaration.finditer(generated_source):
        name = match.group("name")
        if scalar_pointer_element_width(match.group("type") + " *" + name) != 8:
            continue
        if _local_pointer_allocation_identity(generated_source, name) == identity:
            matches.append(name)
    return matches[0] if len(matches) == 1 else None


def normalize_verified_local_class_pointer_accesses(
    ghidra_source: str, generated_source: str, source_root: Path | None
) -> tuple[str, str] | None:
    """Normalize raw scalar-pointer accesses only when a matching local class layout is asserted.

    Ghidra often renders a local class pointer as named ``*_data`` fields, while the generated body can
    temporarily hold the same address in an eight-byte scalar pointer and use scaled indexing or byte offsets.
    This converts both forms to width-tagged memory accesses only when the generated type headers assert the class,
    containing data-member, and primitive-field offsets and widths. Adjacent verified dword fields may combine to
    one qword load when the decompiled code explicitly assembles those two halves.
    """
    # Most functions have no typed Ghidra local-class field access. Probe the exact
    # local pointer and matching generated expression before parsing either function
    # body or opening the generated type-layout index.
    if source_root is None or "_data" not in ghidra_source:
        return None
    local_pointer_pattern = re.compile(
        r"(?m)^\s*(?P<class>(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)\s*\*\s*"
        r"(?P<name>[A-Za-z_]\w*)\s*;\s*$"
    )
    prechecked_generated_names: dict[str, str] = {}
    for local_probe in local_pointer_pattern.finditer(ghidra_source):
        local_name = local_probe.group("name")
        if re.search(rf"\b{re.escape(local_name)}\s*->\s*[A-Za-z_]\w*_data\b", ghidra_source) is None:
            continue
        generated_local_name = local_name
        same_name_pointer = re.search(
            rf"(?m)^\s*(?P<type>(?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)\s*\*\s*"
            rf"{re.escape(local_name)}\s*;\s*$",
            generated_source,
        )
        if same_name_pointer is None or scalar_pointer_element_width(
            same_name_pointer.group("type") + " *" + local_name
        ) != 8:
            generated_local_name = _generated_scalar_pointer_alias_for_local(
                ghidra_source, local_name, generated_source
            )
        if generated_local_name is None:
            continue
        if re.search(
            rf"\b{re.escape(generated_local_name)}\s*(?:\[\s*(?:0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]|"
            r"\+\s*(?:0[xX][0-9A-Fa-f]+|[0-9]+)\b)",
            generated_source,
        ) is not None:
            prechecked_generated_names[local_name] = generated_local_name
    if not prechecked_generated_names:
        return None
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None

    class_sizes, class_members, nested_fields, nested_widths = cached_verified_type_layouts(
        str(source_root.resolve())
    )
    local_pattern = local_pointer_pattern
    transformed_ghidra = ghidra
    transformed_generated = generated
    changed = False

    def c_integer(value: str) -> int:
        return int(value, 16) if value.lower().startswith("0x") else int(value, 10)

    for declaration in local_pattern.finditer(ghidra[ghidra_open + 1 :]):
        class_name = declaration.group("class").rsplit("::", 1)[-1]
        local = declaration.group("name")
        generated_local_name = prechecked_generated_names.get(local)
        if generated_local_name is None:
            continue
        if generated_local_name != local and _generated_scalar_pointer_alias_for_local(
            ghidra, local, generated
        ) != generated_local_name:
            continue
        class_size = class_sizes.get(class_name)
        if class_size is None:
            continue
        class_data_members = {
            member
            for (owner, member), _ in class_members.items()
            if owner == class_name and member.endswith("_data")
        }
        field_layout: dict[int, tuple[int, str, str]] = {}
        for member in class_data_members:
            for (nested_member, field), absolute_offset in nested_fields.items():
                width = nested_widths.get((nested_member, field))
                if nested_member != member or width is None or absolute_offset + width > class_size:
                    continue
                candidate = (width, member, field)
                previous = field_layout.get(absolute_offset)
                if previous is None:
                    field_layout[absolute_offset] = candidate
                elif previous != candidate:
                    field_layout.pop(absolute_offset, None)
        if not field_layout:
            continue

        generated_local = re.search(
            rf"(?m)^\s*(?P<type>(?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)"
            rf"\s*\*\s*{re.escape(generated_local_name)}\s*;\s*$",
            generated[generated_open + 1 :],
        )
        if generated_local is None or scalar_pointer_element_width(
            generated_local.group("type") + " *" + generated_local_name
        ) != 8:
            continue

        def verified_range_width(start: int, width: int) -> bool:
            end = start + width
            cursor = start
            while cursor < end:
                field = field_layout.get(cursor)
                if field is None or cursor + field[0] > end:
                    return False
                cursor += field[0]
            return cursor == end

        def memory(width: int, offset: int) -> str:
            return f"MEM{width}({local}, 0x{offset:X})"

        ghidra_body = transformed_ghidra[transformed_ghidra.find("{") + 1 :]
        generated_memory_accesses: set[tuple[int, int]] = set()
        generated_char_index = re.compile(
            rf"\(\s*char\s*\)\s*{re.escape(generated_local_name)}\s*"
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
        )
        char_index_spans: list[tuple[int, int]] = []
        for access in generated_char_index.finditer(generated):
            generated_memory_accesses.add((c_integer(access.group("index")) * 8, 1))
            char_index_spans.append(access.span())
        generated_qword_index = re.compile(
            rf"\b{re.escape(generated_local_name)}\s*"
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
        )
        for access in generated_qword_index.finditer(generated):
            if any(start <= access.start() < end for start, end in char_index_spans):
                continue
            generated_memory_accesses.add((c_integer(access.group("index")) * 8, 8))
        generated_raw_access = re.compile(
            rf"\*\s*\(\s*(?P<type>undefined[1248]|int[1248]|uint[1248]|char|short|ushort|int|uint|longlong|ulonglong|int8|uint8)"
            rf"\s*\*\s*\)\s*\(\s*\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*"
            rf"{re.escape(generated_local_name)}\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )
        for access in generated_raw_access.finditer(generated):
            width = primitive_type_width(access.group("type"))
            if width is not None:
                generated_memory_accesses.add((c_integer(access.group("offset")), width))

        # An explicit pointer cast on a verified field can access wider than that
        # field, including layout padding. Normalize it only when the generated
        # pointer performs a memory operation with the same exact offset and width.
        explicit_cast_accesses: set[tuple[int, int]] = set()
        typed_field_access = re.compile(
            rf"\*\s*\(\s*(?P<type>undefined[1248]|int[1248]|uint[1248]|char|short|ushort|int|uint|longlong|ulonglong|int8|uint8)"
            rf"\s*\*\s*\)\s*&\s*\(?\s*{re.escape(local)}\s*->\s*"
            r"(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*"
            r"(?P<field>(?:field|offset)_0x[0-9A-Fa-f]+)"
        )

        def replace_typed_field_access(match: re.Match[str]) -> str:
            member = match.group("member")
            field = match.group("field").lower()
            offset = nested_fields.get((member, field))
            width = primitive_type_width(match.group("type"))
            if (
                member not in class_data_members
                or offset is None
                or nested_widths.get((member, field)) is None
                or width is None
                or offset + width > class_size
                or (offset, width) not in generated_memory_accesses
            ):
                return match.group(0)
            explicit_cast_accesses.add((offset, width))
            return memory(width, offset)

        transformed_ghidra_body, typed_field_count = typed_field_access.subn(
            replace_typed_field_access, ghidra_body
        )
        if typed_field_count:
            transformed_ghidra = (
                transformed_ghidra[: transformed_ghidra.find("{") + 1] + transformed_ghidra_body
            )
            ghidra_body = transformed_ghidra_body
            changed = True
        field_access = re.compile(
            rf"\(?\s*{re.escape(local)}\s*->\s*(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*"
            r"(?P<field>(?:field|offset)_0x[0-9A-Fa-f]+)"
        )

        def replace_field(match: re.Match[str]) -> str:
            member = match.group("member")
            field = match.group("field").lower()
            offset = nested_fields.get((member, field))
            width = nested_widths.get((member, field))
            if member not in class_data_members or offset is None or width is None or not verified_range_width(offset, width):
                return match.group(0)
            return memory(width, offset)

        next_ghidra, field_count = field_access.subn(replace_field, ghidra_body)
        if field_count:
            transformed_ghidra = transformed_ghidra[: transformed_ghidra.find("{") + 1] + next_ghidra
            changed = True

        # A direct qword read from a data member is accepted only when the first eight bytes are asserted
        # as a contiguous pair of primitive fields in that class's verified layout.
        member_base_pattern = re.compile(
            rf"\*\s*\(\s*(?P<type>longlong|int8|uint8|ulonglong|undefined8)\s*\*\s*\)\s*&\s*"
            rf"{re.escape(local)}\s*->\s*(?P<member>[A-Za-z_]\w*_data)"
        )

        def replace_member_qword(match: re.Match[str]) -> str:
            member = match.group("member")
            member_offset = class_members.get((class_name, member))
            if member not in class_data_members or member_offset is None or not verified_range_width(member_offset, 8):
                return match.group(0)
            return memory(8, member_offset)

        transformed_ghidra, qword_count = member_base_pattern.subn(replace_member_qword, transformed_ghidra)
        changed = changed or qword_count > 0

        # Generated scalar indexing has an asserted eight-byte stride. Narrow casts can expose a one-byte
        # field from the low byte of that load; qword indexes must cover exactly eight asserted class bytes.
        generated_index = re.compile(
            rf"\(\s*char\s*\)\s*{re.escape(generated_local_name)}\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
        )

        def replace_char_index(match: re.Match[str]) -> str:
            offset = c_integer(match.group("index")) * 8
            return (
                memory(1, offset)
                if verified_range_width(offset, 1) or (offset, 1) in explicit_cast_accesses
                else match.group(0)
            )

        transformed_generated, index_count = generated_index.subn(replace_char_index, transformed_generated)
        changed = changed or index_count > 0

        qword_index = re.compile(
            rf"\b{re.escape(generated_local_name)}\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
        )

        def replace_qword_index(match: re.Match[str]) -> str:
            offset = c_integer(match.group("index")) * 8
            return (
                memory(8, offset)
                if verified_range_width(offset, 8) or (offset, 8) in explicit_cast_accesses
                else match.group(0)
            )

        transformed_generated, qword_index_count = qword_index.subn(replace_qword_index, transformed_generated)
        changed = changed or qword_index_count > 0

        raw_access = re.compile(
            rf"\*\s*\(\s*(?P<type>undefined[1248]|int[1248]|uint[1248]|char|short|ushort|int|uint|longlong|ulonglong|int8|uint8)"
            rf"\s*\*\s*\)\s*\(\s*\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*"
            rf"{re.escape(generated_local_name)}\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )

        def replace_raw_access(match: re.Match[str]) -> str:
            width = primitive_type_width(match.group("type"))
            offset = c_integer(match.group("offset"))
            return (
                memory(width, offset)
                if width is not None
                and (verified_range_width(offset, width) or (offset, width) in explicit_cast_accesses)
                else match.group(0)
            )

        transformed_generated, raw_count = raw_access.subn(replace_raw_access, transformed_generated)
        changed = changed or raw_count > 0

        # Match a Ghidra union temporary assembled from two adjacent, asserted dword fields to the
        # generated qword read, but only when the temporary has one remaining use.
        lane_pair = re.compile(
            r"(?P<name>[A-Za-z_]\w*)\._0_4_\s*=\s*MEM4\(\s*"
            rf"{re.escape(local)}\s*,\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*;\s*"
            r"(?P=name)\._4_4_\s*=\s*MEM4\(\s*"
            rf"{re.escape(local)}\s*,\s*(?P<next>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*;"
        )

        while True:
            lane_match = lane_pair.search(transformed_ghidra)
            if lane_match is None:
                break
            offset = c_integer(lane_match.group("offset"))
            next_offset = c_integer(lane_match.group("next"))
            name = lane_match.group("name")
            if next_offset != offset + 4 or not verified_range_width(offset, 8):
                break
            without_lanes = transformed_ghidra[: lane_match.start()] + transformed_ghidra[lane_match.end() :]
            remaining_uses = list(re.finditer(rf"\b{re.escape(name)}\b", without_lanes))
            if len(remaining_uses) != 1:
                break
            use = remaining_uses[0]
            transformed_ghidra = (
                without_lanes[: use.start()] + memory(8, offset) + without_lanes[use.end() :]
            )
            changed = True

    return (transformed_ghidra, transformed_generated) if changed else None


def normalize_this_memory_accesses(
    source: str,
    array_stride: int | None = None,
    verified_member_field_offsets: dict[tuple[str, str], int] | None = None,
    verified_this_class_member_offsets: dict[str, int] | None = None,
) -> str:
    """Canonicalize Ghidra class fields and generated raw offsets relative to the same `this` base.

    Ghidra usually models the virtual-table pointer as a separate member and starts its ``*_data`` record at
    object offset 8. ReCode may instead print a byte offset from the object pointer directly. These forms carry the
    same address; the comparator retains that address while hiding the field spelling and cast syntax.
    """

    def object_offset(member: str, field_name: str, field_offset: str) -> str | None:
        verified_class_member_offset = (verified_this_class_member_offsets or {}).get(member)
        if verified_class_member_offset is not None:
            return f"0x{verified_class_member_offset + int(field_offset, 16):X}"
        verified_offset = (verified_member_field_offsets or {}).get((member, field_name))
        if verified_offset is None and field_name.startswith("field_"):
            # Ghidra may call a byte-offset field ``field_0xNN`` while the generated
            # class-data record preserves the same offset as ``offset_0xNN``. Reuse
            # the latter only when its generated offsetof assertion was verified.
            verified_offset = (verified_member_field_offsets or {}).get(
                (member, f"offset_{field_name.removeprefix('field_')}")
            )
        if verified_offset is not None:
            return f"0x{verified_offset:X}"
        # A template-bearing member can represent a base subobject at a non-default offset. Keep it
        # unnormalized unless its generated layout has an explicit offsetof proof.
        if "<" in member:
            return None
        return f"0x{int(field_offset, 16) + 8:X}"

    def c_integer_literal(value: str) -> int:
        negative = value.startswith("-")
        unsigned = value[1:] if negative else value
        parsed = int(unsigned, 16) if unsigned.lower().startswith("0x") else int(unsigned, 10)
        return -parsed if negative else parsed

    def signed_hex_offset(value: int) -> str:
        return f"-0x{-value:X}" if value < 0 else f"0x{value:X}"

    def direct_class_field_offset(field: str) -> int | None:
        return (verified_this_class_member_offsets or {}).get(field)

    def direct_array_field_offset(index: str, field: str) -> int | None:
        member_offset = direct_class_field_offset(field)
        if member_offset is None:
            return None
        element_index = c_integer_literal(index)
        if element_index != 0 and array_stride is None:
            return None
        return element_index * (array_stride or 0) + member_offset

    def array_object_offset(index: str, member: str, field_name: str, field_offset: str) -> int:
        element_index = c_integer_literal(index)
        verified_class_member_offset = (verified_this_class_member_offsets or {}).get(member)
        if verified_class_member_offset is not None:
            return element_index * (array_stride or 0) + verified_class_member_offset + int(field_offset, 16)
        verified_offset = (verified_member_field_offsets or {}).get((member, field_name.lower()))
        if verified_offset is not None:
            return element_index * (array_stride or 0) + verified_offset
        return element_index * (array_stride or 0) + 8 + int(field_offset, 16)

    if array_stride is not None:
        ghidra_typed_array_field_subaccess = re.compile(
            r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*\(\s*(?:longlong|int8|signed_64)\s*\)\s*&\s*this\s*"
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*(?P<member>[A-Za-z_]\w*_data)\s*\.\s*"
            r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)\s*\+\s*"
            r"(?P<addend>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )
        source = ghidra_typed_array_field_subaccess.sub(
            lambda match: (
                f"MEM(this, 0x{array_object_offset(match.group('index'), match.group('member'), 'offset_0x' + match.group('offset'), match.group('offset')) + c_integer_literal(match.group('addend')):X})"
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
            r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*"
            r"(?P<field>(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+))"
        )
        source = ghidra_typed_array_field.sub(
            lambda match: (
                f"MEM(this, 0x{array_object_offset(match.group('index'), match.group('member'), match.group('field'), match.group('offset')):X})"
            ),
            source,
        )
        ghidra_array_field = re.compile(
            r"\(?\s*this\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*"
            r"(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*(?P<field>(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+))"
        )
        source = ghidra_array_field.sub(
            lambda match: (
                f"MEM(this, 0x{array_object_offset(match.group('index'), match.group('member'), match.group('field'), match.group('offset')):X})"
            ),
            source,
        )
        source = re.sub(
            r"\bthis\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*\.\s*vftablePtr\b",
            lambda match: f"MEM(this, 0x{c_integer_literal(match.group('index')) * array_stride:X})",
            source,
        )

    # A direct Ghidra `this` type stores fields at the asserted class offsets. ReCode may express
    # the same access as raw byte arithmetic, so use the generated `offsetof` proofs to align them.
    direct_index = r"-?(?:0[xX][0-9A-Fa-f]+|[0-9]+)"
    direct_field = r"(?:field|offset)_0x[0-9A-Fa-f]+"
    direct_array_typed_field = re.compile(
        r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*&\s*this\s*"
        rf"\[\s*(?P<index>{direct_index})\s*\]\s*\.\s*(?P<field>{direct_field})"
    )

    def normalize_direct_array_memory(match: re.Match[str]) -> str:
        offset = direct_array_field_offset(match.group("index"), match.group("field"))
        return match.group(0) if offset is None else f"MEM(this, {signed_hex_offset(offset)})"

    source = direct_array_typed_field.sub(normalize_direct_array_memory, source)
    direct_array_address = re.compile(
        rf"&\s*this\s*\[\s*(?P<index>{direct_index})\s*\]\s*\.\s*"
        rf"(?P<field>{direct_field})"
    )

    def normalize_direct_array_address(match: re.Match[str]) -> str:
        offset = direct_array_field_offset(match.group("index"), match.group("field"))
        return match.group(0) if offset is None else f"PTR(this, {signed_hex_offset(offset)})"

    source = direct_array_address.sub(normalize_direct_array_address, source)
    direct_array_value = re.compile(
        rf"\bthis\s*\[\s*(?P<index>{direct_index})\s*\]\s*\.\s*(?P<field>{direct_field})\b"
    )
    source = direct_array_value.sub(normalize_direct_array_memory, source)

    ghidra_typed_field = re.compile(
        r"\*\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\*\s*\)\s*&\s*"
        r"\(\s*this\s*->\s*(?P<member>[A-Za-z_]\w*(?:<[^<>]+>)?_data)\s*\)\s*\.\s*"
        r"(?P<field>(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+))"
    )
    def normalize_typed_field(match: re.Match[str]) -> str:
        offset = object_offset(match.group("member"), match.group("field").lower(), match.group("offset"))
        return match.group(0) if offset is None else f"MEM(this, {offset})"

    source = ghidra_typed_field.sub(normalize_typed_field, source)

    ghidra_verified_field_address = re.compile(
        r"&\s*\(?\s*this\s*->\s*(?P<member>[A-Za-z_]\w*(?:<[^<>]+>)?_data)\s*\)?\s*\.\s*"
        r"(?P<field>(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+))"
    )

    def normalize_verified_field_address(match: re.Match[str]) -> str:
        offset = object_offset(match.group("member"), match.group("field").lower(), match.group("offset"))
        if offset is None:
            return match.group(0)
        return f"PTR(this, {offset})"

    source = ghidra_verified_field_address.sub(normalize_verified_field_address, source)

    ghidra_field = re.compile(
        r"\(\s*this\s*->\s*(?P<member>[A-Za-z_]\w*(?:<[^<>]+>)?_data)\s*\)\s*\.\s*"
        r"(?P<field>(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+))"
    )
    def normalize_field(match: re.Match[str]) -> str:
        offset = object_offset(match.group("member"), match.group("field").lower(), match.group("offset"))
        return match.group(0) if offset is None else f"MEM(this, {offset})"

    source = ghidra_field.sub(normalize_field, source)

    direct_typed_field = re.compile(
        r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*&\s*this\s*->\s*"
        rf"(?P<field>{direct_field})"
    )
    source = direct_typed_field.sub(
        lambda match: (
            f"MEM(this, {signed_hex_offset(offset)})"
            if (offset := direct_class_field_offset(match.group("field"))) is not None
            else match.group(0)
        ),
        source,
    )
    direct_field_address = re.compile(rf"&\s*this\s*->\s*(?P<field>{direct_field})")
    source = direct_field_address.sub(
        lambda match: (
            f"PTR(this, {signed_hex_offset(offset)})"
            if (offset := direct_class_field_offset(match.group("field"))) is not None
            else match.group(0)
        ),
        source,
    )
    direct_field_value = re.compile(rf"\bthis\s*->\s*(?P<field>{direct_field})\b")
    source = direct_field_value.sub(
        lambda match: (
            f"MEM(this, {signed_hex_offset(offset)})"
            if (offset := direct_class_field_offset(match.group("field"))) is not None
            else match.group(0)
        ),
        source,
    )

    generated_raw_access = re.compile(
        r"\*\s*\(\s*[A-Za-z_]\w*\s*(?:\*\s*)+\)\s*\(\s*"
        r"\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*"
        r"(?P<offset>-?(?:0[xX][0-9A-Fa-f]+|[0-9]+))\s*\)"
    )
    source = generated_raw_access.sub(
        lambda match: f"MEM(this, {match.group('offset')})", source
    )

    if verified_member_field_offsets:
        generated_raw_pointer = re.compile(
            r"\(\s*(?:undefined[1248]|int[1248]|uint[1248]|int8|uint8|longlong|ulonglong|void)\s*\*\s*\)\s*"
            r"\(\s*\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*"
            r"(?P<offset>-?(?:0[xX][0-9A-Fa-f]+|[0-9]+))\s*\)"
        )
        source = generated_raw_pointer.sub(
            lambda match: f"PTR(this, {signed_hex_offset(int(match.group('offset'), 0))})", source
        )

    if verified_member_field_offsets or verified_this_class_member_offsets:
        generated_this_call_address = re.compile(
            r"(?P<open>[(,]\s*)\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*"
            r"(?P<offset>-?(?:0[xX][0-9A-Fa-f]+|[0-9]+))(?=\s*[,)])"
        )
        source = generated_this_call_address.sub(
            lambda match: f"{match.group('open')}PTR(this, {signed_hex_offset(int(match.group('offset'), 0))})",
            source,
        )

    ghidra_field_subaccess = re.compile(
        r"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*\(\s*"
        r"\(\s*(?:longlong|int8|signed_64)\s*\)\s*"
        r"(?:&\s*MEM\s*\(\s*this\s*,\s*|PTR\s*\(\s*this\s*,\s*)"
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
    index_literal = r"(?:0[xX][0-9A-Fa-f]+|[0-9]+)"

    def parse_index(index: str) -> int:
        return int(index, 16) if index.lower().startswith("0x") else int(index)

    fields = [
        (parse_index(index), 8 + int(offset, 16))
        for index, offset in re.findall(
            rf"\b{root}\s*\[\s*({index_literal})\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\.\s*"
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
        (parse_index(index), 8)
        for index in re.findall(
            rf"\b{root}\s*\[\s*({index_literal})\s*\]\s*\.\s*[A-Za-z_]\w*_data\b(?!\s*\)?\s*\.)",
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
    index_literal = r"(?:0[xX][0-9A-Fa-f]+|[0-9]+)"

    def member_offset(index: str, offset: str) -> int:
        index_value = int(index, 16) if index.lower().startswith("0x") else int(index)
        return index_value * stride + 8 + int(offset, 16)

    def memory(index: str, offset: str, original: str) -> str:
        absolute_offset = member_offset(index, offset)
        if confirmed_offsets is not None and absolute_offset not in confirmed_offsets:
            return original
        return f"MEM({parameter}, 0x{absolute_offset:X})"

    ghidra_typed_array_field = re.compile(
        rf"\*\s*\(\s*[A-Za-z_]\w*\s*\*\s*\)\s*&\s*\(?\s*{root}\s*"
        rf"\[\s*(?P<index>{index_literal})\s*\]\s*\.\s*[A-Za-z_]\w*_data\s*\)?\s*\.\s*"
        r"(?:field|offset)_0x(?P<offset>[0-9A-Fa-f]+)"
    )
    source = ghidra_typed_array_field.sub(
        lambda match: memory(match.group("index"), match.group("offset"), match.group(0)), source
    )
    ghidra_typed_array_address = re.compile(
        rf"&\s*\(?\s*{root}\s*\[\s*(?P<index>{index_literal})\s*\]\s*\.\s*"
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


def function_parameter_type_tokens(prefix: str) -> tuple[tuple[str, ...], ...] | None:
    """Return canonical types for simple named parameters, rejecting nested declarators."""
    chunks = parameter_chunks(prefix)
    if chunks == ["void"]:
        return ()
    result: list[tuple[str, ...]] = []
    for chunk in chunks:
        if not chunk or any(token in chunk for token in "()[]"):
            return None
        identifiers = list(re.finditer(r"(?<![A-Za-z0-9_])[A-Za-z_]\w*(?![A-Za-z0-9_])", chunk))
        if not identifiers:
            return None
        name = identifiers[-1]
        type_text = (chunk[: name.start()] + chunk[name.end() :]).strip()
        if not type_text:
            return None
        result.append(tuple(canonicalize(type_text)))
    return tuple(result)


@lru_cache(maxsize=2)
def cached_verified_pointer_struct_layouts(
    source_root: str,
) -> tuple[dict[str, str], dict[str, tuple[int, dict[str, int]]]]:
    """Index pointer aliases and struct offsets confirmed by generated static assertions.

    This deliberately excludes the large class-data type tree, whose specialized layouts are indexed separately.
    The remaining Ghidra type headers form a small ABI type set in current projects and are read once per source root.
    """
    type_root = Path(source_root) / "types" / "ghidra"
    if not type_root.is_dir():
        return {}, {}

    alias_pattern = re.compile(r"\busing\s+(?P<alias>[A-Za-z_]\w*)\s*=\s*(?P<target>[^;]+);", re.DOTALL)
    offset_assertion_pattern = re.compile(
        r"static_assert\s*\(\s*offsetof\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*,\s*"
        r"(?P<member>[^)]+?)\s*\)\s*==\s*(?P<offset>\d+)\s*,"
    )
    size_assertion_pattern = re.compile(
        r"static_assert\s*\(\s*sizeof\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\)\s*==\s*(?P<size>\d+)\s*,"
    )
    struct_pattern = re.compile(
        r"\bstruct(?:\s+alignas\s*\(\s*\d+\s*\))?\s+"
        r"(?P<type>[A-Za-z_]\w*)\s*\{(?P<body>[^{}]*)\}\s*;",
        re.DOTALL,
    )
    offset_comment_pattern = re.compile(r";\s*//\s*offset\s+(?P<offset>\d+)\b")
    member_pattern = re.compile(r"(?P<member>[A-Za-z_]\w*)\s*(?:\[[^\]]+\])?\s*$")

    alias_definitions: dict[str, set[str]] = {}
    struct_definitions: dict[str, set[tuple[int, tuple[tuple[str, int], ...]]]] = {}
    for header in type_root.rglob("*.h"):
        if "classdatatypes" in header.parts:
            continue
        try:
            contents = header.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue

        for alias in alias_pattern.finditer(contents):
            alias_definitions.setdefault(alias.group("alias"), set()).add(
                " ".join(alias.group("target").split())
            )
        asserted_offsets: dict[tuple[str, str], set[int]] = {}
        asserted_sizes: dict[str, set[int]] = {}
        for assertion in offset_assertion_pattern.finditer(contents):
            key = (assertion.group("type").strip(), assertion.group("member").strip())
            asserted_offsets.setdefault(key, set()).add(int(assertion.group("offset")))
        for assertion in size_assertion_pattern.finditer(contents):
            asserted_sizes.setdefault(assertion.group("type").strip(), set()).add(
                int(assertion.group("size"))
            )

        for structure in struct_pattern.finditer(contents):
            type_name = structure.group("type")
            sizes = asserted_sizes.get(type_name, set())
            if len(sizes) != 1:
                continue
            fields: dict[str, int] = {}
            for line in structure.group("body").splitlines():
                offset_comment = offset_comment_pattern.search(line)
                if offset_comment is None:
                    continue
                declaration = line[: offset_comment.start()].strip()
                member_match = member_pattern.search(declaration)
                if member_match is None:
                    continue
                member = member_match.group("member")
                offsets = asserted_offsets.get((type_name, member), set())
                if len(offsets) == 1 and next(iter(offsets)) == int(offset_comment.group("offset")):
                    fields[member] = next(iter(offsets))
            if fields:
                struct_definitions.setdefault(type_name, set()).add(
                    (next(iter(sizes)), tuple(sorted(fields.items())))
                )

    aliases = {
        alias: next(iter(targets))
        for alias, targets in alias_definitions.items()
        if len(targets) == 1
    }
    layouts = {
        type_name: (next(iter(definitions))[0], dict(next(iter(definitions))[1]))
        for type_name, definitions in struct_definitions.items()
        if len(definitions) == 1
    }
    return aliases, layouts


def _verified_struct_pointer_layout(
    declaration: str,
    aliases: dict[str, str],
    layouts: dict[str, tuple[int, dict[str, int]]],
) -> tuple[str, int, dict[str, int]] | None:
    """Resolve a simple pointer alias to a uniquely verified struct layout."""
    identifiers = [
        name for name in re.findall(r"[A-Za-z_]\w*", declaration)
        if name not in {"const", "volatile", "struct", "class", "typename"}
    ]
    if not identifiers:
        return None
    candidate = identifiers[-1]
    pointer = "*" in declaration
    visited: set[str] = set()
    while candidate in aliases and candidate not in visited:
        visited.add(candidate)
        target = aliases[candidate]
        pointer = pointer or "*" in target
        target_identifiers = [
            name for name in re.findall(r"[A-Za-z_]\w*", target)
            if name not in {"const", "volatile", "struct", "class", "typename"}
        ]
        if not target_identifiers:
            return None
        candidate = target_identifiers[-1]
    layout = layouts.get(candidate)
    if not pointer or layout is None:
        return None
    return candidate, layout[0], layout[1]


def normalize_verified_struct_pointer_accesses(
    ghidra_source: str,
    generated_source: str,
    source_root: Path | None,
) -> tuple[str, str] | None:
    """Normalize typed struct fields and equivalent byte offsets only when headers prove the layout.

    The Ghidra signature supplies the struct pointer type. Its generated ABI header must contain matching size and
    field-offset static assertions, and the native output must access the same confirmed offsets through a casted
    byte-address expression. Unverified fields and offsets are left untouched.
    """
    # This normalizer bridges non-`this` typed Ghidra pointer parameters to raw
    # generated pointer offsets/dereferences. Match the same parameter on both sides
    # before extracting functions or loading type headers.
    if source_root is None:
        return None
    member_probe = re.search(
        r"\b(?P<parameter>(?!this\b)[A-Za-z_]\w*)\s*"
        r"(?:\[\s*(?:0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*)?(?:\.|->)\s*[A-Za-z_]\w*",
        ghidra_source,
    )
    if member_probe is None:
        return None
    parameter_probe = re.escape(member_probe.group("parameter"))
    if not (
        re.search(
            rf"\b{parameter_probe}\s*\+\s*(?:0[xX][0-9A-Fa-f]+|[0-9]+)\b",
            generated_source,
        )
        or re.search(rf"\*\s*{parameter_probe}\b", generated_source)
    ):
        return None
    aliases, layouts = cached_verified_pointer_struct_layouts(str(source_root.resolve()))
    if not aliases or not layouts:
        return None

    def clean_function(source: str) -> str:
        return extract_first_function(strip_preprocessor_lines(strip_comments(source)))

    ghidra = clean_function(ghidra_source)
    generated = clean_function(generated_source)
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None

    parameter_declarations: list[tuple[str, str]] = []
    typed_parameters: dict[str, tuple[str, int, dict[str, int]]] = {}
    for chunk in parameter_chunks(ghidra[:ghidra_open]):
        names = parameter_names("void (" + chunk + ")")
        if len(names) != 1:
            continue
        parameter = names[0]
        if parameter == "this":
            # Class-member offsets have a dedicated normalizer below. Treating the
            # implicit receiver as an ordinary struct pointer rewrites its nested
            # `*_data` accesses twice and can move fields to the wrong byte offsets.
            continue
        declaration = chunk[: chunk.rfind(parameter)].strip()
        parameter_declarations.append((parameter, declaration))
        layout = _verified_struct_pointer_layout(declaration, aliases, layouts)
        if layout is not None:
            typed_parameters[parameter] = layout
    verified_layouts = dict(layouts)
    if len(typed_parameters) < len(parameter_declarations):
        class_sizes, class_members, _, _ = cached_verified_type_layouts(str(source_root.resolve()))
        class_fields: dict[str, dict[str, int]] = {}
        for (type_name, member_name), offset in class_members.items():
            class_fields.setdefault(type_name, {})[member_name] = offset
        class_layouts = {
            type_name: (size, class_fields[type_name])
            for type_name, size in class_sizes.items()
            if type_name in class_fields
        }
        for type_name, class_layout in class_layouts.items():
            existing_layout = verified_layouts.get(type_name)
            if existing_layout is None:
                verified_layouts[type_name] = class_layout
            elif existing_layout != class_layout:
                verified_layouts.pop(type_name, None)
        for parameter, declaration in parameter_declarations:
            if parameter in typed_parameters:
                continue
            layout = _verified_struct_pointer_layout(declaration, aliases, verified_layouts)
            if layout is not None:
                typed_parameters[parameter] = layout
    if not typed_parameters:
        return None

    memory_offsets: dict[str, set[int]] = {parameter: set() for parameter in typed_parameters}
    address_offsets: dict[str, set[int]] = {parameter: set() for parameter in typed_parameters}
    field_pattern_template = (
        r"(?P<address>&\s*)?\b{parameter}\b\s*(?:"
        r"\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*(?:\.|->)\s*|"
        r"(?:\.|->)\s*)(?P<field>[A-Za-z_]\w*)"
    )
    normalized_ghidra = ghidra
    for parameter, (type_name, stride, fields) in typed_parameters.items():
        pattern = re.compile(field_pattern_template.format(parameter=re.escape(parameter)))

        def replace_field(match: re.Match[str]) -> str:
            field_offset = fields.get(match.group("field"))
            if field_offset is None:
                return match.group(0)
            index_text = match.group("index")
            index = (
                int(index_text, 16) if index_text and index_text.lower().startswith("0x")
                else int(index_text, 10) if index_text else 0
            )
            offset = index * stride + field_offset
            if offset > 0x1000000:
                return match.group(0)
            address = bool(match.group("address"))
            (address_offsets if address else memory_offsets)[parameter].add(offset)
            return f"{'ADDR' if address else 'MEM'}({parameter}, 0x{offset:X})"

        normalized_ghidra = pattern.sub(replace_field, normalized_ghidra)

        pointer_add = re.compile(
            rf"\b{re.escape(parameter)}\s*\+\s*"
            r"(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\b"
        )

        def replace_pointer_add(match: re.Match[str]) -> str:
            index_text = match.group("index")
            index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
            offset = index * stride
            if offset > 0x1000000:
                return match.group(0)
            address_offsets[parameter].add(offset)
            return f"ADDR({parameter}, 0x{offset:X})"

        normalized_ghidra = pointer_add.sub(replace_pointer_add, normalized_ghidra)

        dereferenced_address = re.compile(
            rf"\*\s*\([^)]*\*\s*\)\s*ADDR\(\s*{re.escape(parameter)}\s*,\s*"
            r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
        )

        def replace_dereferenced_address(match: re.Match[str]) -> str:
            offset_text = match.group("offset")
            offset = int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)
            address_offsets[parameter].discard(offset)
            memory_offsets[parameter].add(offset)
            return f"MEM({parameter}, 0x{offset:X})"

        normalized_ghidra = dereferenced_address.sub(replace_dereferenced_address, normalized_ghidra)

    normalized_generated = generated
    generated_match_count = 0
    for parameter in typed_parameters:
        allowed_memory = memory_offsets[parameter]
        if allowed_memory:
            dereference_pattern = re.compile(
                r"\*\s*\([^)]*\*\s*\)\s*\(\s*"
                rf"(?:\(\s*[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*\s*\)\s*)?{re.escape(parameter)}"
                r"\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)"
                r"\s*\)"
            )

            def replace_dereference(match: re.Match[str]) -> str:
                offset_text = match.group("offset")
                offset = int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)
                if offset not in allowed_memory:
                    return match.group(0)
                nonlocal generated_match_count
                generated_match_count += 1
                return f"MEM({parameter}, 0x{offset:X})"

            normalized_generated = dereference_pattern.sub(replace_dereference, normalized_generated)

            if 0 in allowed_memory:
                direct_dereference = re.compile(
                    rf"(?<![\w)])\*\s*{re.escape(parameter)}\b(?!\s*\[)"
                )

                def replace_direct_dereference(match: re.Match[str]) -> str:
                    nonlocal generated_match_count
                    generated_match_count += 1
                    return f"MEM({parameter}, 0x0)"

                normalized_generated = direct_dereference.sub(
                    replace_direct_dereference, normalized_generated
                )

        allowed_addresses = address_offsets[parameter]
        if allowed_addresses:
            address_pattern = re.compile(
                rf"\b{re.escape(parameter)}\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\b"
            )

            def replace_address(match: re.Match[str]) -> str:
                offset_text = match.group("offset")
                offset = int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)
                if offset not in allowed_addresses:
                    return match.group(0)
                nonlocal generated_match_count
                generated_match_count += 1
                return f"ADDR({parameter}, 0x{offset:X})"

            normalized_generated = address_pattern.sub(replace_address, normalized_generated)

    if generated_match_count == 0:
        return None

    def normalize_signature_parameter(source: str, parameter: str) -> str:
        opening = source.find("{")
        bounds = function_parameter_bounds(source[:opening]) if opening >= 0 else None
        if bounds is None:
            return source
        open_paren, close_paren = bounds
        chunks = parameter_chunks(source[:opening])
        changed = False
        for index, chunk in enumerate(chunks):
            names = parameter_names("void (" + chunk + ")")
            if names == [parameter]:
                chunks[index] = f"VERIFIED_STRUCT_POINTER {parameter}"
                changed = True
        if not changed:
            return source
        return source[: open_paren + 1] + ", ".join(chunks) + source[close_paren:]

    def signature_return_type(source: str) -> tuple[str, int, int] | None:
        opening = source.find("{")
        bounds = function_parameter_bounds(source[:opening]) if opening >= 0 else None
        if bounds is None:
            return None
        open_paren, _ = bounds
        prefix = source[:open_paren]
        identifiers = list(re.finditer(r"[A-Za-z_]\w*", prefix))
        if not identifiers:
            return None
        function_name = identifiers[-1]
        return prefix[: function_name.start()].strip(), function_name.start(), function_name.end()

    def returns_parameter(source: str, parameter: str) -> bool:
        body_open = source.find("{")
        body_close = source.rfind("}")
        if body_open < 0 or body_close < body_open:
            return False
        return re.search(
            rf"\breturn\s+\(?\s*{re.escape(parameter)}\s*\)?\s*;",
            source[body_open + 1 : body_close],
        ) is not None

    def normalize_verified_return_pointer(
        ghidra_source_text: str, generated_source_text: str, parameter: str
    ) -> tuple[str, str]:
        ghidra_return = signature_return_type(ghidra_source_text)
        generated_return = signature_return_type(generated_source_text)
        if ghidra_return is None or generated_return is None:
            return ghidra_source_text, generated_source_text
        oracle_layout = _verified_struct_pointer_layout(ghidra_return[0], aliases, verified_layouts)
        if oracle_layout is None or oracle_layout[0] != typed_parameters[parameter][0]:
            return ghidra_source_text, generated_source_text
        if "*" not in generated_return[0]:
            return ghidra_source_text, generated_source_text
        if not returns_parameter(ghidra_source_text, parameter) or not returns_parameter(generated_source_text, parameter):
            return ghidra_source_text, generated_source_text

        def replace_return(source: str, location: tuple[str, int, int]) -> str:
            return_prefix, name_start, _ = location
            conventions = re.findall(
                r"\b__(?:thiscall|cdecl|stdcall|fastcall|vectorcall)\b", return_prefix
            )
            canonical_return = "VERIFIED_STRUCT_POINTER"
            if conventions:
                canonical_return += " " + " ".join(conventions)
            return source[:name_start] + canonical_return + " " + source[name_start:]

        return (
            replace_return(ghidra_source_text, ghidra_return),
            replace_return(generated_source_text, generated_return),
        )

    matched_parameters = {
        parameter
        for parameter in typed_parameters
        if any(offsets for offsets in (memory_offsets[parameter], address_offsets[parameter]))
    }
    for parameter in matched_parameters:
        normalized_ghidra = normalize_signature_parameter(normalized_ghidra, parameter)
        normalized_generated = normalize_signature_parameter(normalized_generated, parameter)
        normalized_ghidra, normalized_generated = normalize_verified_return_pointer(
            normalized_ghidra, normalized_generated, parameter
        )

    zero_cast = re.compile(
        r"\(\s*(?:const\s+)?[A-Za-z_]\w*(?:(?:::|\.)[A-Za-z_]\w*)*\s*\)\s*"
        r"(?:0[xX]0+|0+)(?:[uUlL]*)\b"
    )
    normalized_ghidra = zero_cast.sub("0", normalized_ghidra)
    normalized_generated = zero_cast.sub("0", normalized_generated)
    return normalized_ghidra, normalized_generated


def normalize_verified_parameter_class_data_accesses(
    ghidra_source: str,
    generated_source: str,
    source_root: Path | None,
) -> tuple[str, str] | None:
    """Align nested class-data fields with raw parameter offsets proven by generated type layouts.

    The class's ``*_data`` member offset and size come from generated static assertions. Nested field offsets and widths
    are used when asserted too; Ghidra's ``field_0xNN`` fallback names are accepted only when the exact cast width and
    final object offset are also present in the generated memory operations.
    """
    if source_root is None or "_data" not in ghidra_source or " + 0x" not in generated_source:
        return None
    if re.search(r"\b[A-Za-z_]\w*\s*->\s*[A-Za-z_]\w*_data\b", ghidra_source) is None:
        return None
    if re.search(r"\*\s*\(\s*(?:undefined[1248]|u?int[1248])\s*\*\s*\)", generated_source) is None:
        return None

    class_sizes, class_members, nested_fields, nested_widths = cached_verified_type_layouts(
        str(source_root.resolve())
    )
    if not class_sizes or not class_members:
        return None

    def clean_function(source: str) -> str:
        return extract_first_function(strip_preprocessor_lines(strip_comments(source)))

    ghidra = clean_function(ghidra_source)
    generated = clean_function(generated_source)
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None

    field_name = r"(?:field|offset)_0x[0-9A-Fa-f]+"
    primitive = r"(?:undefined[1248]|u?int[1248]|char|short|ushort|int|uint|longlong|ulonglong|int8|uint8)"
    pointer_parameters: list[tuple[str, str]] = []
    for chunk in parameter_chunks(ghidra[:ghidra_open]):
        names = parameter_names("void (" + chunk + ")")
        if len(names) != 1:
            continue
        parameter = names[0]
        declaration = chunk[: chunk.rfind(parameter)].strip()
        class_type_match = re.search(r"((?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)\s*\*\s*$", declaration)
        if class_type_match is None:
            continue
        class_name = class_type_match.group(1).rsplit("::", 1)[-1]
        if class_name in class_sizes:
            pointer_parameters.append((parameter, class_name))
    if not pointer_parameters:
        return None

    generated_access = re.compile(
        rf"\*\s*\(\s*(?P<type>{primitive})\s*\*\s*\)\s*\(\s*\(\s*"
        rf"(?:int8|longlong|signed_64|int64_t)\s*\)\s*(?P<parameter>[A-Za-z_]\w*)\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)",
        re.IGNORECASE,
    )

    def integer(value: str) -> int:
        return int(value, 16) if value.lower().startswith("0x") else int(value, 10)

    def replace_for_parameter(parameter: str, class_name: str) -> tuple[str, str, bool]:
        class_size = class_sizes[class_name]
        generated_rows: list[tuple[re.Match[str], tuple[int, int]]] = []
        for match in generated_access.finditer(generated):
            if match.group("parameter") != parameter:
                continue
            width = primitive_type_width(match.group("type"))
            offset = integer(match.group("offset"))
            if width is not None and 0 <= offset <= class_size and offset + width <= class_size:
                generated_rows.append((match, (offset, width)))
        generated_counts = Counter(key for _, key in generated_rows)
        if not generated_rows:
            return ghidra, generated, False

        def object_field_offset(member: str, field: str) -> int | None:
            member_offset = class_members.get((class_name, member))
            if member_offset is None:
                return None
            verified_offset = nested_fields.get((member, field.lower()))
            if verified_offset is not None:
                return verified_offset
            suffix = re.fullmatch(r"(?:field|offset)_0x([0-9A-Fa-f]+)", field, re.IGNORECASE)
            return member_offset + int(suffix.group(1), 16) if suffix is not None else None

        explicit_pattern = re.compile(
            rf"\*\s*\(\s*(?P<type>{primitive})\s*\*\s*\)\s*&\s*\(?\s*"
            rf"{re.escape(parameter)}\s*->\s*(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*"
            rf"(?P<field>{field_name})",
            re.IGNORECASE,
        )
        regular_pattern = re.compile(
            rf"\(?\s*{re.escape(parameter)}\s*->\s*(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*"
            rf"(?P<field>{field_name})\b",
            re.IGNORECASE,
        )

        ghidra_rows: list[tuple[re.Match[str], tuple[int, int]]] = []
        explicit_spans: set[tuple[int, int]] = set()
        for match in explicit_pattern.finditer(ghidra):
            offset = object_field_offset(match.group("member"), match.group("field"))
            width = primitive_type_width(match.group("type"))
            if width is None or offset is None or offset < 0 or offset + width > class_size:
                continue
            key = (offset, width)
            if generated_counts.get(key, 0) > 0:
                ghidra_rows.append((match, key))
                explicit_spans.add(match.span())

        for match in regular_pattern.finditer(ghidra):
            if any(start <= match.start() < end for start, end in explicit_spans):
                continue
            field_key = (match.group("member"), match.group("field").lower())
            offset = object_field_offset(*field_key)
            width = nested_widths.get(field_key)
            if width is None or offset is None or offset < 0 or offset + width > class_size:
                continue
            key = (offset, width)
            if generated_counts.get(key, 0) > 0:
                ghidra_rows.append((match, key))

        ghidra_counts = Counter(key for _, key in ghidra_rows)
        paired_keys = {
            key for key, count in ghidra_counts.items() if count > 0 and generated_counts.get(key) == count
        }
        if not paired_keys:
            return ghidra, generated, False

        ghidra_replacements = {
            match.span(): f"MEM{key[1]}({parameter}, 0x{key[0]:X})"
            for match, key in ghidra_rows
            if key in paired_keys
        }
        generated_replacements = {
            match.span(): f"MEM{key[1]}({parameter}, 0x{key[0]:X})"
            for match, key in generated_rows
            if key in paired_keys
        }

        def apply_spans(source: str, replacements: dict[tuple[int, int], str]) -> str:
            for (start, end), replacement in sorted(replacements.items(), reverse=True):
                source = source[:start] + replacement + source[end:]
            return source

        return (
            apply_spans(ghidra, ghidra_replacements),
            apply_spans(generated, generated_replacements),
            True,
        )

    changed = False
    for parameter, class_name in pointer_parameters:
        ghidra, generated, matched = replace_for_parameter(parameter, class_name)
        changed = changed or matched
    return (ghidra, generated) if changed else None


def pointer_parameter_element_widths(source: str) -> dict[str, int]:
    """Return byte strides for simple scalar-pointer and pointer-to-array parameters."""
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
        layout = _pointer_parameter_layout(chunk)
        if layout is not None:
            result[name] = layout[0]
            continue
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
        pointer_add = re.compile(
            rf"\b{re.escape(parameter)}\s*\+\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\b"
        )

        def replace_pointer_add(match: re.Match[str]) -> str:
            index_text = match.group("index")
            index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
            return f"PTRADD({parameter}, 0x{index * element_width:X})"

        body = pointer_add.sub(replace_pointer_add, body)
        dereference = re.compile(rf"(?<![\w*])\*\s*{re.escape(parameter)}\b(?!\s*\[)")
        body = dereference.sub(f"MEM({parameter}, 0x0)", body)
    return prefix + body


def _constant_zero_rhs(expression: str) -> bool:
    expression = expression.strip()
    return expression == "0" or re.fullmatch(r"(?:ZEXT|SEXT)\d+\s*\(\s*0\s*\)", expression) is not None


def _pointer_parameter_layout(declaration: str) -> tuple[int, int] | None:
    """Return (pointer-arithmetic stride, scalar width) for a bounded primitive pointer declarator."""
    widths = {
        "undefined1": 1, "int1": 1, "uint1": 1, "byte": 1, "char": 1, "uchar": 1,
        "undefined2": 2, "int2": 2, "uint2": 2, "short": 2, "ushort": 2,
        "undefined4": 4, "int4": 4, "uint4": 4, "int": 4, "uint": 4, "float": 4,
        "float4": 4, "undefined8": 8, "int8": 8, "uint8": 8, "longlong": 8,
        "ulonglong": 8, "int64_t": 8, "uint64_t": 8, "double": 8, "float8": 8,
    }
    names = parameter_names("void (" + declaration + ")")
    if len(names) != 1:
        return None
    name = names[0]
    array_pointer = re.fullmatch(
        rf"\s*(?P<base>[A-Za-z_]\w*)\s*\(\s*\*\s*{re.escape(name)}\s*\)\s*"
        r"\[\s*(?P<count>[0-9]+)\s*\]\s*",
        declaration,
    )
    if array_pointer is not None:
        scalar_width = widths.get(array_pointer.group("base").lower())
        if scalar_width is None:
            return None
        return scalar_width * int(array_pointer.group("count")), scalar_width

    scalar_width = scalar_pointer_element_width(declaration)
    return (scalar_width, scalar_width) if scalar_width is not None else None


def _constant_integer(expression: str) -> int | None:
    expression = expression.strip()
    if re.fullmatch(r"0[xX][0-9A-Fa-f]+", expression):
        return int(expression, 16)
    if re.fullmatch(r"[0-9]+", expression):
        return int(expression, 10)
    return None


def _zero_store_span(lhs: str, parameter: str, layout: tuple[int, int]) -> tuple[int, int] | None:
    """Resolve a simple scalar/array lvalue to a byte offset and width without evaluating expressions."""
    stride, scalar_width = layout
    root = re.escape(parameter)
    direct = re.fullmatch(
        rf"\s*(?P<deref>\*\s*)?{root}\s*"
        r"(?:\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
        r"(?:\s*\[\s*(?P<inner>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])?)?\s*",
        lhs,
    )
    if direct is not None:
        index_text = direct.group("index")
        inner_text = direct.group("inner")
        if inner_text is not None:
            if index_text is None or stride == scalar_width:
                return None
            index = _constant_integer(index_text)
            inner = _constant_integer(inner_text)
            if index is None or inner is None:
                return None
            return index * stride + inner * scalar_width, scalar_width
        index = _constant_integer(index_text) if index_text is not None else 0
        if index is None:
            return None
        return index * stride, stride

    cast = re.fullmatch(
        r"\s*\*\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\*\s*\)\s*"
        r"(?P<expression>.*?)\s*",
        lhs,
    )
    if cast is None:
        return None
    widths = {
        "undefined1": 1, "int1": 1, "uint1": 1, "byte": 1, "char": 1, "uchar": 1,
        "undefined2": 2, "int2": 2, "uint2": 2, "short": 2, "ushort": 2,
        "undefined4": 4, "int4": 4, "uint4": 4, "int": 4, "uint": 4, "float": 4,
        "float4": 4, "undefined8": 8, "int8": 8, "uint8": 8, "longlong": 8,
        "ulonglong": 8, "int64_t": 8, "uint64_t": 8, "double": 8, "float8": 8,
    }
    width = widths.get(cast.group("type").lower())
    if width is None:
        return None
    expression = cast.group("expression").strip()
    while expression.startswith("(") and expression.endswith(")"):
        depth = 0
        encloses_all = True
        for index, character in enumerate(expression):
            if character == "(":
                depth += 1
            elif character == ")":
                depth -= 1
                if depth == 0 and index != len(expression) - 1:
                    encloses_all = False
                    break
        if not encloses_all:
            break
        expression = expression[1:-1].strip()
    pointer_expression = re.fullmatch(
        rf"{root}\s*(?:\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])?"
        r"(?:\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+))?",
        expression,
    )
    if pointer_expression is None:
        return None
    index_text = pointer_expression.group("index")
    offset_text = pointer_expression.group("offset")
    index = _constant_integer(index_text) if index_text is not None else 0
    offset = _constant_integer(offset_text) if offset_text is not None else 0
    if index is None or offset is None:
        return None
    if index_text is not None and offset_text is not None:
        if stride == scalar_width:
            return None
        byte_offset = index * stride + offset * scalar_width
    else:
        byte_offset = index * stride + (offset * stride if offset_text is not None else 0)
    return byte_offset, width


def normalize_verified_contiguous_zero_fill_pair(
    ghidra_source: str, generated_source: str
) -> tuple[str, str] | None:
    """Compare simple, complete zero-initializers by their proven contiguous byte range.

    This handles scalarized qword stores in Ghidra versus wider vector stores in generated C. It only applies when
    each body consists solely of constant zero stores through one statically typed primitive pointer and returns
    that same pointer. Every store is resolved from the signature and all byte ranges must be disjoint and contiguous.
    """
    def parse(source: str) -> tuple[int, int] | None:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing < opening or "{" in function[opening + 1 : closing]:
            return None
        signature = function[:opening]
        parameters = parameter_chunks(signature)
        if len(parameters) != 1:
            return None
        names = parameter_names("void (" + parameters[0] + ")")
        layout = _pointer_parameter_layout(parameters[0])
        if len(names) != 1 or layout is None:
            return None
        parameter = names[0]
        statements = [statement.strip() for statement in function[opening + 1 : closing].split(";") if statement.strip()]
        if not statements or re.fullmatch(rf"return\s+{re.escape(parameter)}", statements[-1]) is None:
            return None
        spans: list[tuple[int, int]] = []
        for statement in statements[:-1]:
            if statement.count("=") != 1:
                return None
            lhs, rhs = statement.split("=", 1)
            if not _constant_zero_rhs(rhs):
                return None
            span = _zero_store_span(lhs, parameter, layout)
            if span is None:
                return None
            offset, width = span
            if width <= 0 or offset < 0 or offset + width > 0x10000:
                return None
            spans.append((offset, offset + width))
        if not spans:
            return None
        spans.sort()
        start, end = spans[0]
        if start != 0:
            return None
        for next_start, next_end in spans[1:]:
            if next_start != end:
                return None
            end = next_end
        return start, end

    ghidra_range = parse(ghidra_source)
    generated_range = parse(generated_source)
    if ghidra_range is None or ghidra_range != generated_range:
        return None
    start, end = ghidra_range
    canonical = (
        "void *normalized_zero_fill(void *memory) {\n"
        f"    MEM_ZERO(memory, 0x{start:X}, 0x{end - start:X});\n"
        "    return memory;\n"
        "}"
    )
    return canonical, canonical


def simple_return_expression(source: str) -> str | None:
    """Return a sole top-level return expression from a one-statement function body."""
    function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    opening = function.find("{")
    closing = function.rfind("}")
    if opening < 0 or closing < opening or "{" in function[opening + 1 : closing]:
        return None
    body = function[opening + 1 : closing]
    returned = re.fullmatch(r"\s*return\s+(?P<expression>[^;]+)\s*;\s*", body, re.DOTALL)
    return returned.group("expression").strip() if returned is not None else None


def normalize_verified_constant_address_return_pair(
    report_text: str, ghidra_source: str, generated_source: str
) -> tuple[str, str] | None:
    """Equate a one-instruction LEA return with the exact same generated pointer literal."""
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    lea = re.search(r"(?m)^### `0x[0-9A-Fa-f]+` `LEA RAX,\[0x([0-9A-Fa-f]+)\]`\s*$", low_pcode.group(1))
    copy = re.search(r"(?m)^RAX = COPY\(0x([0-9A-Fa-f]+):8\)\s*$", low_pcode.group(1))
    instruction_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", low_pcode.group(1))
    if lea is None or copy is None or lea.group(1).lower() != copy.group(1).lower():
        return None
    if instruction_count is None or instruction_count.group(1) != "2":
        return None
    address = int(lea.group(1), 16)

    oracle_expression = simple_return_expression(ghidra_source)
    generated_expression = simple_return_expression(generated_source)
    if oracle_expression is None or generated_expression is None:
        return None
    if re.fullmatch(r"&\s*[A-Za-z_.$?@][A-Za-z0-9_.$?@:]*", oracle_expression) is None:
        return None
    cast = re.match(
        r"^\(\s*(?:const\s+)?[A-Za-z_]\w*(?:(?:::|\.)[A-Za-z_]\w*)*\s*\*\s*\)",
        generated_expression,
    )
    if cast is not None:
        generated_expression = generated_expression[cast.end() :].strip()
    literal_match = re.fullmatch(r"(?P<literal>0[xX][0-9A-Fa-f]+|[0-9]+)[uUlL]*", generated_expression)
    if literal_match is None:
        return None
    literal = literal_match.group("literal")
    generated_address = _constant_integer(literal)
    if generated_address != address:
        return None

    normalized = f"void *normalized_constant_return(void) {{\n    return RETURN_ADDRESS(0x{address:X});\n}}"
    return normalized, normalized


def normalize_verified_split_qword_field_return_pair(
    report_text: str,
    ghidra_source: str,
    generated_source: str,
    source_root: Path | None,
) -> tuple[str, str] | None:
    """Match Ghidra's two 32-bit return lanes to one generated 64-bit member load.

    The rewrite requires an exact two-instruction ``MOV RAX,[RCX+offset]; RET`` body, P-code proving that
    the qword load is returned unchanged, generated type-layout assertions proving the two adjacent 32-bit
    Ghidra fields occupy that exact qword, and side-effect-free return bodies on both sides.
    """
    if (
        source_root is None
        or "._0_4_" not in ghidra_source
        or "._4_4_" not in ghidra_source
        or "undefined8" not in generated_source
        or "MOV RAX,qword ptr [RCX" not in report_text
    ):
        return None
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    section = low_pcode.group(1)
    original_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", section)
    instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", section)
    if (
        original_count is None
        or original_count.group(1) != "2"
        or len(instructions) != 2
        or instructions[1].strip().upper() != "RET"
    ):
        return None
    load = re.fullmatch(
        r"MOV RAX,qword ptr \[RCX\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\]",
        instructions[0],
        re.IGNORECASE,
    )
    if load is None:
        return None
    offset_text = load.group("offset")
    offset = int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)

    pcode = "\n".join(re.findall(r"```text\s*(.*?)\s*```", section, re.DOTALL))
    address_expression = re.search(
        r"(?m)^(?P<address>unique_[A-F0-9]+):8 = INT_ADD\(RCX, (?P<offset>0x[0-9A-Fa-f]+):8\)\s*$",
        pcode,
    )
    loaded_value = re.search(
        r"(?m)^(?P<value>unique_[A-F0-9]+):8 = LOAD\(0x1B1:4, (?P<address>unique_[A-F0-9]+):8\)\s*$",
        pcode,
    )
    returned_value = re.search(r"(?m)^RAX = COPY\((?P<value>unique_[A-F0-9]+):8\)\s*$", pcode)
    if (
        address_expression is None
        or loaded_value is None
        or returned_value is None
        or address_expression.group("address") != loaded_value.group("address")
        or loaded_value.group("value") != returned_value.group("value")
    ):
        return None
    pcode_offset_text = address_expression.group("offset")
    pcode_offset = int(pcode_offset_text, 16)
    if pcode_offset != offset:
        return None

    class_size, class_members = verified_this_class_layout(source_root, ghidra_source)
    verified_fields = verified_this_member_field_offsets(source_root)
    _, _, _, verified_field_widths = cached_verified_type_layouts(str(source_root.resolve()))
    if class_size is None or not class_members or verified_fields is None:
        return None

    function = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    opening = function.find("{")
    closing = function.rfind("}")
    if opening < 0 or closing <= opening or "{" in function[opening + 1 : closing]:
        return None
    signature = function[:opening].strip()
    if re.match(r"undefined8\b", signature) is None:
        return None
    data_members = set(re.findall(r"\bthis\s*->\s*(?P<member>[A-Za-z_]\w*_data)\b", function))
    if len(data_members) != 1:
        return None
    member = next(iter(data_members))
    field_references = re.findall(
        rf"\bthis\s*->\s*{re.escape(member)}\s*\)?\s*\.\s*"
        r"(?P<field>offset_0x[0-9A-Fa-f]+)",
        function,
    )
    if len(field_references) != 2:
        return None

    normalized_ghidra = normalize_this_memory_accesses(
        function,
        verified_member_field_offsets=verified_fields,
        verified_this_class_member_offsets=class_members,
    )
    normalized_function = extract_first_function(normalized_ghidra)
    normalized_opening = normalized_function.find("{")
    normalized_closing = normalized_function.rfind("}")
    normalized_statements = [
        statement.strip()
        for statement in normalized_function[normalized_opening + 1 : normalized_closing].split(";")
        if statement.strip()
    ]
    declaration = re.fullmatch(r"undefined8\s+(?P<local>[A-Za-z_]\w*)", normalized_statements[0]) if normalized_statements else None
    if declaration is None or len(normalized_statements) != 4:
        return None
    local = declaration.group("local")
    lane_pattern = re.compile(
        rf"{re.escape(local)}\s*\.\s*_(?P<lane>0|4)_4_\s*=\s*"
        r"MEM\s*\(\s*this\s*,\s*(?P<offset>0[xX][0-9A-Fa-f]+)\s*\)",
        re.IGNORECASE,
    )
    expected_lanes = ((0, offset), (4, offset + 4))
    actual_lanes: list[tuple[int, int]] = []
    for statement in normalized_statements[1:3]:
        lane = lane_pattern.fullmatch(statement)
        if lane is None:
            return None
        actual_lanes.append((int(lane.group("lane")), int(lane.group("offset"), 16)))
    if actual_lanes != list(expected_lanes) or normalized_statements[3] != f"return {local}":
        return None
    expected_fields = [field.lower() for field in field_references]
    if (
        verified_fields.get((member, expected_fields[0])) != offset
        or verified_fields.get((member, expected_fields[1])) != offset + 4
        or verified_field_widths.get((member, expected_fields[0])) != 4
        or verified_field_widths.get((member, expected_fields[1])) != 4
        or class_members.get(member) is None
        or offset + 8 > class_size
    ):
        return None

    generated_function = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    generated_signature = generated_function.split("{", 1)[0].strip()
    if re.match(r"(?:undefined8|uint8|int8|ulonglong|longlong|uint64_t|int64_t)\b", generated_signature) is None:
        return None
    generated_expression = simple_return_expression(generated_function)
    if generated_expression is None:
        return None
    generated_load = re.fullmatch(
        r"\*\s*\(\s*(?:undefined8|uint8|int8|ulonglong|longlong|uint64_t|int64_t)\s*\*\s*\)\s*"
        r"\(\s*\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)",
        generated_expression,
        re.IGNORECASE,
    )
    if generated_load is None:
        return None
    generated_offset_text = generated_load.group("offset")
    generated_offset = (
        int(generated_offset_text, 16)
        if generated_offset_text.lower().startswith("0x")
        else int(generated_offset_text, 10)
    )
    if generated_offset != offset:
        return None

    canonical = f"undefined8 normalized_split_qword_return(void) {{\n    return LOAD64(this, 0x{offset:X});\n}}"
    return canonical, canonical


def scalar_pointer_element_width(parameter: str) -> int | None:
    """Return a known four- or eight-byte pointee width for a plain scalar pointer parameter."""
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
    if base in {
        "double", "longlong", "ulonglong", "int8", "uint8", "undefined8", "qword", "int64_t", "uint64_t"
    }:
        return 8
    return None


def scalar_pointer_element_is_float(parameter: str) -> bool:
    """Return whether a plain pointer parameter points to four-byte floating-point elements."""
    declaration = parameter.strip()
    match = re.fullmatch(r"(?P<base>(?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)\s*\*\s*[A-Za-z_]\w*", declaration)
    if match is None:
        return False
    names = re.findall(r"[A-Za-z_]\w*", match.group("base"))
    return bool(names and names[-1].lower() == "float")


def scalar_memory_type_width(type_name: str) -> int | None:
    """Return the byte width for scalar memory types supported by the stack-copy normalizer."""
    normalized = type_name.strip().lower()
    if normalized in {
        "int", "uint", "long", "ulong", "float", "int4", "uint4", "undefined4", "dword", "float4",
    }:
        return 4
    if normalized in {
        "double", "longlong", "ulonglong", "int8", "uint8", "undefined8", "qword", "int64_t", "uint64_t",
    }:
        return 8
    return None


def normalize_verified_stack_memory_copy_pair(
    ghidra_source: str,
    generated_source: str,
) -> tuple[str, str] | None:
    """Canonicalize pure stack-copy preludes when both sources prove the same byte ranges before one call."""

    def parse_function(source: str) -> tuple[str, list[tuple[int, str, int]], str] | None:
        function = strip_local_declaration_statements(
            extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        )
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening:
            return None
        signature = function[:opening].strip()
        parameters = parameter_chunks(signature)
        pointer_widths: dict[str, int] = {}
        for parameter in parameters:
            names = parameter_names("void _(" + parameter + ")")
            width = scalar_pointer_element_width(parameter)
            if len(names) == 1 and width is not None:
                pointer_widths[names[0]] = width
        if not pointer_widths:
            return None

        body = function[opening + 1 : closing]
        if re.search(r"\b(?:if|else|switch|case|while|for|do|goto|break|continue|try|catch)\b", body):
            return None
        statements = [statement.strip() for statement in body.split(";") if statement.strip()]
        copies: list[tuple[int, str, int]] = []
        destinations: set[int] = set()
        calls: list[str] = []
        saw_return = False

        def integer(text: str) -> int:
            return int(text, 16) if text.lower().startswith("0x") else int(text, 10)

        def parse_address(expression: str) -> tuple[str, int, bool] | None:
            address = expression.strip()
            while address.startswith("(") and address.endswith(")"):
                depth = 0
                encloses_expression = True
                for index, character in enumerate(address):
                    depth += character == "("
                    depth -= character == ")"
                    if depth == 0 and index != len(address) - 1:
                        encloses_expression = False
                        break
                if not encloses_expression:
                    break
                address = address[1:-1].strip()

            byte_cast = re.fullmatch(
                r"\(\s*(?:longlong|ulonglong|int64_t|uint64_t)\s*\)\s*"
                r"(?P<base>[A-Za-z_]\w*)\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)",
                address,
                re.IGNORECASE,
            )
            if byte_cast is not None:
                base = byte_cast.group("base")
                if base not in pointer_widths:
                    return None
                return base, integer(byte_cast.group("offset")), True

            pointer_add = re.fullmatch(
                r"(?P<base>[A-Za-z_]\w*)\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)", address
            )
            if pointer_add is not None:
                base = pointer_add.group("base")
                if base not in pointer_widths:
                    return None
                return base, integer(pointer_add.group("offset")), False

            direct = re.fullmatch(r"(?P<base>[A-Za-z_]\w*)", address)
            if direct is not None and direct.group("base") in pointer_widths:
                return direct.group("base"), 0, False
            return None

        def parse_read(expression: str) -> tuple[str, int, int] | None:
            memory_value = re.fullmatch(
                r"MEM\s*\(\s*(?P<base>[A-Za-z_]\w*)\s*,\s*"
                r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)",
                expression,
            )
            if memory_value is not None:
                base = memory_value.group("base")
                width = pointer_widths.get(base)
                if width is None:
                    return None
                return base, integer(memory_value.group("offset")), width

            indexed = re.fullmatch(
                r"(?P<base>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]",
                expression,
            )
            if indexed is not None:
                base = indexed.group("base")
                width = pointer_widths.get(base)
                if width is None:
                    return None
                return base, integer(indexed.group("index")) * width, width

            typed_read = re.fullmatch(
                r"\*\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\*\s*\)\s*(?P<address>.+)",
                expression,
                re.DOTALL,
            )
            if typed_read is not None:
                width = scalar_memory_type_width(typed_read.group("type"))
                address = parse_address(typed_read.group("address"))
                if width is None or address is None:
                    return None
                base, offset, byte_offset = address
                if not byte_offset:
                    offset *= pointer_widths[base]
                return base, offset, width

            direct_read = re.fullmatch(r"\*\s*(?P<base>[A-Za-z_]\w*)", expression)
            if direct_read is not None:
                base = direct_read.group("base")
                width = pointer_widths.get(base)
                if width is not None:
                    return base, 0, width
            return None

        for statement in statements:
            if statement == "return":
                if saw_return or statement != statements[-1]:
                    return None
                saw_return = True
                continue
            if saw_return:
                return None
            if re.fullmatch(r"[A-Za-z_]\w*(?:(?:::|\.)[A-Za-z_]\w*)*\s*\(.*\)", statement, re.DOTALL):
                calls.append(statement)
                continue
            assignment = re.fullmatch(r"(?P<destination>[A-Za-z_]\w*)\s*=\s*(?P<value>.+)", statement, re.DOTALL)
            if assignment is None:
                return None
            destination = STACK_SLOT_RE.fullmatch(assignment.group("destination"))
            memory_read = parse_read(assignment.group("value").strip())
            if destination is None or memory_read is None:
                return None
            base_offset = int(destination.group(1), 16)
            base, source_offset, size = memory_read
            if size not in {4, 8}:
                return None
            for lane in range(size // 4):
                destination_offset = base_offset - lane * 4
                if destination_offset < 0 or destination_offset in destinations:
                    return None
                destinations.add(destination_offset)
                copies.append((destination_offset, base, source_offset + lane * 4))

        if not saw_return or len(calls) != 1 or not copies:
            return None
        copies.sort(key=lambda item: (-item[0], item[1].lower(), item[2]))
        return signature, copies, calls[0]

    ghidra = parse_function(ghidra_source)
    generated = parse_function(generated_source)
    if ghidra is None or generated is None or ghidra[1] != generated[1]:
        return None

    def render(parsed: tuple[str, list[tuple[int, str, int]], str]) -> str:
        signature, copies, call = parsed
        body = [f"COPY4(STACK_{destination:X}, {base}, 0x{source:X})" for destination, base, source in copies]
        body.extend((call, "return"))
        return signature + " {\n" + ";\n".join(body) + ";\n}"

    return render(ghidra), render(generated)


def normalize_generated_branch_vector_stores(ghidra_source: str, generated_source: str) -> str:
    """Scalarize exact branch-local 16-byte stores that copy three input dwords and preserve lane four.

    The rewrite requires a four-byte pointer in both signatures, a generated 16-byte temporary used only by this
    load/assemble/store sequence, and a fourth-lane load from the same destination lane. It therefore retains every
    byte value and store destination while allowing control flow around the sequence.
    """
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return generated_source
    ghidra_parameters = parameter_chunks(ghidra[:ghidra_open])
    generated_parameters = parameter_chunks(generated[:generated_open])
    if (
        "__thiscall" in ghidra[:ghidra_open]
        and len(ghidra_parameters) == len(generated_parameters) + 1
        and parameter_names("void _(" + ghidra_parameters[0] + ")") == ["this"]
    ):
        ghidra_parameters = ghidra_parameters[1:]
    if len(ghidra_parameters) != len(generated_parameters):
        return generated_source
    pointer_pairs: list[tuple[str, str]] = []
    for oracle_parameter, native_parameter in zip(ghidra_parameters, generated_parameters):
        if scalar_pointer_element_width(oracle_parameter) != 4:
            continue
        oracle_names = parameter_names("void _(" + oracle_parameter + ")")
        native_names = parameter_names("void _(" + native_parameter + ")")
        if len(oracle_names) == 1 and len(native_names) == 1:
            pointer_pairs.append((oracle_names[0], native_names[0]))
    if len(pointer_pairs) != 1:
        return generated_source

    oracle_parameter, generated_parameter = pointer_pairs[0]
    body = generated[generated_open + 1 : generated.rfind("}")]
    declarations = set(
        re.findall(r"\bundefined1\s+(?P<name>[A-Za-z_]\w*)\s*\[\s*16\s*\]\s*;", body)
    )
    if not declarations:
        return generated_source
    sequence = re.compile(
        r"(?P<local>[A-Za-z_]\w*)\s*\.\s*_12_4_\s*=\s*"
        r"\*\s*\(\s*undefined4\s*\*\s*\)\s*\(\s*(?P<base>[A-Za-z_]\w*)\s*\+\s*"
        r"(?P<lane12>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*;\s*"
        r"(?P=local)\s*\.\s*_0_12_\s*=\s*SUB1612\s*\(\s*"
        r"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
        r"(?P<source>[A-Za-z_]\w*)\s*,\s*0\s*\)\s*;\s*"
        r"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
        r"\(\s*(?P=base)\s*\+\s*(?P<base_offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*=\s*(?P=local)"
    )
    matches = list(sequence.finditer(body))
    if len(matches) != len(declarations) or {match.group("local") for match in matches} != declarations:
        return generated_source

    replacements: list[tuple[int, int, str]] = []
    for match in matches:
        if match.group("source") != generated_parameter:
            return generated_source
        base_offset = int(match.group("base_offset"), 16) if match.group("base_offset").lower().startswith("0x") else int(match.group("base_offset"))
        lane12_offset = int(match.group("lane12"), 16) if match.group("lane12").lower().startswith("0x") else int(match.group("lane12"))
        if lane12_offset != base_offset + 12:
            return generated_source
        local = match.group("local")
        if len(re.findall(rf"\b{re.escape(local)}\b", body)) != 4:
            return generated_source
        statements = [
            f"*(undefined4 *)({match.group('base')} + 0x{base_offset + lane:X}) = "
            f"{generated_parameter}[{lane // 4}]"
            for lane in (0, 4, 8)
        ]
        statements.append(
            f"*(undefined4 *)({match.group('base')} + 0x{base_offset + 12:X}) = "
            f"*(undefined4 *)({match.group('base')} + 0x{lane12_offset:X})"
        )
        replacements.append((match.start(), match.end(), "; ".join(statements)))

    for start, end, replacement in reversed(replacements):
        body = body[:start] + replacement + body[end:]
    normalized = generated[: generated_open + 1] + body + generated[generated.rfind("}") :]
    normalized = re.sub(
        r"\bundefined1\s+[A-Za-z_]\w*\s*\[\s*16\s*\]\s*;\s*", "", normalized
    )
    return normalized


def normalize_verified_vector_stack_copy_call_pair(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Canonicalize one complete 16-byte input copy passed by address to a verified child call.

    Ghidra sometimes spells an XMM stack temporary as four adjacent scalar locals while generated C++ keeps it as
    one 16-byte array. This comparison-only rewrite requires matching source offsets in both bodies, the exact
    scalar stack-lane declarations and call argument in the oracle, one generated vector-array temporary, and raw
    Low-P-code-backed MOVAPS load/store plus the matching direct child CALL. It does not alter surrounding control
    flow or accept partial, reordered, or computed lane values.
    """
    if (
        "MOVAPS" not in report_text.upper()
        or "axStack_" not in generated_source
        or not re.search(r"\b(?:local|[a-z]*Stack)_?[0-9A-Fa-f]+\b", ghidra_source)
    ):
        return None
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    headers = list(re.finditer(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]*)`\s*$", low_pcode.group(1)))
    instructions = [header.group(1).strip() for header in headers]
    vector_loads: list[tuple[int, str, int, int, int, int, int]] = []
    for index, instruction in enumerate(instructions):
        load = re.fullmatch(
            r"MOVAPS\s+(?P<vector>XMM\d+)\s*,\s*xmmword ptr\s*\[\s*"
            r"(?P<base>R[A-Z0-9]+)(?:\s*\+\s*(?P<source_offset>0x[0-9A-Fa-f]+))?\s*\]",
            instruction,
            re.IGNORECASE,
        )
        if load is None:
            continue
        source_offset = int(load.group("source_offset"), 16) if load.group("source_offset") else 0
        for store_index in range(index + 1, len(instructions)):
            store = re.fullmatch(
                r"MOVAPS\s+xmmword ptr\s*\[\s*RSP\s*\+\s*(?P<stack_offset>0x[0-9A-Fa-f]+)\s*\]"
                r"\s*,\s*(?P<vector>XMM\d+)",
                instructions[store_index],
                re.IGNORECASE,
            )
            if store is None or store.group("vector").upper() != load.group("vector").upper():
                continue
            vector_register = load.group("vector").upper()
            if any(
                re.match(rf"\w+\s+{vector_register}\s*(?:,|$)", previous, re.IGNORECASE)
                for previous in instructions[index + 1 : store_index]
            ):
                continue
            for call_index in range(store_index + 1, len(instructions)):
                call = re.fullmatch(r"CALL\s+(?:0x)?(?P<address>[0-9A-Fa-f]+)", instructions[call_index], re.IGNORECASE)
                if call is None:
                    continue
                stack_offset = int(store.group("stack_offset"), 16)
                # The second Windows x64 argument is the address of the same local stack slot written by MOVAPS.
                output_address = re.compile(
                    rf"LEA\s+RDX\s*,\s*\[\s*RSP\s*\+\s*0x{stack_offset:X}\s*\]", re.IGNORECASE
                )
                matching_leas = [
                    previous_index
                    for previous_index, previous in enumerate(instructions[index + 1 : call_index], start=index + 1)
                    if output_address.fullmatch(previous)
                ]
                if len(matching_leas) != 1:
                    continue
                last_rdx_write = max(
                    (
                        previous_index
                        for previous_index, previous in enumerate(instructions[:call_index])
                        if re.match(r"\w+\s+RDX\s*(?:,|$)", previous, re.IGNORECASE)
                    ),
                    default=-1,
                )
                if last_rdx_write != matching_leas[0]:
                    continue
                if any(
                    re.search(rf"\[\s*RSP\s*\+\s*0x{stack_offset:X}\s*\]", previous, re.IGNORECASE)
                    for previous in instructions[store_index + 1 : call_index]
                ):
                    continue
                vector_loads.append(
                    (
                        index,
                        load.group("base").upper(),
                        source_offset,
                        int(call.group("address"), 16),
                        store_index,
                        call_index,
                        stack_offset,
                    )
                )
                break
            break
    if len(vector_loads) != 1:
        return None

    # The raw CALL heading identifies the child. Require its address-derived oracle/generated symbol at the source call.
    load_index, source_register, source_offset, child_address, store_index, call_index, stack_offset = vector_loads[0]
    child_name = f"FUN_{child_address:x}"

    def pcode_block(index: int) -> str:
        end = headers[index + 1].start() if index + 1 < len(headers) else len(low_pcode.group(1))
        return low_pcode.group(1)[headers[index].end() : end]

    if (
        re.search(r":16\s*=\s*LOAD\(", pcode_block(load_index), re.IGNORECASE) is None
        or re.search(r"STORE\([^\n]*:16\s*\)", pcode_block(store_index), re.IGNORECASE) is None
        or re.search(rf"CALL\(ram\[0x{child_address:X}\]:", pcode_block(call_index), re.IGNORECASE) is None
    ):
        return None

    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open, generated_open = ghidra.find("{"), generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None
    ghidra_signature, generated_signature = ghidra[:ghidra_open], generated[:generated_open]
    ghidra_parameters, generated_parameters = parameter_chunks(ghidra_signature), parameter_chunks(generated_signature)
    if (
        "__thiscall" in ghidra_signature
        and len(ghidra_parameters) == len(generated_parameters) + 1
        and parameter_names("void _( " + ghidra_parameters[0] + ")") == ["this"]
    ):
        ghidra_parameters = ghidra_parameters[1:]
    if len(ghidra_parameters) != len(generated_parameters):
        return None

    body_start, generated_body_start = ghidra_open + 1, generated_open + 1
    ghidra_body, generated_body = ghidra[body_start : ghidra.rfind("}")], generated[
        generated_body_start : generated.rfind("}")
    ]
    if "__thiscall" in ghidra_signature and ghidra_parameters:
        first_name = parameter_names("void _( " + ghidra_parameters[0] + ")")
        if len(first_name) != 1:
            return None
        input_register = "RDX"  # Explicit this occupies RCX; the first ordinary argument occupies RDX.
    else:
        input_register = "RCX"
    if source_register == input_register:
        parameter_move_verified = not any(
            re.match(rf"\w+\s+{source_register}\s*(?:,|$)", instruction, re.IGNORECASE)
            for instruction in instructions[:load_index]
        )
    else:
        mapping_indices = [
            index
            for index, instruction in enumerate(instructions[:load_index])
            if re.fullmatch(rf"MOV\s+{source_register}\s*,\s*{input_register}", instruction, re.IGNORECASE)
        ]
        last_source_write = max(
            (
                index
                for index, instruction in enumerate(instructions[:load_index])
                if re.match(rf"\w+\s+{source_register}\s*(?:,|$)", instruction, re.IGNORECASE)
            ),
            default=-1,
        )
        parameter_move_verified = bool(mapping_indices) and last_source_write == mapping_indices[-1]
    if not parameter_move_verified:
        return None

    oracle_decl_widths = {
        match.group("local"): scalar_memory_type_width(match.group("type"))
        for match in re.finditer(
            r"(?m)^\s*(?P<type>[A-Za-z_]\w*)\s+(?P<local>[A-Za-z_]\w*)\s*;", ghidra_body
        )
    }
    copy_assignment = re.compile(
        r"(?m)^\s*(?P<local>[A-Za-z_]\w*)\s*=\s*\*\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\*\s*\)\s*"
        r"\(\s*(?P<base>[A-Za-z_]\w*)\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*;"
    )
    oracle_copies = list(copy_assignment.finditer(ghidra_body))

    def integer(value: str) -> int:
        return int(value, 16) if value.lower().startswith("0x") else int(value, 10)

    oracle_copy: tuple[list[re.Match[str]], int, str, int] | None = None
    for start in range(max(0, len(oracle_copies) - 3)):
        group = oracle_copies[start : start + 4]
        if len(group) != 4:
            continue
        parsed = []
        for match in group:
            slot = STACK_SLOT_RE.fullmatch(match.group("local"))
            width = scalar_memory_type_width(match.group("type"))
            if slot is None or width != 4 or oracle_decl_widths.get(match.group("local")) != 4:
                parsed = []
                break
            parsed.append((int(slot.group(1), 16), match.group("base"), integer(match.group("offset"))))
        if not parsed:
            continue
        stack_base, source_base, first_source = parsed[0]
        if any(
            parsed[lane] != (stack_base - lane * 4, source_base, first_source + lane * 4)
            or (
                lane
                and ghidra_body[group[lane - 1].end() : group[lane].start()].strip()
            )
            for lane in range(4)
        ):
            continue
        if first_source != source_offset:
            continue
        oracle_copy = (group, stack_base, source_base, first_source)
        break
    if oracle_copy is None:
        return None
    oracle_group, stack_base, source_base, first_source = oracle_copy
    first_copy = oracle_group[0]
    if any(group.end() >= ghidra_body.find(child_name + "(") for group in oracle_group):
        return None

    vector_declarations = list(
        re.finditer(
            r"(?m)^\s*(?:undefined1|uint1|int1)\s+(?P<local>[A-Za-z_]\w*)\s*\[\s*16\s*\]\s*;",
            generated_body,
        )
    )
    if len(vector_declarations) != 1:
        return None
    vector_local = vector_declarations[0].group("local")
    vector_slot = STACK_SLOT_RE.fullmatch(vector_local)
    if vector_slot is None or int(vector_slot.group(1), 16) != stack_base:
        return None
    generated_copy_pattern = re.compile(
        rf"(?m)^\s*{re.escape(vector_local)}\s*=\s*\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*"
        rf"\[\s*16\s*\]\s*\)\s*\(\s*(?P<base>[A-Za-z_]\w*)\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*;"
    )
    generated_copies = list(generated_copy_pattern.finditer(generated_body))
    if len(generated_copies) != 1:
        return None
    generated_copy = generated_copies[0]
    if generated_copy.group("base") != source_base or integer(generated_copy.group("offset")) != first_source:
        return None
    if len(re.findall(rf"\b{re.escape(vector_local)}\b", generated_body)) != 3:
        return None

    oracle_calls = _direct_call_arguments(ghidra_body, child_name)
    generated_calls = _direct_call_arguments(generated_body, child_name)
    if len(oracle_calls) != 1 or len(generated_calls) != 1:
        return None
    oracle_args, generated_args = oracle_calls[0][2], generated_calls[0][2]
    if len(oracle_args) < 2 or len(oracle_args) != len(generated_args):
        return None
    if oracle_args[1].strip() != "&" + first_copy.group("local") or generated_args[1].strip() != vector_local:
        return None
    def expression_tokens(expression: str) -> list[str]:
        return canonicalize(f"void _expr(void) {{ return ({expression}); }}")
    if any(
        expression_tokens(oracle_args[index]) != expression_tokens(generated_args[index])
        for index in [0, *range(2, len(oracle_args))]
    ):
        return None
    if len(re.findall(rf"\b{re.escape(first_copy.group('local'))}\b", ghidra_body)) != 3:
        return None

    canonical_copy = f"COPY16(STACK_{stack_base:X}, {source_base}, 0x{first_source:X});"

    def replace_call(function: str, call_span: tuple[int, int, list[str]]) -> str | None:
        opening, closing, args = call_span
        name_start = function.rfind(child_name, 0, opening)
        if name_start < 0:
            return None
        call = f"{child_name}({args[0]}, &STACK_{stack_base:X}, " + ", ".join(args[2:]) + ")"
        return function[:name_start] + call + function[closing + 1 :]

    normalized_ghidra_body = ghidra_body[: first_copy.start()] + canonical_copy + ghidra_body[oracle_group[-1].end() :]
    normalized_generated_body = (
        generated_body[: generated_copy.start()]
        + canonical_copy
        + generated_body[generated_copy.end() :]
    )
    normalized_ghidra = ghidra[:body_start] + normalized_ghidra_body + ghidra[ghidra.rfind("}") :]
    normalized_generated = (
        generated[:generated_body_start]
        + normalized_generated_body
        + generated[generated.rfind("}") :]
    )
    # Recompute call spans after copy replacement and canonicalize only the proven second argument.
    normalized_oracle_calls = _direct_call_arguments(normalized_ghidra, child_name)
    normalized_native_calls = _direct_call_arguments(normalized_generated, child_name)
    if len(normalized_oracle_calls) != 1 or len(normalized_native_calls) != 1:
            return None
    normalized_ghidra_call = normalized_oracle_calls[0]
    normalized_generated_call = normalized_native_calls[0]
    if normalized_ghidra_call[2][1].strip() != "&" + first_copy.group("local"):
        return None
    if normalized_generated_call[2][1].strip() != vector_local:
        return None
    normalized_ghidra = replace_call(normalized_ghidra, normalized_ghidra_call)
    normalized_generated = replace_call(normalized_generated, normalized_generated_call)
    if normalized_ghidra is None or normalized_generated is None:
        return None
    return normalized_ghidra, normalized_generated


def normalize_generated_vector_lanes(
    ghidra_source: str, generated_source: str, *, report_text: str = ""
) -> str:
    """Flatten simple generated 16-byte vector aliases into their four-byte scalar memory lanes.

    This is intentionally limited to straight-line functions, plus one matching single-guard form, whose oracle
    declares pointer-to-16-byte parameters as four-byte or eight-byte scalar pointers. Four-byte pointers expand to
    four lanes; eight-byte pointers expand to two opaque qword lanes. Vector locals are expanded only when each used
    lane has a concrete source expression; non-stack vectors passed as complete values to calls retain their lane
    computations. Scalar temporaries stay explicit so repeated expression uses do not expand exponentially.
    Unsupported control flow, partial values, mixed-width lane writes, and unsupported widths keep the original text.
    """
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))

    def unwrap_single_guard_return(function: str) -> tuple[str, str, str] | None:
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening:
            return None
        body = function[opening + 1 : closing]
        guard = re.search(r"\bif\s*\(", body)
        if guard is None:
            return None
        declaration_text = body[: guard.start()]
        declarations = [statement.strip() for statement in declaration_text.split(";") if statement.strip()]
        declaration_pattern = re.compile(
            r"(?:undefined[1248]|int[1248]|uint[1248]|longlong|ulonglong|float4|float|double|char|short|int|uint|void_t)"
            r"\s+[A-Za-z_]\w*(?:\s*\[\s*16\s*\])?"
        )
        if any(declaration_pattern.fullmatch(statement) is None for statement in declarations):
            return None
        condition_open = body.find("(", guard.start())
        depth = 0
        quote: str | None = None
        condition_close = -1
        index = condition_open
        while index < len(body):
            character = body[index]
            if quote is not None:
                if character == "\\":
                    index += 1
                elif character == quote:
                    quote = None
            elif character in {"'", '"'}:
                quote = character
            elif character == "(":
                depth += 1
            elif character == ")":
                depth -= 1
                if depth == 0:
                    condition_close = index
                    break
            index += 1
        if condition_close < 0:
            return None
        condition = body[condition_open + 1 : condition_close].strip()
        block_open = condition_close + 1
        while block_open < len(body) and body[block_open].isspace():
            block_open += 1
        if block_open >= len(body) or body[block_open] != "{":
            return None
        block_close = body.find("}", block_open + 1)
        if block_close < 0 or "{" in body[block_open + 1 : block_close]:
            return None
        if body[block_close + 1 :].strip() != "return;":
            return None
        return declaration_text, condition, body[block_open + 1 : block_close]

    oracle_guard = unwrap_single_guard_return(ghidra)
    generated_guard = unwrap_single_guard_return(generated)
    guarded_condition: str | None = None
    guarded_declarations = ""
    if oracle_guard is not None or generated_guard is not None:
        if oracle_guard is None or generated_guard is None:
            return generated_source
        oracle_condition_key = re.sub(r"\s+", "", oracle_guard[1]).casefold()
        generated_condition_key = re.sub(r"\s+", "", generated_guard[1]).casefold()
        if oracle_condition_key != generated_condition_key:
            return generated_source
        guarded_condition = generated_guard[1]
        guarded_declarations = generated_guard[0]
        generated_open_for_guard = generated.find("{")
        generated = (
            generated[: generated_open_for_guard + 1]
            + guarded_declarations
            + generated_guard[2]
            + "\n}"
        )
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

    ghidra_body = ghidra[ghidra_open + 1 : ghidra.rfind("}")]
    oracle_stack_slot_widths: dict[int, int] = {}
    for type_name, local_name in re.findall(
        r"(?m)^\s*(undefined[1248]|int[1248]|uint[1248]|longlong|ulonglong|float|double)\s+"
        r"([A-Za-z_]\w*)\s*;",
        ghidra_body,
    ):
        slot = STACK_SLOT_RE.fullmatch(local_name)
        width = scalar_memory_type_width(type_name)
        if slot is not None and width in {4, 8}:
            oracle_stack_slot_widths[int(slot.group(1), 16)] = width
    verified_global_vector_loads = {
        int(address, 16)
        for address in re.findall(
            r"(?mi)^###\s+`0x[0-9A-Fa-f]+`\s+`MOVAPS\s+XMM\d+\s*,\s*"
            r"xmmword ptr\s+\[0x([0-9A-Fa-f]+)\]`\s*$",
            report_text,
        )
    }

    generated_vector_parameters: dict[str, int] = {}
    oracle_scalar_pointer_widths: dict[str, int] = {}
    oracle_float_pointer_parameters: set[str] = set()
    normalized_parameters: list[str] = []
    for oracle_parameter, native_parameter in zip(ghidra_parameters, generated_parameters):
        if oracle_parameter.strip().lower() == "void" and native_parameter.strip().lower() == "void":
            normalized_parameters.append("void")
            continue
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
            r"\s*undefined1\s*\(\s*\*\s*(?P<inner_name>[A-Za-z_]\w*)?\s*\)\s*"
            r"\[\s*16\s*\]\s*(?P<outer_name>[A-Za-z_]\w*)?\s*",
            native_parameter,
            re.IGNORECASE,
        )
        if vector is None:
            normalized_parameters.append(native_parameter.strip())
            continue
        native_name = vector.group("inner_name") or vector.group("outer_name")
        if native_name is None or (vector.group("inner_name") and vector.group("outer_name")):
            return generated_source
        if oracle_width not in {4, 8}:
            return generated_source
        oracle_names = parameter_names("void _(" + oracle_parameter + ")")
        if len(oracle_names) != 1:
            return generated_source
        oracle_name = oracle_names[0]
        normalized_parameters.append(
            re.sub(rf"\b{re.escape(oracle_name)}\b", native_name, oracle_parameter.strip())
        )
        generated_vector_parameters[native_name] = oracle_width
    if not generated_vector_parameters and not verified_global_vector_loads:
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
    vector_lane_widths: dict[str, int] = {name: 4 for name in vector_local_names}
    scalar_values: dict[str, str] = {}
    preserved_scalar_values: set[str] = set()
    scalar_stack_aliases: dict[str, str] = {}
    normalized_statements: list[str] = []
    statements = [statement.strip() for statement in body.split(";") if statement.strip()]
    vector_locals_passed_to_calls: set[str] = set()
    vector_cast_argument = re.compile(
        r"\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
        r"(?P<local>[A-Za-z_]\w*)"
    )
    for statement in statements:
        call = re.fullmatch(r"(?P<callee>[A-Za-z_]\w*)\s*\((?P<arguments>.*)\)", statement, re.DOTALL)
        if call is None:
            continue
        for argument in parameter_chunks("void _(" + call.group("arguments") + ")"):
            argument = argument.strip()
            cast = vector_cast_argument.fullmatch(argument)
            if cast is not None:
                argument = cast.group("local")
            else:
                address = re.fullmatch(r"&\s*([A-Za-z_]\w*)", argument)
                if address is not None:
                    argument = address.group(1)
            if argument in vector_local_names and STACK_SLOT_RE.fullmatch(argument) is None:
                vector_locals_passed_to_calls.add(argument)

    def stack_lane_name(local: str, lane: int, lane_width: int = 4) -> str | None:
        stack_slot = STACK_SLOT_RE.fullmatch(local)
        if stack_slot is None:
            return None
        base_offset = int(stack_slot.group(1), 16)
        lane_offset = lane * lane_width
        if lane_offset > base_offset:
            return None
        return f"STACK_{base_offset - lane_offset:X}"

    vector_load = re.compile(
        r"(?P<local>[A-Za-z_]\w*)\s*=\s*(?:\*\s*"
        r"(?:\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*)?"
        r"(?P<deref>[A-Za-z_]\w*)|"
        r"(?P<index_base>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]|"
        r"(?P<global_base>_?(?:DAT|UNK)_[0-9A-Fa-f]+))",
        re.IGNORECASE,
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

    def resolve_expression(expression: str, *, inline_scalar_values: bool = True) -> str | None:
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
        global_vector_lane = re.compile(
            r"(?P<prefix>_?(?:DAT|UNK)_)(?P<address>[0-9A-Fa-f]+)\s*\.\s*_"
            r"(?P<lane>0|4|8|12)_4_",
            re.IGNORECASE,
        )

        def replace_global_vector_lane(match: re.Match[str]) -> str:
            address = int(match.group("address"), 16) + int(match.group("lane"))
            return f"DAT_{address:X}"

        resolved = global_vector_lane.sub(replace_global_vector_lane, resolved)
        lane_reference = re.compile(r"\b(?P<local>[A-Za-z_]\w*)\s*\.\s*_(?P<lane>0|4|8|12)_4_")

        def replace_lane(match: re.Match[str]) -> str:
            local = match.group("local")
            values = vector_values.get(local)
            lane_index = int(match.group("lane")) // 4
            value = values[lane_index] if values is not None and lane_index < len(values) else None
            return value if value is not None else match.group(0)

        resolved = lane_reference.sub(replace_lane, resolved)
        if lane_reference.search(resolved):
            return None
        if inline_scalar_values:
            for name, value in scalar_values.items():
                if name not in preserved_scalar_values:
                    replacement = (
                        value
                        if re.fullmatch(r"(?:_?DAT_|_?UNK_|uRam)[0-9A-Fa-f]+", value.strip(), re.IGNORECASE)
                        else f"({value})"
                    )
                    resolved = re.sub(rf"\b{re.escape(name)}\b", replacement, resolved)
        return resolved

    def vector_memory_lanes(parameter: str, base_offset: int) -> list[str]:
        lane_width = oracle_scalar_pointer_widths.get(parameter)
        if lane_width not in {4, 8}:
            return []
        return [f"MEM({parameter}, 0x{base_offset + lane * lane_width:X})" for lane in range(16 // lane_width)]

    for statement in statements:
        if vector_declaration.fullmatch(statement) or scalar_declaration.fullmatch(statement):
            continue
        zero_store_match = vector_zero_store.fullmatch(statement)
        if zero_store_match is not None:
            parameter = zero_store_match.group("deref") or zero_store_match.group("index_base")
            lane_width = vector_lane_widths.get(parameter, oracle_scalar_pointer_widths.get(parameter))
            if parameter not in generated_vector_parameters or lane_width not in {4, 8}:
                return generated_source
            index_text = zero_store_match.group("index")
            index = (
                int(index_text, 16) if index_text is not None and index_text.lower().startswith("0x")
                else int(index_text) if index_text is not None
                else 0
            )
            base_offset = index * 16
            zero_value = "0.0" if lane_width == 4 else "0"
            normalized_statements.extend(
                f"MEM({parameter}, 0x{base_offset + lane * lane_width:X}) = {zero_value}"
                for lane in range(16 // lane_width)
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
                vector_lane_widths[local] = generated_vector_parameters[parameter]
            elif vector_match.group("index_base") in generated_vector_parameters:
                index_text = vector_match.group("index")
                index = int(index_text, 16) if index_text.lower().startswith("0x") else int(index_text, 10)
                parameter = vector_match.group("index_base")
                vector_values[local] = vector_memory_lanes(parameter, index * 16)
                vector_lane_widths[local] = generated_vector_parameters[parameter]
            elif vector_match.group("global_base") is not None:
                symbol = vector_match.group("global_base")
                address_match = re.search(r"([0-9A-Fa-f]+)$", symbol)
                slot = STACK_SLOT_RE.fullmatch(local)
                if address_match is None or slot is None:
                    return generated_source
                address = int(address_match.group(1), 16)
                if address not in verified_global_vector_loads:
                    return generated_source
                stack_offset = int(slot.group(1), 16)
                lane_width = next(
                    (
                        width
                        for width in (8, 4)
                        if all(
                            oracle_stack_slot_widths.get(stack_offset - lane * width) == width
                            for lane in range(16 // width)
                        )
                    ),
                    None,
                )
                if lane_width is None:
                    return generated_source
                vector_lane_widths[local] = lane_width
                vector_values[local] = [
                    f"DAT_{address + lane * lane_width:X}" for lane in range(16 // lane_width)
                ]
            elif vector_match.group("index_base") in vector_values:
                vector_values[local] = vector_values[vector_match.group("index_base")].copy()
                vector_lane_widths[local] = vector_lane_widths[vector_match.group("index_base")]
            else:
                return generated_source
            stack_local = stack_lane_name(local, 0, vector_lane_widths[local]) is not None
            preserve_call_value = (
                local in vector_locals_passed_to_calls and vector_lane_widths[local] == 4
            )
            if stack_local or preserve_call_value:
                values = vector_values[local]
                if any(value is None for value in values):
                    return generated_source
                for lane, value in enumerate(values):
                    resolved = resolve_expression(value or "")
                    target = stack_lane_name(local, lane, vector_lane_widths[local])
                    if target is None and preserve_call_value:
                        target = f"{local}._{lane * vector_lane_widths[local]}_4_"
                    if resolved is None or target is None:
                        return generated_source
                    normalized_statements.append(f"{target} = {resolved}")
            continue

        lane_match = vector_lane_write.fullmatch(statement)
        if lane_match is not None and lane_match.group("local") in vector_local_names:
            local = lane_match.group("local")
            if vector_lane_widths[local] != 4:
                return generated_source
            lane = int(lane_match.group("lane")) // 4
            raw_value = lane_match.group("value").strip()
            value = resolve_expression(lane_match.group("value"))
            if value is None:
                return generated_source
            vector_values[local][lane] = value
            target = stack_lane_name(local, lane, vector_lane_widths[local])
            if target is not None:
                normalized_statements.append(f"{target} = {value}")
            elif local in vector_locals_passed_to_calls and vector_lane_widths[local] == 4:
                normalized_statements.append(f"{local}._{lane * 4}_4_ = {value}")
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
                lane_width = vector_lane_widths[store_match.group("local")]
                normalized_statements.append(
                    f"MEM({parameter}, 0x{base_offset + lane * lane_width:X}) = {resolved}"
                )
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
                if oracle_scalar_pointer_widths.get(parameter) == 8:
                    normalized_statements.append(f"MEM({parameter}, 0x{base_offset:X}) = {value}")
                elif parameter in oracle_float_pointer_parameters and scalar_store.group("value").strip().lower() in {
                    "0", "0x0", "0x0000000000000000"
                }:
                    normalized_statements.extend(
                        (f"MEM({parameter}, 0x{base_offset:X}) = 0.0",
                         f"MEM({parameter}, 0x{base_offset + 4:X}) = 0.0")
                    )
                else:
                    return generated_source
            else:
                if parameter in oracle_float_pointer_parameters and value.lower() in {
                    "0", "0x0", "0x00000000"
                }:
                    value = "0.0"
                elif parameter in oracle_float_pointer_parameters and value.lower() == "0x3f800000":
                    value = "1.0"
                normalized_statements.append(f"MEM({parameter}, 0x{base_offset:X}) = {value}")
            continue

        global_assignment = re.fullmatch(
            r"(?P<symbol>(?:_?DAT_|_?UNK_|uRam)[0-9A-Fa-f]+)\s*=\s*(?P<value>.+)",
            statement,
            re.DOTALL,
        )
        if global_assignment is not None:
            value = resolve_expression(global_assignment.group("value"))
            if value is None:
                return generated_source
            normalized_statements.append(f"{global_assignment.group('symbol')} = {value}")
            continue

        scalar_assignment = re.fullmatch(r"(?P<local>[A-Za-z_]\w*)\s*=\s*(?P<value>.+)", statement, re.DOTALL)
        if scalar_assignment is not None and scalar_assignment.group("local") in scalar_local_names:
            local = scalar_assignment.group("local")
            value = resolve_expression(scalar_assignment.group("value"), inline_scalar_values=False)
            if value is None:
                return generated_source
            scalar_stack_aliases.pop(local, None)
            scalar_values[local] = value
            if re.fullmatch(r"(?:_?DAT_|_?UNK_|uRam)[0-9A-Fa-f]+", value.strip(), re.IGNORECASE):
                preserved_scalar_values.discard(local)
                continue
            normalized_statements.append(f"{local} = {value}")
            preserved_scalar_values.add(local)
            continue

        direct_call = re.fullmatch(r"(?P<callee>[A-Za-z_]\w*)\s*\((?P<arguments>.*)\)", statement, re.DOTALL)
        if direct_call is not None:
            arguments = parameter_chunks("void _(" + direct_call.group("arguments") + ")")
            if len(arguments) == 1 and not arguments[0]:
                arguments = []
            normalized_arguments: list[str] = []
            for argument in arguments:
                argument = argument.strip()
                vector_cast = re.fullmatch(
                    r"\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
                    r"(?P<local>[A-Za-z_]\w*)",
                    argument,
                )
                if vector_cast is not None and vector_cast.group("local") in vector_local_names:
                    argument = vector_cast.group("local")
                lane_argument = re.fullmatch(
                    r"(?P<local>[A-Za-z_]\w*)\s*\.\s*_(?P<lane>0|4|8|12)_4_", argument
                )
                if lane_argument is not None and lane_argument.group("local") in vector_values:
                    local = lane_argument.group("local")
                    if vector_lane_widths[local] != 4:
                        return generated_source
                    lane = int(lane_argument.group("lane")) // 4
                    if lane >= len(vector_values[local]) or vector_values[local][lane] is None:
                        return generated_source
                    stack_lane = stack_lane_name(local, lane, 4)
                    value = resolve_expression(vector_values[local][lane] or "")
                    if value is None:
                        return generated_source
                    normalized_arguments.append(stack_lane if stack_lane is not None else value)
                elif argument in scalar_stack_aliases:
                    normalized_arguments.append(scalar_stack_aliases[argument])
                elif argument in vector_local_names and stack_lane_name(argument, 0) is not None:
                    normalized_arguments.append(
                        "&" + stack_lane_name(argument, 0, vector_lane_widths[argument])
                        if vector_lane_widths[argument] == 8
                        else "&" + argument
                    )
                elif (vector_address := re.fullmatch(r"&\s*(?P<local>[A-Za-z_]\w*)", argument)) is not None and (
                    vector_address.group("local") in vector_local_names
                ):
                    normalized_arguments.append("&" + vector_address.group("local"))
                elif re.fullmatch(r"[A-Za-z_]\w*|(?:0[xX][0-9A-Fa-f]+|[0-9]+)", argument):
                    normalized_arguments.append(argument)
                else:
                    return generated_source
            normalized_statements.append(direct_call.group("callee") + "(" + ", ".join(normalized_arguments) + ")")
            for argument in arguments:
                argument = argument.strip()
                vector_cast = re.fullmatch(
                    r"\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
                    r"(?P<local>[A-Za-z_]\w*)",
                    argument,
                )
                vector_address = re.fullmatch(r"&\s*(?P<local>[A-Za-z_]\w*)", argument)
                bare_vector = argument if argument in vector_local_names else None
                local = (
                    vector_cast.group("local")
                    if vector_cast is not None
                    else vector_address.group("local")
                    if vector_address is not None
                    else bare_vector
                )
                if local is not None and local in vector_values:
                    stack_lanes = [
                        stack_lane_name(local, lane, vector_lane_widths[local])
                        for lane in range(len(vector_values[local]))
                    ]
                    if stack_lanes and all(lane is not None for lane in stack_lanes):
                        vector_values[local] = [lane for lane in stack_lanes]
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
        scalar_pointer_element_width(oracle_return + " result") in {4, 8}
    ):
        native_prefix = oracle_return + " " + native_name.group(1)
    normalized_signature = (
        native_prefix
        + generated_signature[signature_open: signature_open + 1]
        + ", ".join(normalized_parameters)
        + generated_signature[signature_close:]
    )
    if guarded_condition is not None and verified_global_vector_loads:
        declared_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", report_text)
        raw_instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", report_text)
        global_store_indices = [
            index
            for index, statement in enumerate(normalized_statements)
            if re.fullmatch(r"(?:_?DAT_|_?UNK_|uRam)[0-9A-Fa-f]+\s*=\s*.+", statement, re.DOTALL)
        ]
        vector_stack_assignments = [
            (index, int(match.group("offset"), 16), statement)
            for index, statement in enumerate(normalized_statements)
            if (
                match := re.fullmatch(
                    r"STACK_(?P<offset>[0-9A-Fa-f]+)\s*=\s*(?P<value>.+)", statement, re.DOTALL
                )
            ) is not None
            and re.search(r"\bSTACK_[0-9A-Fa-f]+\b|\b[A-Za-z_]\w*\s*\(", match.group("value")) is None
        ]
        has_vector_stack_transfer = any(
            re.fullmatch(r"MOVAPS\s+xmmword ptr\s+\[(?:RSP|RBP)(?:\s*[+-]\s*0x[0-9A-Fa-f]+)?\]\s*,\s*XMM\d+", item, re.IGNORECASE)
            for item in raw_instructions
        )
        complete_instruction_list = declared_count is not None and int(declared_count.group(1)) == len(raw_instructions)
        if (
            complete_instruction_list
            and has_vector_stack_transfer
            and len(global_store_indices) == 1
            and len(vector_stack_assignments) >= 8
        ):
            moved_indices = {index for index, _, _ in vector_stack_assignments}
            reordered = [
                statement for index, statement in enumerate(normalized_statements) if index not in moved_indices
            ]
            global_statement = normalized_statements[global_store_indices[0]]
            insertion_index = reordered.index(global_statement)
            ordered_vector_stores = [
                statement for _, _, statement in sorted(vector_stack_assignments, key=lambda item: -item[1])
            ]
            normalized_statements = (
                reordered[:insertion_index] + ordered_vector_stores + reordered[insertion_index:]
            )

    normalized_body = "{\n" + ";\n".join(normalized_statements) + (";" if normalized_statements else "") + "\n}"
    if guarded_condition is not None:
        normalized_inner_body = normalized_body[1:-1].strip()
        return (
            normalized_signature
            + " {\n"
            + guarded_declarations
            + f"if ({guarded_condition}) {{\n{normalized_inner_body}\n}}\nreturn;\n}}"
        )
    return normalized_signature + " " + normalized_body


def normalize_verified_function_pointer_constants(
    ghidra_source: str, generated_source: str, report_text: str
) -> str | None:
    """Replace a generated call-argument literal with a Ghidra function symbol only when LEA proves it.

    The report must contain a complete instruction list with an LEA of the same address before a call, Ghidra must
    name that address as a function argument, and ReCode must pass the literal as a direct call argument.
    """
    if "FUN_" not in ghidra_source or "0x" not in generated_source:
        return None
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    pcode = low_pcode.group(1)
    declared_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", pcode)
    instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", pcode)
    if declared_count is None or int(declared_count.group(1)) != len(instructions):
        return None

    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    function_addresses = set(
        int(address, 16)
        for address in re.findall(r"\b(?:thunk_)?FUN_([0-9A-Fa-f]+)\b", ghidra, re.IGNORECASE)
    )
    if not function_addresses:
        return None
    output = generated
    changed = False
    for address in function_addresses:
        address_text = f"{address:X}"
        lea_index = next(
            (
                index
                for index, instruction in enumerate(instructions)
                if re.fullmatch(
                    rf"LEA\s+[A-Z0-9]+\s*,\s*\[\s*0[xX]{address_text}\s*\]",
                    instruction.strip(),
                    re.IGNORECASE,
                )
            ),
            None,
        )
        if lea_index is None or not any(
            re.match(r"CALL\s", instruction.strip(), re.IGNORECASE)
            for instruction in instructions[lea_index + 1 :]
        ):
            continue
        symbol = f"FUN_{address_text}"
        oracle_call = re.compile(
            rf"\b[A-Za-z_]\w*\s*\([^;]*?\b(?:thunk_)?{re.escape(symbol)}\b[^;]*?\)",
            re.IGNORECASE | re.DOTALL,
        )
        generated_call = re.compile(
            rf"\b[A-Za-z_]\w*\s*\([^;]*?\b0[xX]{address_text}\b[^;]*?\)",
            re.IGNORECASE | re.DOTALL,
        )
        if oracle_call.search(ghidra) is None or generated_call.search(output) is None:
            continue
        literal = re.compile(rf"\b0[xX]{address_text}\b", re.IGNORECASE)
        output, count = generated_call.subn(
            lambda match: literal.sub(symbol, match.group(0), count=1), output, count=1
        )
        changed |= count > 0
    return output if changed else None


def normalize_verified_vector_pointer_stack_layout(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Align proven vector-pointer memory layout with scalar oracle pointers and stack aliases.

    This comparison-only rewrite requires complete Low-P-code and MOVAPS through the corresponding argument
    register. Generated 16-byte stack loads/stores are expanded only when the oracle declares contiguous 4- or
    8-byte stack slots at the same offsets.
    """
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open, generated_open = ghidra.find("{"), generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None
    oracle_parameters = parameter_chunks(ghidra[:ghidra_open])
    native_parameters = parameter_chunks(generated[:generated_open])
    if not oracle_parameters or len(oracle_parameters) != len(native_parameters):
        return None

    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    pcode = low_pcode.group(1)
    declared_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", pcode)
    instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", pcode)
    if declared_count is None or int(declared_count.group(1)) != len(instructions):
        return None

    registers = ("RCX", "RDX", "R8", "R9")
    parameter_pairs: dict[str, tuple[str, int]] = {}
    oracle_strides: dict[str, int] = {}
    native_strides: dict[str, int] = {}
    for index, (oracle_declaration, native_declaration) in enumerate(zip(oracle_parameters, native_parameters)):
        oracle_names = parameter_names("void _(" + oracle_declaration + ")")
        native_names = parameter_names("void _(" + native_declaration + ")")
        oracle_width = scalar_pointer_element_width(oracle_declaration)
        native_layout = _pointer_parameter_layout(native_declaration)
        if (
            len(oracle_names) != 1
            or len(native_names) != 1
            or oracle_width not in {4, 8}
            or native_layout is None
            or native_layout[0] != 16
            or index >= len(registers)
        ):
            continue
        register = registers[index]
        load_pattern = re.compile(
            rf"^MOVAPS\s+XMM\d+\s*,\s*xmmword ptr\s+\[{register}(?:\s*\+[^\]]+)?\]$",
            re.IGNORECASE,
        )
        if not any(load_pattern.match(instruction.strip()) for instruction in instructions):
            continue
        oracle_name, native_name = oracle_names[0], native_names[0]
        parameter_pairs[native_name] = (oracle_name, oracle_width)
        oracle_strides[oracle_name] = oracle_width
        native_strides[native_name] = 16
    if not parameter_pairs:
        return None

    stack_slots: dict[int, tuple[str, int]] = {}
    oracle_body = ghidra[ghidra_open + 1 : ghidra.rfind("}")]
    for type_name, local_name in re.findall(
        r"(?m)^\s*(undefined[1248]|int[1248]|uint[1248]|longlong|ulonglong|float|double)\s+"
        r"([A-Za-z_]\w*)\s*;",
        oracle_body,
    ):
        slot = STACK_SLOT_RE.fullmatch(local_name)
        width = scalar_memory_type_width(type_name)
        if slot is not None and width in {4, 8}:
            stack_slots[int(slot.group(1), 16)] = (local_name, width)
    if not stack_slots:
        return None

    def normalize_typed_reads(source: str, strides: dict[str, int]) -> str:
        opening = source.find("{")
        if opening < 0:
            return source
        prefix, body = source[: opening + 1], source[opening + 1 :]
        for parameter, stride in strides.items():
            scalar_type = r"(?:undefined[1248]|int[1248]|uint[1248]|float|double)"
            cast_byte = re.compile(
                rf"\*\s*\(\s*{scalar_type}\s*\*\s*\)\s*\(\s*\(\s*"
                rf"(?:longlong|int8|signed_64|int64_t)\s*\)\s*{re.escape(parameter)}\s*\+\s*"
                r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
            )
            body = cast_byte.sub(
                lambda match: f"MEM({parameter}, 0x{int(match.group('offset'), 0):X})", body
            )
            cast_index = re.compile(
                rf"\*\s*\(\s*{scalar_type}\s*\*\s*\)\s*\(\s*{re.escape(parameter)}\s*\+\s*"
                r"(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)"
            )
            body = cast_index.sub(
                lambda match: f"MEM({parameter}, 0x{int(match.group('index'), 0) * stride:X})", body
            )
        return prefix + body

    ghidra = normalize_pointer_parameter_array_accesses(normalize_typed_reads(ghidra, oracle_strides))
    generated = normalize_pointer_parameter_array_accesses(normalize_typed_reads(generated, native_strides))

    def aliases(source: str) -> dict[str, tuple[str, int]]:
        return {
            match.group("alias"): (match.group("parameter"), int(match.group("offset"), 16))
            for match in re.finditer(
                r"(?m)^\s*(?P<alias>[A-Za-z_]\w*)\s*=\s*PTRADD\s*\(\s*"
                r"(?P<parameter>[A-Za-z_]\w*)\s*,\s*0x(?P<offset>[0-9A-Fa-f]+)\s*\)\s*;",
                source,
            )
        }

    def resolve_alias_reads(source: str) -> str:
        for alias, (parameter, offset) in aliases(source).items():
            typed = re.compile(
                rf"\*\s*\(\s*(?:undefined[1248]|int[1248]|uint[1248]|float|double)\s*\*\s*\)\s*"
                rf"{re.escape(alias)}\b"
            )
            source = typed.sub(f"MEM({parameter}, 0x{offset:X})", source)
            source = re.sub(
                rf"(?<![\w*])\*\s*{re.escape(alias)}\b(?!\s*\[)",
                f"MEM({parameter}, 0x{offset:X})",
                source,
            )
        return source

    ghidra = resolve_alias_reads(ghidra)
    generated = resolve_alias_reads(generated)
    stack_vectors: set[int] = set()

    def scalar_stack_lanes(base: int) -> tuple[list[str], int] | None:
        for width in (8, 4):
            slots = [stack_slots.get(base - lane * width) for lane in range(16 // width)]
            if slots and all(slot is not None and slot[1] == width for slot in slots):
                return [slot[0] for slot in slots if slot is not None], width
        return None

    verified_globals = {
        int(match.group(1), 16)
        for match in re.finditer(
            r"(?mi)^###\s+`0x[0-9A-Fa-f]+`\s+`MOVAPS\s+XMM\d+\s*,\s*"
            r"xmmword ptr\s+\[0x([0-9A-Fa-f]+)\]`\s*$",
            report_text,
        )
    }
    body_start, body_end = generated.find("{") + 1, generated.rfind("}")
    body = generated[body_start:body_end]
    vector_load = re.compile(
        r"(?m)^(?P<indent>[ \t]*)axStack_(?P<slot>[0-9A-Fa-f]+)\s*=\s*(?P<value>[^;\n]+);[ \t]*$"
    )
    for match in list(vector_load.finditer(body))[::-1]:
        destinations = scalar_stack_lanes(int(match.group("slot"), 16))
        if destinations is None:
            continue
        local_names, lane_width = destinations
        value = match.group("value").strip()
        parameter: str | None = None
        offset: int | None = None
        global_address: int | None = None
        memory = re.fullmatch(r"MEM\((?P<parameter>[A-Za-z_]\w*),\s*0x(?P<offset>[0-9A-Fa-f]+)\)", value)
        if memory is not None and memory.group("parameter") in native_strides:
            parameter, offset = memory.group("parameter"), int(memory.group("offset"), 16)
        else:
            pointer = re.fullmatch(r"\*\s*(?P<alias>[A-Za-z_]\w*)", value)
            alias = aliases(generated).get(pointer.group("alias")) if pointer is not None else None
            if alias is not None and alias[0] in native_strides:
                parameter, offset = alias
            else:
                global_value = re.fullmatch(r"_?(?:DAT|UNK)_(?P<address>[0-9A-Fa-f]+)", value)
                if global_value is not None:
                    address = int(global_value.group("address"), 16)
                    if address in verified_globals:
                        global_address = address
        if global_address is None and (parameter is None or offset is None):
            continue
        stack_vectors.add(int(match.group("slot"), 16))
        assignments = []
        for lane, local_name in enumerate(local_names):
            lane_offset = lane * lane_width
            expression = (
                f"DAT_{global_address + lane_offset:X}"
                if global_address is not None
                else f"MEM({parameter}, 0x{offset + lane_offset:X})"
            )
            assignments.append(f"{match.group('indent')}{local_name} = {expression};")
        body = body[: match.start()] + "\n".join(assignments) + body[match.end() :]

    # Scalarize vector temporaries only for lane reads, retaining their original stack-independent lifetime.
    vector_temporaries = {
        match.group("local"): (match.group("parameter"), int(match.group("offset"), 16))
        for match in re.finditer(
            r"(?m)^\s*(?P<local>axVar\w*)\s*=\s*MEM\((?P<parameter>[A-Za-z_]\w*),\s*"
            r"0x(?P<offset>[0-9A-Fa-f]+)\)\s*;",
            body,
        )
        if match.group("parameter") in native_strides
    }
    for local, (parameter, offset) in vector_temporaries.items():
        body = re.sub(
            rf"\b{re.escape(local)}\s*\.\s*_(?P<lane>0|4|8|12)_4_",
            lambda match: f"MEM({parameter}, 0x{offset + int(match.group('lane')):X})",
            body,
        )

    # Expand only indexed stores whose generated declarator proves that each element is exactly 16 bytes.
    vector_store_offsets: dict[tuple[str, int], int] = {}
    raw_body = generated_source[generated_source.find("{") + 1 : generated_source.rfind("}")]
    for parameter in native_strides:
        indexed_store = re.compile(
            rf"(?m)^\s*{re.escape(parameter)}\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*=\s*[^;]+;"
        )
        for match in indexed_store.finditer(raw_body):
            index = int(match.group("index"), 0) if match.group("index").lower().startswith("0x") else int(match.group("index"))
            key = (parameter, index * 16)
            vector_store_offsets[key] = vector_store_offsets.get(key, 0) + 1
    for (parameter, destination), remaining in vector_store_offsets.items():
        store = re.compile(
            rf"(?m)^(?P<indent>[ \t]*)MEM\({re.escape(parameter)},\s*0x{destination:X}\)\s*=\s*"
            r"(?P<value>[^;\n]+);[ \t]*$"
        )
        for match in list(store.finditer(body)):
            if remaining <= 0:
                break
            memory = re.fullmatch(
                r"MEM\((?P<source>[A-Za-z_]\w*),\s*0x(?P<offset>[0-9A-Fa-f]+)\)",
                match.group("value").strip(),
            )
            if memory is None or memory.group("source") not in native_strides:
                continue
            source_offset = int(memory.group("offset"), 16)
            lane_width = parameter_pairs[parameter][1]
            assignments = [
                f"{match.group('indent')}MEM({parameter}, 0x{destination + lane * lane_width:X}) = "
                f"MEM({memory.group('source')}, 0x{source_offset + lane * lane_width:X});"
                for lane in range(16 // lane_width)
            ]
            body = body[: match.start()] + "\n".join(assignments) + body[match.end() :]
            remaining -= 1

    # An array local passed as a pointer is the address-of its first scalar oracle lane.
    for offset in stack_vectors:
        slot = stack_slots.get(offset)
        if slot is None:
            continue
        body = re.sub(
            rf"(?<=[(,])([ \t]*)axStack_{offset:X}(?=\s*[,\)])",
            rf"\1&{slot[0]}",
            body,
        )

    normalized_generated = generated[:body_start] + body + generated[body_end:]
    if normalized_generated == generated:
        return None
    return ghidra, normalized_generated


def normalize_verified_this_vector_lane_stack_pair(
    ghidra_source: str, generated_source: str, report_text: str, source_root: Path | None
) -> tuple[str, str] | None:
    """Match scalar oracle calculations to proven XMM lanes and replicated stack-vector stores.

    The rewrite requires a complete report with paired MOVAPS/SUBPS instructions through RCX, asserted class and
    nested-field offsets, and four identical generated lane stores into each matching oracle float stack group.
    """
    if source_root is None:
        return None
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open, generated_open = ghidra.find("{"), generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None

    class_size, class_offsets = verified_this_class_layout(source_root, ghidra)
    nested_offsets = verified_this_member_field_offsets(source_root)
    if class_size is None or not class_offsets or nested_offsets is None:
        return None
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    pcode = low_pcode.group(1)
    declared_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", pcode)
    instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", pcode)
    if declared_count is None or int(declared_count.group(1)) != len(instructions):
        return None

    movaps_offsets: dict[str, int] = {}
    subps_offsets: dict[str, int] = {}
    for instruction in instructions:
        movaps = re.fullmatch(
            r"MOVAPS\s+(?P<register>XMM\d+)\s*,\s*xmmword ptr\s+\[RCX(?:\s*\+\s*"
            r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+))?\]",
            instruction.strip(),
            re.IGNORECASE,
        )
        if movaps is not None:
            movaps_offsets[movaps.group("register").upper()] = (
                int(movaps.group("offset"), 0) if movaps.group("offset") is not None else 0
            )
        subps = re.fullmatch(
            r"SUBPS\s+(?P<register>XMM\d+)\s*,\s*xmmword ptr\s+\[RCX(?:\s*\+\s*"
            r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+))?\]",
            instruction.strip(),
            re.IGNORECASE,
        )
        if subps is not None:
            subps_offsets[subps.group("register").upper()] = (
                int(subps.group("offset"), 0) if subps.group("offset") is not None else 0
            )
    verified_pairs = {
        (left, subps_offsets[register])
        for register, left in movaps_offsets.items()
        if register in subps_offsets
    }
    if not verified_pairs:
        return None

    # Let asserted type layouts resolve the oracle's named nested fields before checking the instruction offsets.
    normalized_ghidra = normalize_this_memory_accesses(ghidra, None, nested_offsets, class_offsets)
    normalized_ghidra = re.sub(
        r"\*\s*\(\s*float\s*\*\s*\)\s*\(\s*\(\s*(?:longlong|int8|signed_64)\s*\)\s*"
        r"PTR\(this,\s*(?P<base>0x[0-9A-Fa-f]+|[0-9]+)\)\s*\+\s*"
        r"(?P<addend>0x[0-9A-Fa-f]+|[0-9]+)\s*\)",
        lambda match: f"MEM(this, 0x{int(match.group('base'), 0) + int(match.group('addend'), 0):X})",
        normalized_ghidra,
    )
    if any(
        not re.search(rf"\bMEM\s*\(\s*this\s*,\s*0x{offset:X}\s*\)", normalized_ghidra, re.IGNORECASE)
        for pair in verified_pairs
        for offset in pair
    ):
        return None

    scalar_stack_slots: dict[int, str] = {}
    oracle_body = normalized_ghidra[normalized_ghidra.find("{") + 1 : normalized_ghidra.rfind("}")]
    for type_name, local_name in re.findall(
        r"(?m)^\s*(undefined[1248]|int[1248]|uint[1248]|float|double)\s+([A-Za-z_]\w*)\s*;",
        oracle_body,
    ):
        slot = STACK_SLOT_RE.fullmatch(local_name)
        if slot is not None and scalar_memory_type_width(type_name) == 4:
            scalar_stack_slots[int(slot.group(1), 16)] = local_name

    body_start, body_end = generated_open + 1, generated.rfind("}")
    generated_body = generated[body_start:body_end]
    if re.search(r"\b(?:if|else|switch|while|for|do|goto)\b", generated_body):
        return None
    vector_lane_read = re.compile(
        r"SUB164\s*\(\s*\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
        r"\(\s*\(\s*int8\s*\)\s*this\s*\+\s*(?P<base>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)\s*,\s*"
        r"(?P<lane>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)",
        re.IGNORECASE,
    )
    vector_lane_matches = list(vector_lane_read.finditer(generated_body))
    verified_this_offsets = {offset for pair in verified_pairs for offset in pair}
    generated_this_offsets = {int(match.group("base"), 0) for match in vector_lane_matches}
    if generated_this_offsets != verified_this_offsets:
        return None

    def replace_vector_lane(match: re.Match[str]) -> str:
        base = int(match.group("base"), 0)
        lane = int(match.group("lane"), 0)
        if lane not in {0, 4, 8, 12} or not any(base == pair[0] or base == pair[1] for pair in verified_pairs):
            return match.group(0)
        return f"MEM(this, 0x{base + lane:X})"

    generated_body = vector_lane_read.sub(replace_vector_lane, generated_body)
    stack_lanes = re.compile(
        r"(?m)^[ \t]*(?P<vector>axStack_(?P<base>[0-9A-Fa-f]+))\s*\.\s*"
        r"_(?P<lane>0|4|8|12)_4_\s*=\s*(?P<value>[^;\n]+);[ \t]*$"
    )
    lane_groups: dict[str, dict[int, re.Match[str]]] = {}
    for match in stack_lanes.finditer(generated_body):
        lane_groups.setdefault(match.group("vector"), {})[int(match.group("lane"))] = match
    rename_pairs: dict[str, str] = {}
    stack_vector_names: dict[str, str] = {}
    expanded_stack_names: set[str] = set()
    lane_replacements: list[tuple[int, int, str]] = []
    for vector, lanes in lane_groups.items():
        if set(lanes) != {0, 4, 8, 12}:
            return None
        base = int(re.search(r"([0-9A-Fa-f]+)$", vector).group(1), 16)
        destinations = [scalar_stack_slots.get(base - lane) for lane in (0, 4, 8, 12)]
        if any(destination is None for destination in destinations):
            return None
        values = {match.group("value").strip() for match in lanes.values()}
        if len(values) != 1:
            return None
        value = next(iter(values))
        if re.fullmatch(r"[A-Za-z_]\w*", value) is None:
            return None
        base_name = destinations[0]
        if value in rename_pairs and rename_pairs[value] != base_name:
            return None
        rename_pairs[value] = base_name
        stack_vector_names[vector] = base_name
        for lane, destination in zip((0, 4, 8, 12), destinations):
            match = lanes[lane]
            replacement = "" if lane == 0 else f"{destination} = {value};"
            if lane != 0:
                expanded_stack_names.add(destination)
            lane_replacements.append((match.start(), match.end(), replacement))
    if not stack_vector_names:
        return None

    for start, end, replacement in sorted(lane_replacements, reverse=True):
        generated_body = generated_body[:start] + replacement + generated_body[end:]
    for value, base_name in rename_pairs.items():
        generated_body = re.sub(rf"\b{re.escape(value)}\b", base_name, generated_body)

    if expanded_stack_names:
        stack_assignment = re.compile(
            r"(?m)^(?P<indent>[ \t]*)(?P<name>(?:local|uStack|fStack)_[0-9A-Fa-f]+)\s*=\s*"
            r"(?P<value>[A-Za-z_]\w*)\s*;[ \t]*$"
        )
        assignments = [match for match in stack_assignment.finditer(generated_body)
                       if match.group("name") in expanded_stack_names]
        if len(assignments) == len(expanded_stack_names):
            first, last = min(assignments, key=lambda match: match.start()), max(
                assignments, key=lambda match: match.end()
            )
            region = generated_body[first.start() : last.end()]
            if len(stack_assignment.findall(region)) == len(assignments):
                oracle_order = [
                    match.group(1)
                    for match in re.finditer(
                        r"(?m)^\s*((?:local|uStack|fStack)_[0-9A-Fa-f]+)\s*=", normalized_ghidra
                    )
                ]
                oracle_rank = {name: index for index, name in enumerate(oracle_order)}
                if expanded_stack_names.issubset(oracle_rank):
                    by_name = {match.group("name"): match.group("value") for match in assignments}
                    indent = first.group("indent")
                    ordered = sorted(expanded_stack_names, key=lambda name: oracle_rank[name])
                    replacement = "\n".join(f"{indent}{name} = {by_name[name]};" for name in ordered)
                    generated_body = generated_body[: first.start()] + replacement + generated_body[last.end() :]
    for vector, base_name in stack_vector_names.items():
        generated_body = re.sub(
            rf"(?<=[(,])([ \t]*){re.escape(vector)}(?=\s*[,\)])",
            rf"\1&{base_name}",
            generated_body,
        )
    generated_body = re.sub(
        r"(?m)^\s*(?P<local>local_[0-9A-Fa-f]+)\s*=\s*\1\s*;\s*$", "", generated_body
    )
    normalized_generated = generated[:body_start] + generated_body + generated[body_end:]
    return (
        strip_local_declaration_statements(normalized_ghidra),
        strip_local_declaration_statements(normalized_generated),
    )


@lru_cache(maxsize=256)
def _cached_ghidra_signature(report_path: str) -> tuple[str, tuple[str, ...]] | None:
    """Cache only compact signature data for up to 256 linked reports during a full scan."""
    path = Path(report_path)
    try:
        report_text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    source = extract_ghidra_function(report_text)
    if source is None:
        return None
    function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    opening = function.find("{")
    if opening < 0:
        return None
    signature = function[:opening]
    bounds = function_parameter_bounds(signature)
    if bounds is None:
        return None
    parameter_open, parameter_close = bounds
    prefix = signature[:parameter_open].strip()
    function_name = re.search(r"([A-Za-z_]\w*)\s*$", prefix)
    if function_name is None:
        return None
    return_type = prefix[: function_name.start()].strip()
    parameters = parameter_chunks("void _( " + signature[parameter_open + 1 : parameter_close] + ")")
    if len(parameters) == 1 and not parameters[0]:
        parameters = []
    return return_type, tuple(parameters)


def _direct_call_arguments(source: str, callee_name: str) -> list[tuple[int, int, list[str]]]:
    """Return balanced direct-call argument spans without parsing or copying the full source file."""
    matches: list[tuple[int, int, list[str]]] = []
    name_pattern = re.compile(rf"\b{re.escape(callee_name)}\s*\(", re.IGNORECASE)
    for match in name_pattern.finditer(source):
        opening = source.find("(", match.start(), match.end())
        if opening < 0:
            continue
        depth = 1
        closing = opening + 1
        while closing < len(source) and depth:
            if source[closing] == "(":
                depth += 1
            elif source[closing] == ")":
                depth -= 1
            closing += 1
        if depth:
            continue
        closing -= 1
        if re.match(r"\s*;", source[closing + 1 :]) is None:
            continue
        arguments = parameter_chunks("void _( " + source[opening + 1 : closing] + ")")
        if len(arguments) == 1 and not arguments[0]:
            arguments = []
        matches.append((opening, closing, arguments))
    return matches


def _verified_preserved_rcx_at_call(report_text: str, target_address: str) -> bool:
    """Prove the Windows x64 first argument remains in RCX at one exact linked call site."""
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return False
    headers = list(
        re.finditer(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]*)`\s*$", low_pcode.group(1))
    )
    target = int(target_address, 16)
    call_indices = [
        index
        for index, header in enumerate(headers)
        if (call := re.fullmatch(r"CALL\s+(?:0x)?([0-9A-Fa-f]+)", header.group(1), re.IGNORECASE))
        is not None
        and int(call.group(1), 16) == target
    ]
    if len(call_indices) != 1:
        return False
    call_index = call_indices[0]
    instructions = [header.group(1).strip() for header in headers[:call_index]]
    preserved_registers = {"RBX", "RBP", "RSI", "RDI", "R12", "R13", "R14", "R15"}
    rcx_aliases = {"RCX", "ECX", "CX", "CL", "CH"}
    saved_index = next(
        (
            index
            for index, instruction in enumerate(instructions)
            if (move := re.fullmatch(r"MOV\s+(RBX|RBP|RSI|RDI|R1[2-5])\s*,\s*RCX", instruction, re.IGNORECASE))
            is not None
            and move.group(1).upper() in preserved_registers
        ),
        None,
    )
    if saved_index is None:
        return False
    for instruction in instructions:
        mnemonic, _, operands = instruction.partition(" ")
        destination = operands.split(",", 1)[0].strip().upper()
        if destination in rcx_aliases:
            return False
        if mnemonic.upper() in {"LOOP", "LOOPE", "LOOPNE"}:
            return False
    return True


def normalize_verified_forwarded_vector_pointer_call(
    ghidra_source: str,
    generated_source: str,
    report_text: str,
    report_path: Path,
) -> tuple[str, str] | None:
    """Repair only Ghidra's scalarized vector-call signature when a linked prototype and raw call prove pointers.

    The fast rejection checks require a vector-pointer generated signature, one linked local call, and a Ghidra
    call that passes a stack local where generated source forwards its first parameter. The linked callee's
    prototype must confirm pointer arguments. The first-argument rewrite additionally requires Low-P-code
    disassembly to preserve RCX from function entry through the exact call (Windows x64 ABI). No body operation
    other than that proven argument alias and pointer-type rendering is changed.
    """
    generated_function = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    if not re.search(r"undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]", generated_function):
        return None
    ghidra_function = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated_open = generated_function.find("{")
    ghidra_open = ghidra_function.find("{")
    if generated_open < 0 or ghidra_open < 0:
        return None
    generated_signature = generated_function[:generated_open]
    ghidra_signature = ghidra_function[:ghidra_open]
    generated_bounds = function_parameter_bounds(generated_signature)
    ghidra_bounds = function_parameter_bounds(ghidra_signature)
    if generated_bounds is None or ghidra_bounds is None:
        return None
    generated_parameters = parameter_chunks(
        "void _( " + generated_signature[generated_bounds[0] + 1 : generated_bounds[1]] + ")"
    )
    ghidra_parameters = parameter_chunks(
        "void _( " + ghidra_signature[ghidra_bounds[0] + 1 : ghidra_bounds[1]] + ")"
    )
    if len(generated_parameters) != len(ghidra_parameters) or not generated_parameters:
        return None
    caller_parameter_names: list[str] = []
    for oracle_parameter, generated_parameter in zip(ghidra_parameters, generated_parameters):
        oracle_names = parameter_names("void _( " + oracle_parameter + ")")
        generated_names = parameter_names("void _( " + generated_parameter + ")")
        if len(oracle_names) != 1 or len(generated_names) != 1 or oracle_names[0] != generated_names[0]:
            return None
        caller_parameter_names.append(oracle_names[0])

    # Restrict report I/O to the rare signature/call shape this normalizer can safely correct.
    if not re.search(r"(?i)\b(?:undefined[1248]|int[1248]|uint[1248])\s+param_\d+\b", ghidra_signature):
        return None
    called_section = re.search(r"(?ms)^###\s+Functions called\s*\n(.*?)(?=^###\s|\Z)", report_text)
    if called_section is None:
        return None
    linked = re.compile(
        r"^\s*-\s+\[(FUN_[0-9A-Fa-f]+\.md)\]\([^)]+\).*?`([^`]+)`\s+at\s+`0x([0-9A-Fa-f]+)`\s*$"
    )
    candidates: list[tuple[str, str, str]] = []
    for line in called_section.group(1).splitlines():
        match = linked.match(line)
        if match is None or Path(match.group(1)).stem.upper() != f"FUN_{match.group(3).upper()}":
            continue
        target_name = match.group(2)
        if _direct_call_arguments(ghidra_function[ghidra_open + 1 :], target_name) and _direct_call_arguments(
            generated_function[generated_open + 1 :], target_name
        ):
            candidates.append((match.group(1), target_name, match.group(3)))
    if len(candidates) != 1:
        return None
    target_file, target_name, target_address = candidates[0]
    oracle_calls = _direct_call_arguments(ghidra_function[ghidra_open + 1 :], target_name)
    generated_calls = _direct_call_arguments(generated_function[generated_open + 1 :], target_name)
    if len(oracle_calls) != 1 or len(generated_calls) != 1:
        return None
    oracle_open, oracle_close, oracle_arguments = oracle_calls[0]
    _, _, generated_arguments = generated_calls[0]
    callee_summary = _cached_ghidra_signature(str(report_path.with_name(target_file).resolve()))
    if callee_summary is None:
        return None
    callee_return, callee_parameters = callee_summary
    if (
        len(oracle_arguments) != len(callee_parameters)
        or len(generated_arguments) != len(callee_parameters)
        or not callee_parameters
    ):
        return None
    callee_parameter_names = [
        names[0] if len(names := parameter_names("void _( " + parameter + ")")) == 1 else ""
        for parameter in callee_parameters
    ]
    callee_parameter_types = [
        re.sub(rf"\b{re.escape(name)}\b", "", parameter).strip()
        for parameter, name in zip(callee_parameters, callee_parameter_names)
    ]
    pointer_indices = {
        index
        for index, parameter in enumerate(callee_parameters)
        if scalar_pointer_element_width(parameter) in {4, 8}
    }
    if not pointer_indices or 0 not in pointer_indices:
        return None
    first_name = caller_parameter_names[0]
    if (
        not STACK_SLOT_RE.fullmatch(oracle_arguments[0].strip())
        or generated_arguments[0].strip() != first_name
        or not _verified_preserved_rcx_at_call(report_text, target_address)
    ):
        return None

    updated_parameters = list(ghidra_parameters)
    changed = False
    for index in pointer_indices:
        oracle_argument = oracle_arguments[index].strip()
        generated_argument = generated_arguments[index].strip()
        if index == 0:
            parameter_name = first_name
        elif oracle_argument == generated_argument and oracle_argument in caller_parameter_names:
            parameter_name = oracle_argument
        else:
            continue
        caller_index = caller_parameter_names.index(parameter_name)
        if scalar_pointer_element_width(updated_parameters[caller_index]) is not None:
            continue
        pointer_type = callee_parameter_types[index]
        if scalar_pointer_element_width(pointer_type + " result") not in {4, 8}:
            continue
        updated_parameters[caller_index] = pointer_type + " " + parameter_name
        changed = True

    updated_arguments = list(oracle_arguments)
    updated_arguments[0] = first_name
    changed = changed or updated_arguments[0] != oracle_arguments[0].strip()
    if not changed:
        return None
    updated_call = ghidra_function[: ghidra_open + 1]
    body_start = ghidra_open + 1
    absolute_open = body_start + oracle_open
    absolute_close = body_start + oracle_close
    updated_call += ghidra_function[body_start:absolute_open + 1]
    updated_call += ", ".join(updated_arguments)
    updated_call += ghidra_function[absolute_close:]
    ghidra_function = updated_call

    # The child returns the same pointer passed in arg0; when the caller returns that parameter, inherit its
    # proven pointer type instead of keeping Ghidra's stale integer return type.
    return_expressions = re.findall(r"\breturn\s+([A-Za-z_]\w*)\s*;", ghidra_function[ghidra_open + 1 :])
    child_return_width = scalar_pointer_element_width(callee_return + " result")
    first_parameter_width = scalar_pointer_element_width(callee_parameters[0])
    signature_prefix = ghidra_signature[: ghidra_bounds[0]].strip()
    function_name_match = re.search(r"([A-Za-z_]\w*)\s*$", signature_prefix)
    if function_name_match is None:
        return None
    updated_prefix = signature_prefix
    if (
        return_expressions == [first_name]
        and child_return_width in {4, 8}
        and child_return_width == first_parameter_width
    ):
        old_return = signature_prefix[: function_name_match.start()].strip()
        if re.fullmatch(r"(?:undefined[1248]|int[1248]|uint[1248]|longlong|ulonglong|int64_t|uint64_t)", old_return):
            updated_prefix = callee_parameter_types[0] + " " + function_name_match.group(1)
    ghidra_signature = (
        updated_prefix
        + ghidra_signature[ghidra_bounds[0] : ghidra_bounds[0] + 1]
        + ", ".join(updated_parameters)
        + ghidra_signature[ghidra_bounds[1] :]
    )
    normalized_ghidra = ghidra_signature + ghidra_function[ghidra_open:]
    return normalized_ghidra, generated_source


def normalize_verified_conditional_vector_copy_pair(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Compare a two-path 16-byte MOVAPS copy against Ghidra's four scalar lane accesses.

    This is restricted to one branch with a returned pointer, one branch loading a fixed nonzero offset, four
    matching dword lanes, and one aligned vector store. The report's raw instruction headings must prove both
    loads, the same XMM register, the store destination, and the output-argument register. No values, conditions,
    calls, or branch order are removed; only the vector grouping becomes explicit byte-offset memory accesses.
    """

    instruction_text = re.findall(r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`([^`]*)`\s*$", report_text)
    movaps = [instruction for instruction in instruction_text if re.match(r"MOVAPS\b", instruction, re.IGNORECASE)]
    load_pattern = re.compile(
        r"MOVAPS\s+(?P<vector>XMM\d+)\s*,\s*xmmword ptr\s+\[RAX"
        r"(?:\s*\+\s*(?P<offset>0x[0-9A-Fa-f]+|[0-9]+))?\]",
        re.IGNORECASE,
    )
    store_pattern = re.compile(
        r"MOVAPS\s+xmmword ptr\s+\[RBX\]\s*,\s*(?P<vector>XMM\d+)", re.IGNORECASE
    )
    loads = [match for instruction in movaps if (match := load_pattern.fullmatch(instruction)) is not None]
    stores = [match for instruction in movaps if (match := store_pattern.fullmatch(instruction)) is not None]
    if len(movaps) != 3 or len(loads) != 2 or len(stores) != 1:
        return None
    vector_register = loads[0].group("vector").upper()
    if any(match.group("vector").upper() != vector_register for match in loads + stores):
        return None
    raw_offsets = [
        int(match.group("offset"), 16)
        if match.group("offset") is not None and match.group("offset").lower().startswith("0x")
        else int(match.group("offset")) if match.group("offset") is not None
        else 0
        for match in loads
    ]
    nonzero_offsets = [offset for offset in raw_offsets if offset > 0]
    if len(nonzero_offsets) != 1 or 0 not in raw_offsets or nonzero_offsets[0] % 4 != 0:
        return None
    field_offset = nonzero_offsets[0]
    if not any(re.fullmatch(r"MOV\s+RBX\s*,\s*RDX", instruction, re.IGNORECASE) for instruction in instruction_text):
        return None

    def split_simple_if_else(source: str) -> tuple[str, str, str, str, str, str] | None:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening:
            return None
        body = function[opening + 1 : closing]
        if body.count("{") != 2 or body.count("}") != 2:
            return None
        match = re.fullmatch(
            r"(?P<prefix>.*?)\bif\s*\((?P<condition>[^()]+)\)\s*\{(?P<then>[^{}]*)\}"
            r"\s*else\s*\{(?P<else>[^{}]*)\}(?P<suffix>.*)",
            body,
            re.DOTALL,
        )
        if match is None:
            return None
        return (
            function[: opening + 1],
            match.group("prefix"),
            match.group("condition"),
            match.group("then"),
            match.group("else"),
            match.group("suffix"),
        )

    def statements(block: str) -> list[str]:
        return [statement.strip() for statement in block.split(";") if statement.strip()]

    def assignment(statement: str) -> tuple[str, str] | None:
        match = re.fullmatch(r"(?P<name>[A-Za-z_]\w*)\s*=\s*(?P<value>.+)", statement, re.DOTALL)
        return (match.group("name"), match.group("value").strip()) if match is not None else None

    def scalar_read(value: str) -> tuple[str, int, str] | None:
        direct = re.fullmatch(r"\*\s*(?P<base>[A-Za-z_]\w*)", value)
        if direct is not None:
            return direct.group("base"), 0, "pointer"
        indexed = re.fullmatch(r"(?P<base>[A-Za-z_]\w*)\s*\[\s*(?P<index>[0-3])\s*\]", value)
        if indexed is not None:
            return indexed.group("base"), int(indexed.group("index")) * 4, "pointer"
        typed = re.fullmatch(
            r"\*\s*\(\s*undefined4\s*\*\s*\)\s*\(\s*(?P<base>[A-Za-z_]\w*)\s*\+\s*"
            r"(?P<offset>0x[0-9A-Fa-f]+|[0-9]+)\s*\)",
            value,
        )
        if typed is not None:
            text = typed.group("offset")
            offset = int(text, 16) if text.lower().startswith("0x") else int(text, 10)
            return typed.group("base"), offset, "field"
        return None

    def parse_oracle_branch(block: str) -> tuple[str, dict[int, tuple[str, str]]] | None:
        parsed: list[tuple[str, str, int, str]] = []
        other_statements: list[str] = []
        for statement in statements(block):
            item = assignment(statement)
            read = scalar_read(item[1]) if item is not None else None
            if item is not None and read is not None:
                base, offset, kind = read
                parsed.append((item[0], base, offset, kind))
            else:
                other_statements.append(statement)
        if len(parsed) != 4 or len({item[0] for item in parsed}) != 4:
            return None
        kinds = {item[3] for item in parsed}
        bases = {item[1] for item in parsed}
        offsets = sorted(item[2] for item in parsed)
        if kinds == {"pointer"} and len(bases) == 1 and offsets == [0, 4, 8, 12]:
            kind = "pointer"
            base = parsed[0][1]
            if len(other_statements) != 1:
                return None
            pointer_assignment = assignment(other_statements[0])
            if pointer_assignment is None or pointer_assignment[0] != base or "(" not in pointer_assignment[1]:
                return None
        elif kinds == {"field"} and len(bases) == 1 and offsets == [field_offset + lane for lane in (0, 4, 8, 12)]:
            kind = "field"
            base = parsed[0][1]
            if other_statements:
                return None
        else:
            return None
        by_offset = {
            (offset if kind == "pointer" else offset - field_offset): (name, base_name)
            for name, base_name, offset, _ in parsed
        }
        return kind, by_offset

    def scalar_vector_load(value: str) -> tuple[str, int, str] | None:
        direct = re.fullmatch(r"\*\s*(?P<base>[A-Za-z_]\w*)", value)
        if direct is not None:
            return direct.group("base"), 0, "pointer"
        typed = re.fullmatch(
            r"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
            r"\(\s*(?P<base>[A-Za-z_]\w*)\s*\+\s*(?P<offset>0x[0-9A-Fa-f]+|[0-9]+)\s*\)",
            value,
        )
        if typed is not None:
            text = typed.group("offset")
            offset = int(text, 16) if text.lower().startswith("0x") else int(text, 10)
            return typed.group("base"), offset, "field"
        return None

    def parse_generated_branch(block: str, vector_name: str) -> tuple[str, dict[int, tuple[str, str]], list[str]] | None:
        branch_statements = statements(block)
        vector_loads = [
            (index, item[1])
            for index, statement in enumerate(branch_statements)
            if (item := assignment(statement)) is not None and item[0] == vector_name
        ]
        if len(vector_loads) != 1:
            return None
        load_index, load_expression = vector_loads[0]
        source = scalar_vector_load(load_expression)
        if source is None:
            return None
        base, base_offset, kind = source
        lane_pattern = re.compile(
            rf"(?P<name>[A-Za-z_]\w*)\s*=\s*{re.escape(vector_name)}\s*\.\s*_"
            r"(?P<offset>0|4|8|12)_4_"
        )
        lane_map: dict[int, tuple[str, str]] = {}
        for statement in branch_statements[load_index + 1 :]:
            match = lane_pattern.fullmatch(statement)
            if match is not None:
                lane_map[int(match.group("offset"))] = (match.group("name"), base)
        if set(lane_map) != {0, 4, 8, 12} or len(lane_map) != 4:
            return None
        if branch_statements[load_index + 1 :] and len(branch_statements[load_index + 1 :]) != 4:
            return None
        prefix_statements = branch_statements[:load_index]
        if kind == "pointer":
            pointer_assignments = [assignment(statement) for statement in prefix_statements]
            if (
                len(pointer_assignments) != 1
                or pointer_assignments[0] is None
                or pointer_assignments[0][0] != base
                or "(" not in pointer_assignments[0][1]
            ):
                return None
        elif prefix_statements:
            return None
        if len(branch_statements) != load_index + 5:
            return None
        return kind, lane_map, prefix_statements

    def output_parameter(signature: str) -> str | None:
        chunks = parameter_chunks(signature)
        if "__thiscall" in signature:
            chunks = [chunk for chunk in chunks if parameter_names("void _(" + chunk + ")") != ["this"]]
        candidates: list[str] = []
        for chunk in chunks:
            width = scalar_pointer_element_width(chunk)
            names = parameter_names("void _(" + chunk + ")")
            if width == 4 and len(names) == 1:
                candidates.append(names[0])
        return candidates[0] if len(candidates) == 1 else None

    def output_store(statement: str, parameter: str) -> tuple[int, str] | None:
        first = re.fullmatch(rf"\*\s*{re.escape(parameter)}\s*=\s*(?P<value>[A-Za-z_]\w*)", statement)
        if first is not None:
            return 0, first.group("value")
        indexed = re.fullmatch(
            rf"{re.escape(parameter)}\s*\[\s*(?P<index>[1-3])\s*\]\s*=\s*(?P<value>[A-Za-z_]\w*)",
            statement,
        )
        return (int(indexed.group("index")) * 4, indexed.group("value")) if indexed is not None else None

    ghidra_parts = split_simple_if_else(ghidra_source)
    generated_parts = split_simple_if_else(generated_source)
    if ghidra_parts is None or generated_parts is None:
        return None
    ghidra_signature = ghidra_parts[0][: ghidra_parts[0].find("{")]
    generated_signature = generated_parts[0][: generated_parts[0].find("{")]
    ghidra_output = output_parameter(ghidra_signature)
    generated_output = output_parameter(generated_signature)
    if ghidra_output is None or generated_output is None:
        return None

    oracle_then = parse_oracle_branch(ghidra_parts[3])
    oracle_else = parse_oracle_branch(ghidra_parts[4])
    if oracle_then is None or oracle_else is None:
        return None
    if {oracle_then[0], oracle_else[0]} != {"pointer", "field"}:
        return None
    pointer_oracle = oracle_then if oracle_then[0] == "pointer" else oracle_else
    field_oracle = oracle_then if oracle_then[0] == "field" else oracle_else
    if sorted(field_oracle[1]) != [0, 4, 8, 12]:
        return None

    generated_function = extract_first_function(
        strip_preprocessor_lines(strip_comments(generated_source))
    )
    vector_declarations = re.findall(
        r"\bundefined1\s+(?P<name>[A-Za-z_]\w*)\s*\[\s*16\s*\]\s*;", generated_function
    )
    if len(vector_declarations) != 1:
        return None
    vector_name = vector_declarations[0]
    generated_then = parse_generated_branch(generated_parts[3], vector_name)
    generated_else = parse_generated_branch(generated_parts[4], vector_name)
    if generated_then is None or generated_else is None:
        return None
    if generated_then[0] != oracle_then[0] or generated_else[0] != oracle_else[0]:
        return None
    if any(oracle_then[1][lane][0] != oracle_else[1][lane][0] for lane in (0, 4, 8, 12)):
        return None
    if any(generated_then[1][lane][0] != generated_else[1][lane][0] for lane in (0, 4, 8, 12)):
        return None
    generated_pointer = generated_then if generated_then[0] == "pointer" else generated_else

    def normalize_oracle_branch(block: str, branch: tuple[str, dict[int, tuple[str, str]]]) -> str:
        statements_out: list[str] = []
        lanes_by_name = {name: offset for offset, (name, _) in branch[1].items()}
        for statement in statements(block):
            item = assignment(statement)
            if item is None or item[0] not in lanes_by_name:
                statements_out.append(statement)
                continue
            offset = lanes_by_name[item[0]]
            read = scalar_read(item[1])
            assert read is not None
            statements_out.append(f"{item[0]} = MEM({read[0]}, 0x{read[1]:X})")
        return ";\n".join(statements_out)

    def normalize_generated_branch(
        block: str, branch: tuple[str, dict[int, tuple[str, str]], list[str]]
    ) -> str:
        kind, lanes, prefix_statements = branch
        source = next(
            parsed
            for statement in statements(block)
            if (item := assignment(statement)) is not None
            and item[0] == vector_name
            and (parsed := scalar_vector_load(item[1])) is not None
        )
        base, base_offset, _ = source
        statements_out = list(prefix_statements)
        for lane in (0, 4, 8, 12):
            local = lanes[lane][0]
            statements_out.append(f"{local} = MEM({base}, 0x{base_offset + lane:X})")
        rendered = ";\n".join(statements_out)
        if kind == "pointer":
            rendered = re.sub(
                r"\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*",
                "",
                rendered,
            )
        return rendered

    def normalize_oracle_suffix(suffix: str) -> str | None:
        parts = statements(suffix)
        if len(parts) != 5 or parts[-1] != f"return {ghidra_output}":
            return None
        stores = [output_store(statement, ghidra_output) for statement in parts[:-1]]
        if any(store is None for store in stores):
            return None
        parsed_stores = [store for store in stores if store is not None]
        expected_lanes = pointer_oracle[1]
        if [(offset, value) for offset, value in parsed_stores] != [
            (offset, expected_lanes[offset][0]) for offset in (0, 4, 8, 12)
        ]:
            return None
        return ";\n".join(
            [f"MEM({ghidra_output}, 0x{offset:X}) = {value}" for offset, value in parsed_stores]
            + [parts[-1]]
        )

    generated_suffix_parts = statements(generated_parts[5])
    generated_lane_stores: dict[int, str] = {}
    for statement in generated_suffix_parts:
        lane_store = re.fullmatch(
            rf"{re.escape(vector_name)}\s*\.\s*_(0|4|8|12)_4_\s*=\s*(?P<value>[A-Za-z_]\w*)",
            statement,
        )
        if lane_store is not None:
            generated_lane_stores[int(lane_store.group(1))] = lane_store.group("value")
    store_statement = re.compile(
        rf"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
        rf"{re.escape(generated_output)}\s*=\s*{re.escape(vector_name)}"
    )
    vector_stores = [statement for statement in generated_suffix_parts if store_statement.fullmatch(statement)]
    generated_return = f"return {generated_output}"
    allowed_suffix_count = len(generated_lane_stores) + len(vector_stores) + (generated_return in generated_suffix_parts)
    if (
        set(generated_lane_stores) != {0, 4, 8, 12}
        or any(generated_lane_stores[lane] != generated_pointer[1][lane][0] for lane in (0, 4, 8, 12))
        or len(vector_stores) != 1
        or generated_suffix_parts.count(generated_return) != 1
        or len(generated_suffix_parts) != allowed_suffix_count
    ):
        return None
    normalized_oracle_suffix = normalize_oracle_suffix(ghidra_parts[5])
    if normalized_oracle_suffix is None:
        return None
    normalized_generated_suffix = ";\n".join(
        [
            f"MEM({generated_output}, 0x{lane:X}) = {generated_lane_stores[lane]}"
            for lane in (0, 4, 8, 12)
        ]
        + [generated_return]
    )

    def render(parts: tuple[str, str, str, str, str, str], then_block: str, else_block: str, suffix: str) -> str:
        return (
            parts[0]
            + parts[1]
            + "if ("
            + parts[2]
            + ") {\n"
            + then_block
            + "\n} else {\n"
            + else_block
            + "\n}"
            + suffix
            + "}"
        )

    normalized_ghidra = render(
        ghidra_parts,
        normalize_oracle_branch(ghidra_parts[3], oracle_then),
        normalize_oracle_branch(ghidra_parts[4], oracle_else),
        normalized_oracle_suffix,
    )
    normalized_generated = render(
        generated_parts,
        normalize_generated_branch(generated_parts[3], generated_then),
        normalize_generated_branch(generated_parts[4], generated_else),
        normalized_generated_suffix,
    )
    return (
        strip_local_declaration_statements(normalized_ghidra),
        strip_local_declaration_statements(normalized_generated),
    )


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


def normalize_verified_global_pointer_initializers(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Canonicalize a pure pointer-table initializer against its Low-P-code stores and constant values.

    The oracle and generated C bodies must contain only ordered global-pointer assignments and a void return. Every
    destination and value must match a constant register value and global store in the report's Low P-code. This
    supports Ghidra labels/import names versus generated numeric addresses without guessing symbol identities.
    """
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    register_values: dict[str, int] = {}
    stores: list[tuple[int, int]] = []
    for block in re.findall(r"```text\s*(.*?)\s*```", low_pcode.group(1), re.DOTALL):
        for line in block.splitlines():
            constant_copy = re.fullmatch(
                r"\s*(?P<register>[A-Z][A-Z0-9]*)\s*=\s*COPY\(0x(?P<value>[0-9A-Fa-f]+):8\)\s*",
                line,
                re.IGNORECASE,
            )
            if constant_copy is not None:
                register_values[constant_copy.group("register").upper()] = int(constant_copy.group("value"), 16)
                continue
            register_copy = re.fullmatch(
                r"\s*(?P<register>[A-Z][A-Z0-9]*)\s*=\s*COPY\((?P<source>[A-Z][A-Z0-9]*)\)\s*",
                line,
                re.IGNORECASE,
            )
            if register_copy is not None:
                source = register_copy.group("source").upper()
                target = register_copy.group("register").upper()
                if source in register_values:
                    register_values[target] = register_values[source]
                else:
                    register_values.pop(target, None)
                continue
            store = re.fullmatch(
                r"\s*ram\[0x(?P<destination>[0-9A-Fa-f]+)\]:8\s*=\s*COPY\((?P<source>[A-Z][A-Z0-9]*)\)\s*",
                line,
                re.IGNORECASE,
            )
            if store is not None:
                source = store.group("source").upper()
                if source not in register_values:
                    return None
                stores.append((int(store.group("destination"), 16), register_values[source]))
                continue
            register_assignment = re.match(r"\s*(?P<register>[A-Z][A-Z0-9]*)\s*=", line, re.IGNORECASE)
            if register_assignment is not None:
                register_values.pop(register_assignment.group("register").upper(), None)
            elif re.match(r"\s*ram\[", line, re.IGNORECASE):
                return None
    if not stores:
        return None

    def assignments(source: str) -> tuple[str, list[tuple[int, str]]] | None:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening:
            return None
        signature = function[:opening].strip()
        if parameter_names(signature):
            return None
        statements = [statement.strip() for statement in function[opening + 1 : closing].split(";") if statement.strip()]
        if not statements or statements[-1] != "return":
            return None
        parsed: list[tuple[int, str]] = []
        for statement in statements[:-1]:
            assignment = re.fullmatch(r"(?P<destination>[^=]+?)\s*=\s*(?P<value>.+)", statement, re.DOTALL)
            if assignment is None:
                return None
            destination = re.fullmatch(
                r"(?:PTR_)?(?:LAB|DAT|UNK)_(?P<address>[0-9A-Fa-f]+)|"
                r"PTR_vftable_(?P<vftable_address>[0-9A-Fa-f]+)",
                assignment.group("destination").strip(),
                re.I,
            )
            if destination is None:
                return None
            destination_address = destination.group("address") or destination.group("vftable_address")
            value = assignment.group("value").strip()
            oracle_vtable_address = re.fullmatch(
                r"\(\s*undefined\s*\*\s*\)\s*&\s*(?:[A-Za-z_]\w*::)*vftable",
                value,
                re.IGNORECASE,
            )
            if (
                re.fullmatch(r"&\s*LAB_[0-9A-Fa-f]+", value, re.IGNORECASE) is None
                and oracle_vtable_address is None
                and re.fullmatch(r"(?:0[xX][0-9A-Fa-f]+|[0-9]+)|[A-Za-z_]\w*", value) is None
            ):
                return None
            parsed.append((int(destination_address, 16), value))
        return signature, parsed

    ghidra_assignments = assignments(ghidra_source)
    generated_assignments = assignments(generated_source)
    if ghidra_assignments is None or generated_assignments is None:
        return None
    ghidra_signature, oracle_stores = ghidra_assignments
    generated_signature, generated_stores = generated_assignments
    if len(oracle_stores) != len(stores) or len(generated_stores) != len(stores):
        return None
    for (raw_destination, raw_value), (oracle_destination, oracle_value), (generated_destination, generated_value) in zip(
        stores, oracle_stores, generated_stores
    ):
        if oracle_destination != raw_destination or generated_destination != raw_destination:
            return None
        oracle_address = re.fullmatch(r"&\s*LAB_(?P<address>[0-9A-Fa-f]+)", oracle_value, re.IGNORECASE)
        if oracle_address is not None and int(oracle_address.group("address"), 16) != raw_value:
            return None
        if re.fullmatch(r"(?:0[xX][0-9A-Fa-f]+|[0-9]+)", generated_value):
            generated_address = int(generated_value, 0)
            if generated_address != raw_value:
                return None
        else:
            return None

    def normalized(signature: str) -> str:
        if not parameter_names(signature):
            signature = re.sub(r"\b__thiscall\b", "", signature).strip()
        body = [f"GLOBAL_POINTER_STORE(0x{destination:X}, 0x{value:X})" for destination, value in stores]
        body.append("return")
        return signature + " {\n" + ";\n".join(body) + ";\n}"

    return normalized(ghidra_signature), normalized(generated_signature)


def normalize_verified_global_table_load(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Match a Ghidra global-array return to an indexed raw load when instruction evidence proves the scale/base."""
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    ghidra_close = ghidra.rfind("}")
    generated_close = generated.rfind("}")
    if min(ghidra_open, generated_open, ghidra_close, generated_close) < 0:
        return None

    ghidra_body = ghidra[ghidra_open + 1 : ghidra_close].strip()
    generated_body = generated[generated_open + 1 : generated_close].strip()
    ghidra_return = re.fullmatch(
        r"return\s+\(\s*&(?P<global>(?:_?DAT_|uRam)[0-9A-Fa-f]+)\s*\)\s*"
        r"\[\s*(?P<index>.+?)\s*\]\s*;",
        ghidra_body,
        re.DOTALL | re.IGNORECASE,
    )
    generated_return = re.fullmatch(
        r"return\s+\*\s*\(\s*(?P<type>undefined8|uint8|ulonglong|uint64_t)\s*\*\s*\)\s*"
        r"\(\s*(?P<index>.+?)\s*\*\s*(?P<scale>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\+\s*"
        r"(?P<base>0[xX][0-9A-Fa-f]+|(?:_?DAT_|uRam)[0-9A-Fa-f]+)\s*\)\s*;",
        generated_body,
        re.DOTALL | re.IGNORECASE,
    )
    if ghidra_return is None or generated_return is None:
        return None

    def symbol_address(value: str) -> int | None:
        symbol = re.fullmatch(r"(?:_?DAT_|uRam)([0-9A-Fa-f]+)", value, re.IGNORECASE)
        if symbol is not None:
            return int(symbol.group(1), 16)
        numeric = re.fullmatch(r"0[xX]([0-9A-Fa-f]+)", value)
        return int(numeric.group(1), 16) if numeric is not None else None

    ghidra_base = symbol_address(ghidra_return.group("global"))
    generated_base = symbol_address(generated_return.group("base"))
    scale_text = generated_return.group("scale")
    scale = int(scale_text, 16) if scale_text.lower().startswith("0x") else int(scale_text, 10)
    if ghidra_base is None or ghidra_base != generated_base or scale != 8:
        return None

    raw_base_addresses = {
        int(value, 16)
        for value in re.findall(
            r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`LEA\s+RCX\s*,\s*\[(?:0[xX])?([0-9A-Fa-f]+)\]`\s*$",
            report_text,
            re.IGNORECASE,
        )
    }
    has_zero_extended_index = re.search(
        r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`MOV\s+EAX\s*,\s*ECX`\s*$", report_text, re.IGNORECASE
    ) is not None
    has_scaled_qword_load = re.search(
        r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`MOV\s+RAX\s*,\s*qword ptr\s+"
        r"\[RCX\s*\+\s*RAX\s*\*\s*0x8\]`\s*$",
        report_text,
        re.IGNORECASE,
    ) is not None
    if raw_base_addresses != {ghidra_base} or not has_zero_extended_index or not has_scaled_qword_load:
        return None
    def normalized_index(expression: str) -> list[str]:
        expression = expression.strip()
        while expression.startswith("(") and expression.endswith(")"):
            depth = 0
            encloses_expression = True
            for index, character in enumerate(expression):
                depth += character == "("
                depth -= character == ")"
                if depth == 0 and index != len(expression) - 1:
                    encloses_expression = False
                    break
            if not encloses_expression:
                break
            expression = expression[1:-1].strip()
        return canonicalize(expression)

    if normalized_index(ghidra_return.group("index")) != normalized_index(generated_return.group("index")):
        return None

    marker = f"TABLE_LOAD(GLOBAL_0x{ghidra_base:X}, INDEX, 8)"
    normalized_ghidra = ghidra[:ghidra_open + 1] + "\n    return " + marker + ";\n" + ghidra[ghidra_close:]
    normalized_generated = generated[:generated_open + 1] + "\n    return " + marker + ";\n" + generated[generated_close:]
    return normalized_ghidra, normalized_generated


def normalize_verified_global_array_accesses(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Align Ghidra indexed global reads with raw pointer reads proven by the instruction listing.

    Ghidra can render a dword array access as ``(&DAT_<address>)[index]`` while ReCode preserves the
    machine-level address calculation as ``*(int4 *)((int8)index * 4 + <address>)``. Normalize only
    paired reads with the same global base and canonicalized index, and only when the listing proves
    that the binary performs a load of that width using the same element stride.
    """
    if re.search(r"\(\s*&\s*_?(?:DAT|uRam)_[0-9A-Fa-f]+\s*\)\s*\[", ghidra_source, re.IGNORECASE) is None:
        return None
    if re.search(r"\*\s*\(\s*(?:undefined[1248]|u?int[1248]|byte|word|dword|qword)\s*\*\s*\)", generated_source, re.IGNORECASE) is None:
        return None

    instruction_headings = re.findall(
        r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`(?P<instruction>[^`]*)`\s*$", report_text
    )
    register_addresses: dict[str, int] = {}
    verified_loads: set[tuple[int, int, int]] = set()

    def numeric_address(value: str) -> int:
        value = value.strip()
        if value.startswith("-"):
            return -numeric_address(value[1:])
        return int(value, 16) if value.lower().startswith("0x") else int(value, 10)

    def global_address(value: str) -> int | None:
        symbol = re.fullmatch(r"_?(?:DAT|uRam)_([0-9A-Fa-f]+)", value, re.IGNORECASE)
        if symbol is not None:
            return int(symbol.group(1), 16)
        numeric = re.fullmatch(r"0[xX]([0-9A-Fa-f]+)", value)
        return int(numeric.group(1), 16) if numeric is not None else None

    register_name = r"[A-Z][A-Z0-9]*"
    immediate = r"(?:-?0[xX][0-9A-Fa-f]+|-?[0-9]+)"
    indexed_load = re.compile(
        rf"(?:MOV|ADD|SUB|CMP|AND|OR|XOR|TEST)\s+{register_name}\s*,\s*"
        rf"(?P<kind>byte|word|dword|qword)\s+ptr\s*\[\s*"
        rf"(?P<base>{register_name})\s*\+\s*{register_name}\s*\*\s*(?P<scale>{immediate})"
        rf"(?:\s*\+\s*(?P<displacement>{immediate}))?\s*\]",
        re.IGNORECASE,
    )
    width_by_kind = {"byte": 1, "word": 2, "dword": 4, "qword": 8}

    register_families = {
        "RAX": {"EAX", "AX", "AL", "AH"},
        "RBX": {"EBX", "BX", "BL", "BH"},
        "RCX": {"ECX", "CX", "CL", "CH"},
        "RDX": {"EDX", "DX", "DL", "DH"},
        "RSI": {"ESI", "SI", "SIL"},
        "RDI": {"EDI", "DI", "DIL"},
        "RBP": {"EBP", "BP", "BPL"},
        "RSP": {"ESP", "SP", "SPL"},
        "R8": {"R8D", "R8W", "R8B"},
        "R9": {"R9D", "R9W", "R9B"},
        "R10": {"R10D", "R10W", "R10B"},
        "R11": {"R11D", "R11W", "R11B"},
        "R12": {"R12D", "R12W", "R12B"},
        "R13": {"R13D", "R13W", "R13B"},
        "R14": {"R14D", "R14W", "R14B"},
        "R15": {"R15D", "R15W", "R15B"},
    }
    register_parent = {
        alias: parent for parent, aliases in register_families.items() for alias in aliases
    }

    def invalidate_register(name: str) -> None:
        name = name.upper()
        register_addresses.pop(name, None)
        parent = register_parent.get(name)
        if parent is not None:
            register_addresses.pop(parent, None)
        for alias in register_families.get(name, ()):
            register_addresses.pop(alias, None)

    for instruction in instruction_headings:
        text = instruction.strip()
        lea = re.fullmatch(
            rf"LEA\s+(?P<register>{register_name})\s*,\s*\[\s*(?P<address>{immediate})\s*\]",
            text,
            re.IGNORECASE,
        )
        move_immediate = re.fullmatch(
            rf"MOV\s+(?P<register>{register_name})\s*,\s*(?P<address>{immediate})",
            text,
            re.IGNORECASE,
        )
        if lea is not None or move_immediate is not None:
            match = lea if lea is not None else move_immediate
            assert match is not None
            register_addresses[match.group("register").upper()] = numeric_address(match.group("address"))
            continue

        load = indexed_load.fullmatch(text)
        if load is not None:
            base_address = register_addresses.get(load.group("base").upper())
            if base_address is not None:
                displacement = numeric_address(load.group("displacement") or "0")
                scale = numeric_address(load.group("scale"))
                width = width_by_kind[load.group("kind").lower()]
                if scale == width:
                    verified_loads.add((base_address + displacement, scale, width))

        destination = re.match(
            rf"(?P<opcode>[A-Z][A-Z0-9]*)\s+(?P<register>{register_name})(?:\s*,|\s*$)",
            text,
            re.IGNORECASE,
        )
        writes_first_operand = {
            "MOV", "MOVZX", "MOVSX", "MOVSXD", "LEA", "ADD", "SUB", "AND", "OR", "XOR",
            "IMUL", "SHL", "SHR", "SAR", "INC", "DEC", "NEG", "NOT", "POP",
        }
        if destination is not None and destination.group("opcode").upper() in writes_first_operand:
            invalidate_register(destination.group("register"))
        if re.match(r"(?:CALL|CALLQ)\b", text, re.IGNORECASE):
            for volatile in ("RAX", "RCX", "RDX", "R8", "R9", "R10", "R11"):
                register_addresses.pop(volatile, None)

    if not verified_loads:
        return None

    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_access = re.compile(
        r"\(\s*&\s*(?P<global>_?(?:DAT|uRam)_[0-9A-Fa-f]+)\s*\)\s*"
        r"\[\s*(?P<index>[^\]\r\n;]+?)\s*\]"
        r"(?!\s*(?:\+=|-=|\*=|/=|%=|&=|\|=|\^=|=(?!=)))",
        re.IGNORECASE,
    )
    generated_access = re.compile(
        r"\*\s*\(\s*(?P<type>undefined[1248]|u?int[1248]|byte|word|dword|qword)\s*\*\s*\)\s*"
        rf"\(\s*\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*(?P<index>[^;]+?)"
        rf"\s*\*\s*(?P<scale>{immediate})\s*\+\s*(?P<base>0[xX][0-9A-Fa-f]+|_?(?:DAT|uRam)_[0-9A-Fa-f]+)\s*\)"
        r"(?!\s*(?:\+=|-=|\*=|/=|%=|&=|\|=|\^=|=(?!=)))",
        re.IGNORECASE,
    )

    ghidra_signature = ghidra[:ghidra.find("{")]
    signed_32_parameters = set(
        re.findall(r"\b(?:int|int4)\s+([A-Za-z_]\w*)\b", ghidra_signature)
    )

    def normalized_index(expression: str) -> tuple[str, ...]:
        for parameter in signed_32_parameters:
            expression = re.sub(
                rf"\(\s*(?:int|int4)\s*\)\s*{re.escape(parameter)}\b",
                parameter,
                expression,
            )
        return tuple(canonicalize(f"void index_wrapper(void) {{ return ({expression}); }}"))

    generated_rows: list[tuple[re.Match[str], tuple[int, int, tuple[str, ...]]]] = []
    for match in generated_access.finditer(generated):
        width = primitive_type_width(match.group("type"))
        scale = numeric_address(match.group("scale"))
        base_address = global_address(match.group("base"))
        if width is None or base_address is None or scale != width:
            continue
        index_key = normalized_index(match.group("index"))
        key = (base_address, width, index_key)
        if (base_address, scale, width) in verified_loads:
            generated_rows.append((match, key))

    generated_keys_by_address_index: dict[tuple[int, tuple[str, ...]], set[tuple[int, int, tuple[str, ...]]]] = {}
    for _, key in generated_rows:
        generated_keys_by_address_index.setdefault((key[0], key[2]), set()).add(key)

    ghidra_rows: list[tuple[re.Match[str], tuple[int, int, tuple[str, ...]]]] = []
    for match in ghidra_access.finditer(ghidra):
        base_address = global_address(match.group("global"))
        if base_address is None:
            continue
        candidates = generated_keys_by_address_index.get((base_address, normalized_index(match.group("index"))), set())
        if len(candidates) == 1:
            ghidra_rows.append((match, next(iter(candidates))))

    generated_counts = Counter(key for _, key in generated_rows)
    ghidra_counts = Counter(key for _, key in ghidra_rows)
    paired_keys = {
        key for key, count in ghidra_counts.items() if count > 0 and generated_counts.get(key) == count
    }
    if not paired_keys:
        return None

    index_ids = {
        index_key: index_id
        for index_id, index_key in enumerate(sorted({key[2] for key in paired_keys}))
    }

    def marker(key: tuple[int, int, tuple[str, ...]]) -> str:
        address, width, index_key = key
        return f"INDEXED_GLOBAL_{address:X}_W{width}_I{index_ids[index_key]}"

    ghidra_spans = {match.span(): marker(key) for match, key in ghidra_rows if key in paired_keys}
    generated_spans = {match.span(): marker(key) for match, key in generated_rows if key in paired_keys}

    def replace_by_span(source: str, pattern: re.Pattern[str], replacements: dict[tuple[int, int], str]) -> str:
        return pattern.sub(lambda match: replacements.get(match.span(), match.group(0)), source)

    return (
        replace_by_span(ghidra, ghidra_access, ghidra_spans),
        replace_by_span(generated, generated_access, generated_spans),
    )


def normalize_verified_indexed_global_vector_writes(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Match four verified 16-byte vector copies into consecutive elements of one global buffer.

    Ghidra can scalarize each XMM transfer into two qword writes through a temporary pointer. This rewrite is
    enabled only when the raw instruction listing proves four source-register/XMM/store pairs, both C bodies
    enumerate the same four parameters and aligned global element indices, and the global base matches the listing.
    """
    if re.search(r"\b(?:_?DAT_)[0-9A-Fa-f]+\b", ghidra_source) is None or re.search(
        r"\bDAT_[0-9A-Fa-f]+\b", generated_source
    ) is None:
        return None

    instruction_headings = re.findall(
        r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`(?P<instruction>[^`]*)`\s*$", report_text
    )
    vector_loads: list[tuple[str, str]] = []
    vector_stores: list[str] = []
    global_base_addresses: set[int] = set()
    for instruction in instruction_headings:
        load = re.fullmatch(
            r"MOVAPS\s+(?P<vector>XMM\d+)\s*,\s*xmmword ptr\s+\[(?P<source>RCX|RDX|R8|R9)\]",
            instruction,
            re.IGNORECASE,
        )
        if load is not None:
            vector_loads.append((load.group("vector").upper(), load.group("source").upper()))
        store = re.fullmatch(
            r"MOVAPS\s+xmmword ptr\s+\[RAX\s*\+\s*[A-Z0-9]+\s*\*\s*0x8\]\s*,\s*"
            r"(?P<vector>XMM\d+)",
            instruction,
            re.IGNORECASE,
        )
        if store is not None:
            vector_stores.append(store.group("vector").upper())
        base_load = re.fullmatch(
            r"MOV\s+RAX\s*,\s*qword ptr\s+\[(?P<address>0[xX][0-9A-Fa-f]+)\]",
            instruction,
            re.IGNORECASE,
        )
        if base_load is not None:
            global_base_addresses.add(int(base_load.group("address"), 16))
    if (
        len(vector_loads) != 4
        or len(vector_stores) != 4
        or [source for _, source in vector_loads] != ["RCX", "RDX", "R8", "R9"]
        or vector_stores != [vector for vector, _ in vector_loads]
        or len(global_base_addresses) != 1
    ):
        return None
    verified_global_base = next(iter(global_base_addresses))

    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    ghidra_close = ghidra.rfind("}")
    generated_close = generated.rfind("}")
    if min(ghidra_open, generated_open, ghidra_close, generated_close) < 0:
        return None

    ghidra_signature = ghidra[:ghidra_open].strip()
    generated_signature = generated[:generated_open].strip()
    ghidra_parameters = parameter_names(ghidra_signature)
    generated_parameters = parameter_chunks(generated_signature)
    generated_names = parameter_names(generated_signature)
    if (
        len(ghidra_parameters) != 4
        or len(generated_parameters) != 4
        or len(generated_names) != 4
        or any(pointer_parameter_element_widths(ghidra_signature).get(name) != 8 for name in ghidra_parameters)
    ):
        return None
    for name, parameter in zip(generated_names, generated_parameters):
        if re.fullmatch(
            rf"\s*undefined1\s*\(\s*\*\s*{re.escape(name)}\s*\)\s*\[\s*16\s*\]\s*",
            parameter,
            re.IGNORECASE,
        ) is None:
            return None

    def parse_index(expression: str) -> tuple[str, int, int] | None:
        match = re.fullmatch(
            r"\s*\(?\s*(?P<base>[A-Za-z_]\w*)\s*(?:\+\s*(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*)?"
            r"\)?\s*\*\s*(?P<scale>0[xX][0-9A-Fa-f]+|[0-9]+)\s*",
            expression,
        )
        if match is None:
            return None
        offset_text = match.group("offset") or "0"
        scale_text = match.group("scale")
        offset = int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)
        scale = int(scale_text, 16) if scale_text.lower().startswith("0x") else int(scale_text, 10)
        return match.group("base"), offset, scale

    symbol_pattern = r"(?:_?DAT_)(?P<address>[0-9A-Fa-f]+)"
    ghidra_copy = re.compile(
        r"(?P<temporary>[A-Za-z_]\w*)\s*=\s*(?P<source>[A-Za-z_]\w*)\s*\[\s*1\s*\]\s*;\s*"
        r"(?P<pointer>[A-Za-z_]\w*)\s*=\s*\(\s*undefined8\s*\*\s*\)\s*\(\s*"
        rf"(?P<global>{symbol_pattern})\s*\+\s*(?P<index>.*?)\s*\)\s*;\s*"
        r"\*\s*(?P=pointer)\s*=\s*\*\s*(?P=source)\s*;\s*"
        r"(?P=pointer)\s*\[\s*1\s*\]\s*=\s*(?P=temporary)\s*;",
        re.IGNORECASE | re.DOTALL,
    )
    generated_copy = re.compile(
        r"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*\(\s*"
        rf"(?P<global>{symbol_pattern})\s*\+\s*(?P<index>.*?)\s*\)\s*=\s*"
        r"\*\s*(?P<source>[A-Za-z_]\w*)\s*;",
        re.IGNORECASE | re.DOTALL,
    )
    ghidra_copies = list(ghidra_copy.finditer(ghidra[ghidra_open + 1 : ghidra_close]))
    generated_copies = list(generated_copy.finditer(generated[generated_open + 1 : generated_close]))
    if len(ghidra_copies) != 4 or len(generated_copies) != 4:
        return None

    def inspect_copies(
        copies: list[re.Match[str]], parameters: list[str], *, generated_body: bool
    ) -> tuple[int, ...] | None:
        offsets: list[int] = []
        base_names: set[str] = set()
        for expected_position, copy in enumerate(copies):
            address = int(copy.group("global").split("_")[-1], 16)
            if address != verified_global_base:
                return None
            source = copy.group("source")
            parameter_position = next((index for index, name in enumerate(parameters) if name == source), None)
            if parameter_position != expected_position:
                return None
            parsed_index = parse_index(copy.group("index"))
            if parsed_index is None:
                return None
            base_name, offset, scale = parsed_index
            if scale != 16:
                return None
            base_names.add(base_name)
            offsets.append(offset)
        if len(base_names) != 1 or offsets != [0, 1, 2, 3]:
            return None
        return tuple(offsets)

    ghidra_offsets = inspect_copies(ghidra_copies, ghidra_parameters, generated_body=False)
    generated_offsets = inspect_copies(generated_copies, generated_names, generated_body=True)
    if ghidra_offsets is None or ghidra_offsets != generated_offsets:
        return None

    def replace_copies(function: str, opening: int, closing: int, copies: list[re.Match[str]]) -> str:
        body_start = opening + 1
        body = function[body_start:closing]
        for position, copy in reversed(list(enumerate(copies))):
            global_address = int(copy.group("global").split("_")[-1], 16)
            marker = f"BLOCK_COPY_16(GLOBAL_0x{global_address:X}, INDEX+{position}, ARG{position})"
            body = body[: copy.start()] + marker + body[copy.end() :]
        return function[:opening] + "{" + body + function[closing:]

    ghidra_name_match = re.search(r"([A-Za-z_]\w*)\s*$", ghidra_signature[: ghidra_signature.find("(")])
    generated_name_match = re.search(
        r"([A-Za-z_]\w*)\s*$", generated_signature[: generated_signature.find("(")]
    )
    if (
        ghidra_name_match is None
        or generated_name_match is None
        or ghidra_name_match.group(1).lower() != generated_name_match.group(1).lower()
    ):
        return None
    ghidra_return = ghidra_signature[: ghidra_name_match.start()].strip()
    generated_return = generated_signature[: generated_name_match.start()].strip()
    if canonicalize(ghidra_return) != ["void"] or canonicalize(generated_return) != ["void"]:
        return None
    normalized_signature = (
        f"void {ghidra_name_match.group(1)}(" + ", ".join(f"void *arg_{index}" for index in range(4)) + ")"
    )
    normalized_ghidra = replace_copies(ghidra, ghidra_open, ghidra_close, ghidra_copies)
    normalized_generated = replace_copies(generated, generated_open, generated_close, generated_copies)
    normalized_ghidra = normalized_signature + normalized_ghidra[normalized_ghidra.find("{") :]
    normalized_generated = normalized_signature + normalized_generated[normalized_generated.find("{") :]
    return (
        strip_local_declaration_statements(normalized_ghidra),
        strip_local_declaration_statements(normalized_generated),
    )


def normalize_verified_this_vector_copy_pair(
    ghidra_source: str,
    generated_source: str,
    report_text: str,
    verified_this_class_member_offsets: dict[str, int],
) -> tuple[str, str] | None:
    """Match scalarized Ghidra object fields to generated 16-byte copies only with exact MOVAPS evidence.

    Ghidra may render one XMM copy as two adjacent class-data field assignments. This normalizer requires the
    containing data-member offset from generated type layout assertions, an exact straight-line Ghidra body, and
    a complete report instruction sequence proving every 16-byte source/destination pair.
    """
    if not verified_this_class_member_offsets or "MOVAPS" not in report_text:
        return None

    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    original_count = re.search(
        r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", low_pcode.group(1)
    )
    instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", low_pcode.group(1))
    if original_count is None or int(original_count.group(1)) != len(instructions) or len(instructions) < 3:
        return None
    if instructions[-1].strip().upper() != "RET" or (len(instructions) - 1) % 2 != 0:
        return None

    def immediate(text: str) -> int:
        return int(text, 16) if text.lower().startswith("0x") else int(text, 10)

    copies: list[tuple[int, int]] = []
    for position in range(0, len(instructions) - 1, 2):
        load = re.fullmatch(
            r"MOVAPS\s+(?P<register>XMM\d+)\s*,\s*xmmword ptr\s*\[\s*RCX\s*\+\s*"
            r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]",
            instructions[position],
            re.IGNORECASE,
        )
        store = re.fullmatch(
            r"MOVAPS\s+xmmword ptr\s*\[\s*RCX\s*\+\s*"
            r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*,\s*(?P<register>XMM\d+)",
            instructions[position + 1],
            re.IGNORECASE,
        )
        if load is None or store is None or load.group("register").upper() != store.group("register").upper():
            return None
        source_offset = immediate(load.group("offset"))
        destination_offset = immediate(store.group("offset"))
        if (
            source_offset % 16 != 0
            or destination_offset % 16 != 0
            or source_offset < 0
            or destination_offset < 0
            or source_offset + 16 > 0x10000
            or destination_offset + 16 > 0x10000
        ):
            return None
        copies.append((destination_offset, source_offset))

    spans = [(start, start + 16) for pair in copies for start in pair]
    for index, (start, end) in enumerate(spans):
        if any(start < other_end and other_start < end for other_start, other_end in spans[index + 1 :]):
            return None

    def parts(source: str) -> tuple[str, str, list[str]] | None:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening or "{" in function[opening + 1 : closing]:
            return None
        signature = function[:opening].strip()
        prefix = signature.split("(", 1)[0]
        name = re.search(r"([A-Za-z_]\w*)\s*$", prefix)
        if name is None:
            return None
        statements = [statement.strip() for statement in function[opening + 1 : closing].split(";") if statement.strip()]
        return name.group(1), signature, statements

    oracle_parts = parts(ghidra_source)
    generated_parts = parts(generated_source)
    if oracle_parts is None or generated_parts is None:
        return None
    if oracle_parts[0].lower() != generated_parts[0].lower():
        return None

    oracle_function = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    data_members = set(re.findall(r"\bthis\s*->\s*(?P<member>[A-Za-z_]\w*_data)\b", oracle_function))
    if len(data_members) != 1 or not data_members.issubset(verified_this_class_member_offsets):
        return None
    normalized_oracle = normalize_this_memory_accesses(
        oracle_function, verified_this_class_member_offsets=verified_this_class_member_offsets
    )
    normalized_oracle_parts = parts(normalized_oracle)
    if normalized_oracle_parts is None:
        return None

    def memory_copy(statement: str) -> tuple[int, int] | None:
        match = re.fullmatch(
            r"MEM\s*\(\s*this\s*,\s*(?P<destination>0[xX][0-9A-Fa-f]+)\s*\)\s*=\s*"
            r"MEM\s*\(\s*this\s*,\s*(?P<source>0[xX][0-9A-Fa-f]+)\s*\)",
            statement,
            re.IGNORECASE,
        )
        return (int(match.group("destination"), 16), int(match.group("source"), 16)) if match else None

    oracle_statements = normalized_oracle_parts[2]
    generated_statements = generated_parts[2]
    if not oracle_statements or oracle_statements[-1] != "return":
        return None
    oracle_lanes = [memory_copy(statement) for statement in oracle_statements[:-1]]
    if any(lane is None for lane in oracle_lanes):
        return None
    expected_oracle_lanes = [
        lane
        for destination, source in copies
        for lane in ((destination, source), (destination + 8, source + 8))
    ]
    if oracle_lanes != expected_oracle_lanes:
        return None

    vector_address = re.compile(
        r"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
        r"\(\s*\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)",
        re.IGNORECASE,
    )

    def generated_address(expression: str) -> int | None:
        match = vector_address.fullmatch(expression)
        return immediate(match.group("offset")) if match is not None else None

    if not generated_statements or generated_statements[-1] != "return":
        return None
    generated_copies: list[tuple[int, int]] = []
    for statement in generated_statements[:-1]:
        assignment = re.fullmatch(r"(?P<destination>.+?)\s*=\s*(?P<source>.+)", statement)
        if assignment is None:
            return None
        destination = generated_address(assignment.group("destination"))
        source = generated_address(assignment.group("source"))
        if destination is None or source is None:
            return None
        generated_copies.append((destination, source))
    if generated_copies != copies:
        return None

    normalized_body = [
        f"    BLOCK_COPY_16(this, 0x{destination:X}, this, 0x{source:X});"
        for destination, source in copies
    ]
    normalized_body.append("    return;")
    canonical = f"void {oracle_parts[0]}(void) {{\n" + "\n".join(normalized_body) + "\n}"
    return canonical, canonical


def normalize_verified_this_vector_zero_store_pair(
    ghidra_source: str,
    generated_source: str,
    report_text: str,
    source_root: Path | None,
) -> tuple[str, str] | None:
    """Match asserted scalar class-field zero stores to the exact XMM zero stores in generated C.

    The Ghidra listing must prove that one XORPS zeroes XMM0 and every following store writes exactly one aligned
    16-byte class range before RET. Ghidra's C must assign zero to both asserted 8-byte fields covering each range,
    in the same order. Generated class and nested-field offsetof assertions must prove every absolute address and
    width; any additional statement, incomplete listing, changed byte, or unknown field leaves the source untouched.
    """
    if source_root is None or "XORPS" not in report_text or "MOVAPS" not in report_text:
        return None
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    low_body = low_pcode.group(1)
    original_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", low_body)
    instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", low_body)
    if original_count is None or int(original_count.group(1)) != len(instructions) or len(instructions) < 3:
        return None
    if re.sub(r"\s+", "", instructions[0]).upper() != "XORPSXMM0,XMM0":
        return None
    if instructions[-1].strip().upper() != "RET":
        return None

    vector_offsets: list[int] = []
    for instruction in instructions[1:-1]:
        store = re.fullmatch(
            r"MOVAPS\s+xmmword ptr\s*\[\s*RCX\s*\+\s*"
            r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]\s*,\s*XMM0",
            instruction,
            re.IGNORECASE,
        )
        if store is None:
            return None
        offset_text = store.group("offset")
        offset = int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)
        if offset < 0 or offset % 16 != 0 or offset + 16 > 0x10000 or offset in vector_offsets:
            return None
        vector_offsets.append(offset)

    class_size, class_members = verified_this_class_layout(source_root, ghidra_source)
    verified_fields = verified_this_member_field_offsets(source_root)
    _, _, _, verified_field_widths = cached_verified_type_layouts(str(source_root.resolve()))
    if class_size is None or not class_members:
        return None
    if any(offset + 16 > class_size for offset in vector_offsets):
        return None

    def parts(source: str) -> tuple[str, list[str]] | None:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening or "{" in function[opening + 1 : closing]:
            return None
        signature = function[:opening].strip()
        prefix = signature.split("(", 1)[0]
        name = re.search(r"([A-Za-z_]\w*)\s*$", prefix)
        if name is None:
            return None
        statements = [statement.strip() for statement in function[opening + 1 : closing].split(";") if statement.strip()]
        return name.group(1), statements

    oracle_parts = parts(ghidra_source)
    generated_parts = parts(generated_source)
    if oracle_parts is None or generated_parts is None or oracle_parts[0].lower() != generated_parts[0].lower():
        return None
    member_names = set(re.findall(r"\bthis\s*->\s*(?P<member>[A-Za-z_]\w*_data)\b", extract_first_function(
        strip_preprocessor_lines(strip_comments(ghidra_source))
    )))
    if len(member_names) != 1:
        return None
    member = next(iter(member_names))
    if member not in class_members:
        return None

    if not oracle_parts[1] or oracle_parts[1][-1] != "return":
        return None
    oracle_qword_stores: list[tuple[int, int]] = []
    for statement in oracle_parts[1][:-1]:
        assignment = re.fullmatch(r"(?P<lhs>.+?)\s*=\s*(?P<rhs>.+)", statement)
        if assignment is None or not _constant_zero_rhs(assignment.group("rhs")):
            return None
        lhs = assignment.group("lhs")
        casted = re.fullmatch(
            r"\*\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\*\s*\)\s*&\s*\(?\s*"
            r"this\s*->\s*(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*"
            r"(?P<field>(?:field|offset)_0x[0-9A-Fa-f]+)",
            lhs,
        )
        direct = re.fullmatch(
            r"\(?\s*this\s*->\s*(?P<member>[A-Za-z_]\w*_data)\s*\)?\s*\.\s*"
            r"(?P<field>(?:field|offset)_0x[0-9A-Fa-f]+)",
            lhs,
        )
        field_match = casted if casted is not None else direct
        if field_match is None or field_match.group("member") != member:
            return None
        field_key = (member, field_match.group("field").lower())
        class_member_offset = class_members.get(member)
        if class_member_offset is None:
            return None
        field_offset_match = re.search(r"0x([0-9A-Fa-f]+)$", field_match.group("field"))
        if field_offset_match is None:
            return None
        offset = class_member_offset + int(field_offset_match.group(1), 16)
        asserted_field_offset = verified_fields.get(field_key)
        if asserted_field_offset is not None and asserted_field_offset != offset:
            return None
        asserted_width = verified_field_widths.get(field_key)
        if casted is not None:
            width = scalar_memory_type_width(casted.group("type"))
            if width != 8 or (asserted_width is not None and asserted_width != width):
                return None
        else:
            width = asserted_width
            if width != 8 or asserted_field_offset != offset:
                return None
        oracle_qword_stores.append((offset, width))

    if not generated_parts[1] or generated_parts[1][-1] != "return":
        return None
    vector_lvalue = re.compile(
        r"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)\s*"
        r"\(\s*\(\s*(?:int8|longlong|signed_64|int64_t)\s*\)\s*this\s*\+\s*"
        r"(?P<offset>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\)",
        re.IGNORECASE,
    )
    generated_offsets: list[int] = []
    for statement in generated_parts[1][:-1]:
        assignment = re.fullmatch(r"(?P<lhs>.+?)\s*=\s*(?P<rhs>.+)", statement)
        if assignment is None or not _constant_zero_rhs(assignment.group("rhs")):
            return None
        store = vector_lvalue.fullmatch(assignment.group("lhs"))
        if store is None:
            return None
        offset_text = store.group("offset")
        generated_offsets.append(
            int(offset_text, 16) if offset_text.lower().startswith("0x") else int(offset_text, 10)
        )

    if generated_offsets != vector_offsets:
        return None
    expected_qword_stores = [
        lane
        for offset in vector_offsets
        for lane in ((offset, 8), (offset + 8, 8))
    ]
    if oracle_qword_stores != expected_qword_stores:
        return None

    canonical_body = [f"    ZERO_16(this, 0x{offset:X});" for offset in vector_offsets]
    canonical_body.append("    return;")
    canonical = f"void {oracle_parts[0]}(void) {{\n" + "\n".join(canonical_body) + "\n}"
    return canonical, canonical


def normalize_global_16byte_vector_writes(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Match guarded 16-byte global stores with ordered pairs of scalar Ghidra writes.

    This normalizer applies only when the raw oracle instruction listing proves matching 16-byte XMM loads/stores,
    and the two C bodies enumerate the same destination and source byte ranges. Ghidra's scalar lane assignments are
    rewritten only when those bytes match the verified vector transfers in the report.
    """
    # The cheap symbol gate keeps normal functions out of the more detailed body parser during the full scan.
    if re.search(r"\b(?:_?DAT_|uRam)[0-9A-Fa-f]+\b", ghidra_source) is None or re.search(
        r"\bDAT_[0-9A-Fa-f]+\b", generated_source
    ) is None:
        return None

    instruction_headings = re.findall(
        r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`(?P<instruction>MOVAPS[^`]*)`\s*$", report_text
    )
    verified_vector_copies: list[tuple[int, int]] = []
    for load_text, store_text in zip(instruction_headings, instruction_headings[1:]):
        load = re.fullmatch(
            r"MOVAPS\s+(?P<register>XMM\d+)\s*,\s*xmmword ptr \[RCX"
            r"(?:\s*\+\s*(?P<offset>0[xX][0-9A-Fa-f]+))?\]",
            load_text,
            re.IGNORECASE,
        )
        store = re.fullmatch(
            r"MOVAPS\s*xmmword ptr \[(?P<destination>0[xX][0-9A-Fa-f]+)\]\s*,\s*(?P<register>XMM\d+)",
            store_text,
            re.IGNORECASE,
        )
        if load is None or store is None or load.group("register").upper() != store.group("register").upper():
            continue
        source_offset = int(load.group("offset"), 16) if load.group("offset") else 0
        destination = int(store.group("destination"), 16)
        verified_vector_copies.append((destination, source_offset))
    if not verified_vector_copies:
        return None

    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    ghidra_close = ghidra.rfind("}")
    generated_close = generated.rfind("}")
    if min(ghidra_open, generated_open, ghidra_close, generated_close) < 0:
        return None

    ghidra_signature = ghidra[:ghidra_open].strip()
    generated_signature = generated[:generated_open].strip()
    ghidra_parameters = parameter_names(ghidra_signature)
    generated_parameters = parameter_chunks(generated_signature)
    if len(ghidra_parameters) != 1 or len(generated_parameters) != 1:
        return None
    parameter = ghidra_parameters[0]
    if pointer_parameter_element_widths(ghidra_signature).get(parameter) != 8:
        return None
    generated_array = re.fullmatch(
        rf"\s*undefined1\s*\(\s*\*\s*{re.escape(parameter)}\s*\)\s*\[\s*16\s*\]\s*",
        generated_parameters[0],
        re.IGNORECASE,
    )
    if generated_array is None:
        generated_names = parameter_names(generated_signature)
        if len(generated_names) != 1:
            return None
        parameter = generated_names[0]
        generated_array = re.fullmatch(
            rf"\s*undefined1\s*\(\s*\*\s*{re.escape(parameter)}\s*\)\s*\[\s*16\s*\]\s*",
            generated_parameters[0],
            re.IGNORECASE,
        )
    if generated_array is None:
        return None

    def extract_guarded_statements(function: str, signature_end: int, parameter_name: str) -> list[str] | None:
        """Extract one parameter-nonnull block with a terminal void return.

        @param function Comment-stripped function text with one outer body.
        @param signature_end Offset of the function body's opening brace.
        @param parameter_name Sole pointer parameter whose null guard protects the global writes.
        @return Guarded semicolon-delimited statements, or None for other control flow.
        """
        body_end = function.rfind("}")
        body = function[signature_end + 1 : body_end]
        if_match = re.match(r"\s*if\s*\(", body)
        if if_match is None:
            return None
        condition_open = body.find("(", if_match.start())
        depth = 0
        condition_close = -1
        for index in range(condition_open, len(body)):
            if body[index] == "(":
                depth += 1
            elif body[index] == ")":
                depth -= 1
                if depth == 0:
                    condition_close = index
                    break
        if condition_close < 0:
            return None
        condition = body[condition_open + 1 : condition_close]
        condition = re.sub(r"\(\s*undefined8\s*\*\s*\)", "", condition, flags=re.IGNORECASE)
        condition = re.sub(
            r"\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)",
            "",
            condition,
            flags=re.IGNORECASE,
        )
        condition = re.sub(r"\s+", "", condition).lower().replace("0x0", "0")
        if condition not in {f"{parameter_name.lower()}!=0", f"0!={parameter_name.lower()}"}:
            return None
        block_open = condition_close + 1
        while block_open < len(body) and body[block_open].isspace():
            block_open += 1
        if block_open >= len(body) or body[block_open] != "{":
            return None
        block_close = body.find("}", block_open + 1)
        if block_close < 0 or "{" in body[block_open + 1 : block_close]:
            return None
        if body[block_close + 1 :].strip() != "return;":
            return None
        return [statement.strip() for statement in body[block_open + 1 : block_close].split(";") if statement.strip()]

    ghidra_statements = extract_guarded_statements(ghidra, ghidra_open, parameter)
    generated_statements = extract_guarded_statements(generated, generated_open, parameter)
    if ghidra_statements is None or generated_statements is None:
        return None

    def global_address(expression: str) -> int | None:
        """Parse an address-bearing Ghidra global spelling without relying on variable token identity.

        @param expression Left-hand C expression expected to be one global DAT/uRam symbol.
        @return Absolute symbol address, or None for non-global expressions.
        """
        match = re.fullmatch(r"(?:_DAT_|DAT_|uRam)(?P<address>[0-9A-Fa-f]+)", expression.strip(), re.IGNORECASE)
        return int(match.group("address"), 16) if match is not None else None

    def parameter_index(expression: str) -> int | None:
        """Return a constant element index for the sole pointer parameter.

        @param expression Right-hand expression using either `*param` or a constant `param[index]` access.
        @return Integer element index, with dereference mapped to zero, or None for other expressions.
        """
        expression = expression.strip()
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

    def split_assignment(statement: str) -> tuple[str, str] | None:
        """Split one simple assignment while preserving its exact left and right expressions.

        @param statement One semicolon-free statement inside the guarded copy block.
        @return Stripped assignment operands, or None for non-assignment statements.
        """
        match = re.fullmatch(r"(?P<left>.+?)\s*=\s*(?P<right>.+)", statement)
        return (match.group("left").strip(), match.group("right").strip()) if match is not None else None

    # Generated array elements are 16-byte vector stores; Ghidra's undefined8 pointers are 8-byte scalar lanes.
    generated_operations: list[tuple[str, int, int]] = []
    for statement in generated_statements:
        pair = split_assignment(statement)
        if pair is None:
            return None
        destination = global_address(pair[0])
        if destination is None:
            return None
        if pair[1] == parameter:
            generated_operations.append(("STORE_POINTER", destination, 0))
            continue
        index = parameter_index(pair[1])
        if index is None or destination % 16 != 0:
            return None
        generated_operations.append(("COPY_16", destination, index * 16))

    scalar_operations: list[tuple[str, int, int]] = []
    for statement in ghidra_statements:
        pair = split_assignment(statement)
        if pair is None:
            return None
        destination = global_address(pair[0])
        if destination is None:
            return None
        if pair[1] == parameter:
            scalar_operations.append(("STORE_POINTER", destination, 0))
            continue
        index = parameter_index(pair[1])
        if index is None:
            return None
        scalar_operations.append(("STORE_8", destination, index * 8))

    # Collapse only adjacent, preordered qword stores that cover one aligned 16-byte source/destination block.
    ghidra_operations: list[tuple[str, int, int]] = []
    index = 0
    while index < len(scalar_operations):
        operation = scalar_operations[index]
        if operation[0] == "STORE_POINTER":
            ghidra_operations.append(operation)
            index += 1
            continue
        if operation[0] != "STORE_8" or index + 1 >= len(scalar_operations):
            return None
        following = scalar_operations[index + 1]
        if (
            following[0] != "STORE_8"
            or operation[1] % 16 != 0
            or operation[2] % 16 != 0
            or following[1] != operation[1] + 8
            or following[2] != operation[2] + 8
        ):
            return None
        ghidra_operations.append(("COPY_16", operation[1], operation[2]))
        index += 2

    if ghidra_operations != generated_operations:
        return None
    generated_copies = [(destination, source_offset) for operation, destination, source_offset in generated_operations
                        if operation == "COPY_16"]
    if verified_vector_copies != generated_copies:
        return None
    normalized_body = [
        f"COPY_16(GLOBAL_0x{destination:X}, ARG0, 0x{source_offset:X})"
        if operation == "COPY_16"
        else f"STORE_POINTER(GLOBAL_0x{destination:X}, ARG0)"
        for operation, destination, source_offset in ghidra_operations
    ]
    normalized = (
        "void normalized_global_vector_copy(void *param_1) {\n"
        "if (param_1 != 0) {\n"
        + ";\n".join(normalized_body)
        + ";\n}\nreturn;\n}"
    )
    return normalized, normalized


@lru_cache(maxsize=128)
def cached_asserted_type_size(type_header: str, type_name: str) -> int | None:
    """Read one explicit generated `sizeof` assertion with a bounded header-result cache.

    @param type_header Workspace-local type header reached from the generated function's own header include.
    @param type_name Unqualified generated class name whose ABI size is asserted.
    @return Asserted byte size, or None when the header lacks a matching compile-time contract.
    """
    try:
        contents = Path(type_header).read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    assertion = re.search(
        rf"static_assert\s*\(\s*sizeof\s*\(\s*{re.escape(type_name)}\s*\)\s*==\s*(\d+)",
        contents,
    )
    return int(assertion.group(1)) if assertion is not None else None


def normalize_verified_typed_pointer_return(
    ghidra_source: str, generated_source: str, report_text: str, generated_path: Path, source_root: Path | None
) -> tuple[str, str] | None:
    """Canonicalize typed `this + index` only when raw LEA and generated type-size evidence agree.

    @param ghidra_source Extracted Ghidra C function body with typed class-pointer arithmetic.
    @param generated_source Published C++ body with raw byte-pointer arithmetic.
    @param report_text Full oracle report, including the low-p-code or instruction LEA displacement.
    @param generated_path Published `.cpp` path used to locate the function's own header and type include.
    @param source_root Generated-source root containing the included ABI type headers.
    @return Equivalent byte-offset-normalized function texts, or None when type/LEA evidence is incomplete.
    """
    if source_root is None:
        return None
    ghidra_function = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated_function = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    ghidra_open = ghidra_function.find("{")
    generated_open = generated_function.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None
    ghidra_signature = ghidra_function[:ghidra_open]
    generated_signature = generated_function[:generated_open]
    ghidra_type = re.search(r"CEntityDrawDataPedProps\s*<\s*(\d+)\s*,\s*(\d+)\s*>", ghidra_signature)
    generated_type = re.search(r"CEntityDrawDataPedProps_(\d+)_(\d+)_", generated_signature)
    if ghidra_type is None or generated_type is None or ghidra_type.groups() != generated_type.groups():
        return None
    type_name = f"CEntityDrawDataPedProps_{generated_type.group(1)}_{generated_type.group(2)}_"

    function_header = generated_path.with_suffix(".h")
    try:
        header_contents = function_header.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    type_header = None
    for include in re.findall(r'^\s*#include\s+"([^"]+)"', header_contents, re.MULTILINE):
        candidate = source_root / include.replace("\\", "/")
        if candidate.is_file() and cached_asserted_type_size(str(candidate), type_name) is not None:
            type_header = candidate
            break
    if type_header is None:
        return None
    class_size = cached_asserted_type_size(str(type_header), type_name)
    if class_size is None:
        return None

    ghidra_return = re.search(r"\breturn\s+this\s*\+\s*(0[xX][0-9A-Fa-f]+|[0-9]+)\s*;", ghidra_function)
    generated_return = re.search(
        r"\breturn\b(?:(?!;).)*?\(\s*(?:int8|longlong|signed_64)\s*\)\s*this\s*\+\s*"
        r"(0[xX][0-9A-Fa-f]+|[0-9]+)(?:(?!;).)*;",
        generated_function,
        re.IGNORECASE | re.DOTALL,
    )
    if ghidra_return is None or generated_return is None:
        return None

    def c_integer(value: str) -> int:
        """Parse one C decimal or hexadecimal pointer offset.

        @param value Integer literal from one of the two return expressions.
        @return Non-negative offset value.
        """
        return int(value, 16) if value.lower().startswith("0x") else int(value, 10)

    element_offset = c_integer(ghidra_return.group(1))
    generated_offset = c_integer(generated_return.group(1))
    raw_lea = re.search(r"\bLEA\s+RAX\s*,\s*\[RCX\s*\+\s*(0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]", report_text,
                        re.IGNORECASE)
    if element_offset <= 0 or element_offset * class_size != generated_offset or raw_lea is None:
        return None
    if c_integer(raw_lea.group(1)) != generated_offset:
        return None

    normalized = f"void *normalized(void *this) {{ return (void *)((char *)this + 0x{generated_offset:X}); }}"
    return normalized, normalized


def normalize_signed_zero_return_branch_pair(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Canonicalize a proven signed-zero branch whose two terminating bodies are reversed.

    Ghidra may render ``-1 < value`` and put the non-negative return body first, while ReCode renders ``value < 0``
    and puts the negative body first. This rewrite is allowed only for a terminal, single-if function with a local
    RAX value and a matching ``TEST EAX,EAX`` plus signed conditional branch in the report's raw instructions.
    """
    if re.search(r"\bTEST\s+EAX\s*,\s*EAX\b", report_text, re.IGNORECASE) is None or re.search(
        r"\bJ(?:S|NS)\s+0x[0-9A-Fa-f]+", report_text, re.IGNORECASE
    ) is None:
        return None

    def split_signed_return_branch(source: str) -> tuple[str, str, str, str, str] | None:
        """Return the signature, local type/name, condition, and two terminating branch bodies.

        @param source Ghidra or generated C function text to parse.
        @return Parsed single-if structure, or None if it has other control flow or side effects before the guard.
        """
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening:
            return None
        body = function[opening + 1 : closing]
        if_match = re.search(r"\bif\s*\(", body)
        if if_match is None:
            return None
        declarations = body[: if_match.start()]
        declaration_pattern = re.compile(
            r"^\s*(?:(?:undefined[1248]|int[1248]|uint[1248]|int|uint|longlong|ulonglong|long|ulong)\s+"
            r"[A-Za-z_]\w*\s*;\s*)*$"
        )
        if declaration_pattern.fullmatch(declarations) is None:
            return None
        condition_open = body.find("(", if_match.start())
        depth = 0
        condition_close = -1
        for index in range(condition_open, len(body)):
            if body[index] == "(":
                depth += 1
            elif body[index] == ")":
                depth -= 1
                if depth == 0:
                    condition_close = index
                    break
        if condition_close < 0:
            return None
        condition = body[condition_open + 1 : condition_close].strip()
        block_open = condition_close + 1
        while block_open < len(body) and body[block_open].isspace():
            block_open += 1
        if block_open >= len(body) or body[block_open] != "{":
            return None
        block_close = body.find("}", block_open + 1)
        if block_close < 0 or "{" in body[block_open + 1 : block_close]:
            return None
        then_body = body[block_open + 1 : block_close].strip()
        else_body = body[block_close + 1 :].strip()
        if then_body.startswith("else") or not then_body.endswith("return;") or not else_body.endswith("return;"):
            return None
        return function[:opening].strip(), declarations.strip(), condition, then_body, else_body

    ghidra_parts = split_signed_return_branch(ghidra_source)
    generated_parts = split_signed_return_branch(generated_source)
    if ghidra_parts is None or generated_parts is None:
        return None

    def branch_polarity(condition: str) -> tuple[str, bool] | None:
        """Identify a signed-negative or signed-nonnegative comparison against the integer boundary.

        @param condition Simple if-condition text from one source body.
        @return The compared local and whether the true branch is negative, or None for unrelated conditions.
        """
        compact = re.sub(r"\s+", "", condition).lower()
        negative = re.fullmatch(r"(?P<local>[a-z_]\w*)<(?:0|0x0)", compact)
        if negative is not None:
            return negative.group("local"), True
        nonnegative = re.fullmatch(r"-1<(?P<local>[a-z_]\w*)", compact)
        if nonnegative is not None:
            return nonnegative.group("local"), False
        return None

    ghidra_polarity = branch_polarity(ghidra_parts[2])
    generated_polarity = branch_polarity(generated_parts[2])
    if ghidra_polarity is None or generated_polarity is None:
        return None
    if ghidra_polarity[0] != generated_polarity[0] or ghidra_polarity[1] == generated_polarity[1]:
        return None
    if re.search(r"\bin_RAX\b", ghidra_parts[1] + generated_parts[1], re.IGNORECASE) is None:
        return None

    def signed_form(local: str, negative_true: bool, then_body: str, else_body: str) -> str:
        """Format both branches with the negative path first after proving their condition polarities differ.

        @param local Local tested by the zero comparison; report assembly confirms it corresponds to EAX.
        @param negative_true True when the source's then block is the negative case.
        @param then_body Statements executed when the source's condition is true.
        @param else_body Statements executed when the source's condition is false.
        @return Canonical two-branch function source retaining each branch's statement order.
        """
        negative_body, nonnegative_body = (then_body, else_body) if negative_true else (else_body, then_body)
        return (
            f"void normalized(int4 {local}) {{\n"
            f"if ({local} < 0) {{\n{negative_body}\n}} else {{\n{nonnegative_body}\n}}\n}}"
        )

    ghidra_normalized = signed_form(ghidra_polarity[0], ghidra_polarity[1], ghidra_parts[3], ghidra_parts[4])
    generated_normalized = signed_form(
        generated_polarity[0], generated_polarity[1], generated_parts[3], generated_parts[4]
    )
    return ghidra_normalized, generated_normalized


def normalize_verified_virtual_call_slot_aliases(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Render an indirect ``this`` vtable call as the oracle's named slot when raw code proves the slot.

    The rewrite requires a one-to-one ordered match between oracle virtual-method calls, generated indirect calls
    through ``this``, and raw ``CALL [RAX + offset]`` instruction headings. Argument token sequences must also
    match. It changes only the callee spelling; it does not infer signatures or reorder calls.
    """
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    instruction_offsets = [
        int(match.group("offset"), 16)
        for match in re.finditer(
            r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`CALL\s+qword ptr\s+\[RAX\s*\+\s*"
            r"(?P<offset>0x[0-9A-Fa-f]+)\]`\s*$",
            report_text,
            re.IGNORECASE,
        )
    ]
    oracle_calls = list(
        re.finditer(
            r"\(\s*\*\s*this\s*->\s*vftablePtr\s*->\s*(?P<method>vfunction\d+)\s*\)\s*"
            r"\((?P<arguments>[^()]*)\)",
            ghidra,
            re.IGNORECASE,
        )
    )
    generated_calls = list(
        re.finditer(
            r"\(\s*\*\*\s*\(\s*code\s*\*\*\s*\)\s*\(\s*\*\s*\(\s*"
            r"(?:int8|uint8|undefined8)\s*\*\s*\)\s*this\s*\+\s*"
            r"(?P<offset>0x[0-9A-Fa-f]+|[0-9]+)\s*\)\s*\)\s*"
            r"\((?P<arguments>[^()]*)\)",
            generated,
            re.IGNORECASE,
        )
    )
    if (
        not instruction_offsets
        or len(instruction_offsets) != len(oracle_calls)
        or len(oracle_calls) != len(generated_calls)
    ):
        return None

    def normalized_arguments(arguments: str) -> list[str]:
        return canonicalize(f"void call(void *this, void *param_1) {{ target({arguments}); }}")

    replacements: list[tuple[int, int, str]] = []
    for raw_offset, oracle_call, generated_call in zip(instruction_offsets, oracle_calls, generated_calls):
        generated_offset_text = generated_call.group("offset")
        generated_offset = (
            int(generated_offset_text, 16)
            if generated_offset_text.lower().startswith("0x")
            else int(generated_offset_text, 10)
        )
        if (
            raw_offset != generated_offset
            or normalized_arguments(oracle_call.group("arguments"))
            != normalized_arguments(generated_call.group("arguments"))
        ):
            return None
        replacement = f"(*this->vftablePtr->{oracle_call.group('method')})({generated_call.group('arguments')})"
        replacements.append((generated_call.start(), generated_call.end(), replacement))

    for start, end, replacement in reversed(replacements):
        generated = generated[:start] + replacement + generated[end:]
    return ghidra, generated


def normalize_verified_global_vtable_call_aliases(
    ghidra_source: str, generated_source: str, report_text: str, source_root: Path | None
) -> tuple[str, str] | None:
    """Align a Ghidra raw global-vtable dispatch with its asserted generated C++ method slot.

    This only changes call spelling after the report proves the loaded table address, receiver address, and raw
    indirect-jump offset, and a generated type header proves that the named ``vfunctionN`` occupies that offset.
    The call arguments remain untouched so any real argument or width differences still affect the score.
    """
    if source_root is None:
        return None
    if "PTR_vftable_" not in ghidra_source or "vfunction" not in generated_source:
        return None
    ghidra = extract_first_function(strip_preprocessor_lines(strip_comments(ghidra_source)))
    generated = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))

    oracle_call_pattern = re.compile(
        r"\(\s*\*\*\s*\(\s*code\s*\*\*\s*\)\s*\(\s*PTR_vftable_"
        r"(?P<address>[0-9A-Fa-f]+)\s*\+\s*(?P<offset>0x[0-9A-Fa-f]+)\s*\)\s*\)\s*(?P<call_open>\s*\()",
        re.IGNORECASE,
    )
    generated_call_pattern = re.compile(
        r"(?P<class>(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)::(?P<method>vfunction\d+)"
        r"(?P<call_open>\s*\()\s*\(\s*(?P<cast_type>(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)"
        r"\s*\*\s*\)\s*(?P<address>0x[0-9A-Fa-f]+)",
        re.IGNORECASE,
    )

    def call_arguments(source: str, opening: int) -> tuple[list[str], int] | None:
        depth = 0
        quoted: str | None = None
        escaped = False
        closing = -1
        for index in range(opening, len(source)):
            character = source[index]
            if quoted is not None:
                if escaped:
                    escaped = False
                elif character == "\\":
                    escaped = True
                elif character == quoted:
                    quoted = None
                continue
            if character in ("'", '"'):
                quoted = character
            elif character == "(":
                depth += 1
            elif character == ")":
                depth -= 1
                if depth == 0:
                    closing = index
                    break
        if closing < 0:
            return None

        arguments: list[str] = []
        start = opening + 1
        depth = 0
        quoted = None
        escaped = False
        for index in range(start, closing):
            character = source[index]
            if quoted is not None:
                if escaped:
                    escaped = False
                elif character == "\\":
                    escaped = True
                elif character == quoted:
                    quoted = None
                continue
            if character in ("'", '"'):
                quoted = character
            elif character in "([{":
                depth += 1
            elif character in ")]}":
                depth -= 1
            elif character == "," and depth == 0:
                arguments.append(source[start:index].strip())
                start = index + 1
        tail = source[start:closing].strip()
        if tail or arguments:
            arguments.append(tail)
        return arguments, closing

    oracle_calls = list(oracle_call_pattern.finditer(ghidra))
    generated_calls = list(generated_call_pattern.finditer(generated))
    if not oracle_calls or len(oracle_calls) != len(generated_calls):
        return None
    method_slots = cached_verified_type_layouts(str(source_root.resolve()))[1]

    raw_jump_offsets = Counter(
        int(match.group("offset"), 16)
        for match in re.finditer(
            r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`JMP\s+qword ptr\s+\[RAX\s*\+\s*"
            r"(?P<offset>0x[0-9A-Fa-f]+)\]`\s*$",
            report_text,
            re.IGNORECASE,
        )
    )
    raw_load_addresses = Counter(
        int(match.group("address"), 16)
        for match in re.finditer(
            r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`MOV\s+RAX\s*,\s*qword ptr\s+"
            r"\[0x(?P<address>[0-9A-Fa-f]+)\]`\s*$",
            report_text,
            re.IGNORECASE,
        )
    )
    raw_receiver_addresses = Counter(
        int(match.group("address"), 16)
        for match in re.finditer(
            r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`LEA\s+RCX\s*,\s*"
            r"\[0x(?P<address>[0-9A-Fa-f]+)\]`\s*$",
            report_text,
            re.IGNORECASE,
        )
    )
    instruction_headings = re.findall(r"(?m)^###\s+`0x[0-9A-Fa-f]+`\s+`[^`]+`\s*$", report_text)
    exact_three_instruction_tail_relay = len(instruction_headings) == 3

    oracle_slots: list[tuple[int, int, list[str], int, int]] = []
    generated_slots: list[tuple[int, int, list[str], int, int]] = []
    for match in oracle_calls:
        address = int(match.group("address"), 16)
        offset = int(match.group("offset"), 16)
        opening = match.start("call_open") + match.group("call_open").rfind("(")
        parsed = call_arguments(ghidra, opening)
        if parsed is None:
            return None
        arguments, closing = parsed
        if (
            not arguments
            or re.fullmatch(rf"\s*&\s*PTR_vftable_{address:X}\s*", arguments[0], re.IGNORECASE) is None
            or raw_jump_offsets[offset] == 0
            or raw_load_addresses[address] == 0
            or raw_receiver_addresses[address] == 0
        ):
            return None
        oracle_slots.append((address, offset, arguments[1:], match.start(), closing + 1))

    for match in generated_calls:
        class_name = match.group("class").rsplit("::", 1)[-1]
        method = match.group("method")
        cast_type = match.group("cast_type").rsplit("::", 1)[-1]
        address = int(match.group("address"), 16)
        opening = match.start("call_open") + match.group("call_open").rfind("(")
        parsed = call_arguments(generated, opening)
        if parsed is None:
            return None
        arguments, closing = parsed
        receiver = re.fullmatch(
            r"\s*\(\s*(?P<type>(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)\s*\*\s*\)\s*"
            r"(?P<address>0x[0-9A-Fa-f]+)\s*",
            arguments[0] if arguments else "",
        )
        if (
            receiver is None
            or receiver.group("type").rsplit("::", 1)[-1] != cast_type
            or cast_type != class_name
            or int(receiver.group("address"), 16) != address
        ):
            return None
        generated_slots.append(
            (
                address,
                method_slots.get((f"{class_name}_vftable", method), -1),
                arguments[1:],
                match.start(),
                closing + 1,
            )
        )

    if raw_jump_offsets != Counter(offset for _, offset, _, _, _ in oracle_slots):
        return None
    if raw_load_addresses != Counter(address for address, _, _, _, _ in oracle_slots):
        return None
    if raw_receiver_addresses != Counter(address for address, _, _, _, _ in oracle_slots):
        return None

    ghidra_replacements: list[tuple[int, int, str]] = []
    generated_replacements: list[tuple[int, int, str]] = []
    for oracle_slot, generated_slot in zip(oracle_slots, generated_slots):
        oracle_address, oracle_offset, oracle_arguments, oracle_start, oracle_end = oracle_slot
        generated_address, generated_offset, generated_arguments, generated_start, generated_end = generated_slot
        if (
            oracle_address != generated_address
            or oracle_offset != generated_offset
            or generated_offset < 0
        ):
            return None
        if len(oracle_arguments) != len(generated_arguments):
            incoming_registers = ["in_RDX", "in_R8", "in_R9"]
            if (
                not exact_three_instruction_tail_relay
                or oracle_arguments
                or generated_arguments != incoming_registers
            ):
                return None
            # This exact three-instruction tail relay loads the table in RAX, replaces RCX with the receiver,
            # then jumps through the asserted slot. RDX/R8/R9 are untouched incoming arguments, which Ghidra's
            # unrecovered void signature omits from C while the generated call spells them out.
            oracle_arguments = [f"preserved_incoming_{register[3:]}" for register in incoming_registers]
            generated_arguments = list(oracle_arguments)
        call_name = f"verified_vcall_0x{oracle_address:X}_slot_0x{oracle_offset:X}"
        ghidra_replacements.append((oracle_start, oracle_end, f"{call_name}({', '.join(oracle_arguments)})"))
        generated_replacements.append(
            (generated_start, generated_end, f"{call_name}({', '.join(generated_arguments)})")
        )

    for start, end, replacement in reversed(ghidra_replacements):
        ghidra = ghidra[:start] + replacement + ghidra[end:]
    for start, end, replacement in reversed(generated_replacements):
        generated = generated[:start] + replacement + generated[end:]
    return ghidra, generated


def normalize_complementary_terminal_call_branches(
    ghidra_source: str, generated_source: str
) -> tuple[str, str] | None:
    """Put exact complementary equality branches with terminal direct calls into one comparison order.

    Ghidra and the native emitter can choose opposite branch polarity while preserving the same two call paths.
    This rewrite accepts only functions with one top-level ``==``/``!=`` guard, no statements before it except local
    declarations, and exactly one direct call plus return on each path. Both predicates must have identical
    canonicalized operands; nested conditions, assignments, and non-returning paths are left untouched.
    """

    def split(source: str) -> tuple[str, str, str, str, str, str, str] | None:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening:
            return None
        body = function[opening + 1 : closing]
        if_match = re.search(r"\bif\s*\(", body)
        if if_match is None:
            return None
        prefix = body[: if_match.start()]
        declarations = re.compile(
            r"^\s*(?:(?:const\s+|volatile\s+)*(?:undefined[1248]|int[1248]|uint[1248]|"
            r"int|uint|longlong|ulonglong|long|ulong|short|ushort|char|byte|float|double)\s+"
            r"[A-Za-z_]\w*\s*;\s*)*$",
            re.IGNORECASE,
        )
        if not declarations.fullmatch(prefix):
            return None

        condition_open = body.find("(", if_match.start())
        depth = 0
        condition_close = -1
        for index in range(condition_open, len(body)):
            if body[index] == "(":
                depth += 1
            elif body[index] == ")":
                depth -= 1
                if depth == 0:
                    condition_close = index
                    break
        if condition_close < 0:
            return None
        condition = body[condition_open + 1 : condition_close].strip()

        # Find one comparison at the condition's outer level. Comparisons inside casts or nested expressions do not
        # determine the branch polarity accepted by this normalizer.
        comparison: tuple[int, str] | None = None
        depth = 0
        index = 0
        while index < len(condition) - 1:
            character = condition[index]
            if character == "(":
                depth += 1
            elif character == ")":
                depth -= 1
            elif depth == 0:
                operator = condition[index : index + 2]
                if operator in {"&&", "||"} or character in "&|^?,:":
                    return None
                if operator in {"==", "!="}:
                    if comparison is not None:
                        return None
                    comparison = (index, operator)
                    index += 1
            index += 1
        if comparison is None:
            return None
        comparison_index, operator = comparison
        left_operand = condition[:comparison_index].strip()
        right_operand = condition[comparison_index + 2 :].strip()
        if not left_operand or not right_operand:
            return None

        block_open = condition_close + 1
        while block_open < len(body) and body[block_open].isspace():
            block_open += 1
        if block_open >= len(body) or body[block_open] != "{":
            return None
        depth = 0
        block_close = -1
        for index in range(block_open, len(body)):
            if body[index] == "{":
                depth += 1
            elif body[index] == "}":
                depth -= 1
                if depth == 0:
                    block_close = index
                    break
        if block_close < 0:
            return None
        then_body = body[block_open + 1 : block_close].strip()
        else_body = body[block_close + 1 :].strip()
        call_statement = re.compile(
            r"(?s)(?:[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*)\s*\([^;]*\)\s*;\s*return\s*;"
        )
        if call_statement.fullmatch(then_body) is None or call_statement.fullmatch(else_body) is None:
            return None
        return function[: opening + 1], prefix, left_operand, right_operand, operator, then_body, else_body

    ghidra_parts = split(ghidra_source)
    generated_parts = split(generated_source)
    if ghidra_parts is None or generated_parts is None:
        return None

    def expression_tokens(expression: str) -> list[str]:
        return canonicalize(f"void _expression(void) {{ return ({expression}); }}")

    if expression_tokens(ghidra_parts[2]) != expression_tokens(generated_parts[2]):
        return None
    if expression_tokens(ghidra_parts[3]) != expression_tokens(generated_parts[3]):
        return None
    if ghidra_parts[4] == generated_parts[4]:
        return None

    def normalized(parts: tuple[str, str, str, str, str, str, str]) -> str:
        signature, prefix, left_operand, right_operand, operator, then_body, else_body = parts
        if operator == "!=":
            then_body, else_body = else_body, then_body
        return (
            signature
            + prefix
            + f"if ({left_operand} == {right_operand}) {{\n{then_body}\n}} else {{\n{else_body}\n}}\n}}"
        )

    return normalized(ghidra_parts), normalized(generated_parts)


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


def inline_verified_this_pointer_aliases(source: str) -> str:
    """Inline local pointer aliases whose sole initializer is a verified `this` address."""
    function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    opening = function.find("{")
    closing = function.rfind("}")
    if opening < 0 or closing < opening:
        return source
    body = function[opening + 1 : closing]
    declaration = re.compile(
        r"(?m)^\s*(?:[A-Za-z_]\w*(?:<[^<>]+>)?\s+)+\*+\s*(?P<name>[A-Za-z_]\w*)\s*;\s*$"
    )
    assignment_template = (
        r"(?m)^\s*{name}\s*=\s*(?P<value>PTR\s*\(\s*this\s*,\s*"
        r"0[xX][0-9A-Fa-f]+\s*\))\s*;\s*$"
    )
    for declaration_match in declaration.finditer(body):
        name = declaration_match.group("name")
        assignment = re.compile(assignment_template.format(name=re.escape(name)))
        assignment_match = assignment.search(body)
        if assignment_match is None:
            continue
        declaration_span = declaration_match.span()
        assignment_span = assignment_match.span()
        if declaration_span[0] == assignment_span[0]:
            continue
        remaining = body[: declaration_span[0]] + body[declaration_span[1] : assignment_span[0]] + body[
            assignment_span[1] :
        ]
        if assignment_span[0] < declaration_span[0]:
            remaining = body[: assignment_span[0]] + body[assignment_span[1] : declaration_span[0]] + body[
                declaration_span[1] :
            ]
        uses = list(re.finditer(rf"\b{re.escape(name)}\b", remaining))
        if not uses or any(
            remaining[match.start() :].lstrip().startswith(name + " =")
            or remaining[: match.start()].rstrip()[-1:] not in {"(", ","}
            or remaining[match.end() :].lstrip()[:1] not in {")", ","}
            for match in uses
        ):
            continue
        value = assignment_match.group("value")
        body = re.sub(rf"\b{re.escape(name)}\b", value, remaining)
        break
    return function[: opening + 1] + body + function[closing:]


def canonicalize(
    source: str,
    this_array_stride: int | None = None,
    verified_member_field_offsets: dict[tuple[str, str], int] | None = None,
    verified_this_class_member_offsets: dict[str, int] | None = None,
) -> list[str]:
    source = strip_preprocessor_lines(strip_comments(source))
    source = extract_first_function(source)
    # The inputs are already paired by function address; its source-level symbol is presentation metadata.
    signature = source[: source.find("{")]
    bounds = function_parameter_bounds(signature)
    if bounds is not None:
        function_names = list(re.finditer(r"\b[A-Za-z_]\w*\b", signature[: bounds[0]]))
        if function_names:
            name = function_names[-1]
            source = source[: name.start()] + "FUNCTION" + source[name.end() :]
    # Native provider output can retain a canonical imported pointer identity; it is the project's void-pointer type.
    source = re.sub(r"\btype\.pdb\.primitive\.void_pointer\b", "PVOID", source)
    source = normalize_pointer_parameter_array_accesses(source)
    source = normalize_this_memory_accesses(
        source,
        this_array_stride,
        verified_member_field_offsets,
        verified_this_class_member_offsets,
    )
    source = inline_verified_this_pointer_aliases(source)
    # An address-of Ghidra data symbol and the same literal address emitted by ReCode denote the same pointer.
    source = re.sub(
        r"&\s*_?(?:DAT|UNK)_([0-9A-Fa-f]+)",
        lambda match: f"0x{match.group(1)}",
        source,
        flags=re.IGNORECASE,
    )
    source = re.sub(
        r"(?<![A-Za-z0-9_])_?(?:PTR_)?(?:DAT|UNK)_(?P<address>[0-9A-Fa-f]+)"
        r"(?:\s*\.\s*_(?P<lane>0|4|8|12)_4_)?",
        lambda match: f"GLOBAL_DATA_{int(match.group('address'), 16) + (int(match.group('lane')) if match.group('lane') else 0):X}",
        source,
        flags=re.IGNORECASE,
    )
    # Ghidra may name a scalar float global as fRam<absolute-address> while ReCode uses DAT_<address>.
    source = re.sub(
        r"\bfRam(?P<address>[0-9A-Fa-f]{16})\b",
        lambda match: f"GLOBAL_DATA_{int(match.group('address'), 16):X}",
        source,
        flags=re.IGNORECASE,
    )
    # An explicit cast of integer zero to a pointer is the same null pointer constant as an uncast zero.
    source = re.sub(
        r"\(\s*[A-Za-z_][A-Za-z0-9_:<>,\s]*\s*\*\s*\)\s*(?:0[xX]0+|0)(?![\w.])",
        "0",
        source,
    )
    # Ghidra's FUN_<address> and ReCode's func_0x<address> fallback identify the same exact entry point.
    source = re.sub(
        r"\b(?:FUN_|func_0x)(?P<address>[0-9A-Fa-f]+)\b",
        lambda match: f"FUN_{int(match.group('address'), 16):X}",
        source,
        flags=re.IGNORECASE,
    )
    source = re.sub(
        r"\b(?:[A-Za-z_]\w*(?:<[^<>]*>)?(?:\.[A-Za-z_]\w*(?:<[^<>]*>)?)*::)+(?=[A-Za-z_]\w*)",
        "",
        source,
    )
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


def canonicalize_fast_scan(source: str) -> list[str]:
    """Tokenize one function for bulk ranking without verified semantic normalizers."""
    source = strip_preprocessor_lines(strip_comments(source))
    source = extract_first_function(source)
    source = re.sub(
        r"\b(?:[A-Za-z_]\w*(?:<[^<>]*>)?(?:\.[A-Za-z_]\w*(?:<[^<>]*>)?)*::)+(?=[A-Za-z_]\w*)",
        "",
        source,
    )
    source = re.sub(r"\b(?:__ptr64|__unaligned|__restrict__?)\b", " ", source)

    brace = source.find("{")
    signature = source[:brace]
    bounds = function_parameter_bounds(signature)
    if bounds is not None:
        function_names = list(re.finditer(r"\b[A-Za-z_]\w*\b", signature[: bounds[0]]))
        if function_names:
            name = function_names[-1]
            source = source[: name.start()] + "FUNCTION" + source[name.end() :]
            brace = source.find("{")
            signature = source[:brace]

    names = parameter_names(signature)
    if "__thiscall" in signature:
        parameter_map = {"this": "ARG0"}
        argument_names = [name for name in names if name != "this"]
        parameter_map.update({name: f"ARG{index + 1}" for index, name in enumerate(argument_names)})
    else:
        parameter_map = {name: f"ARG{index}" for index, name in enumerate(names)}

    local_map: dict[str, str] = {}
    tokens: list[str] = []
    for token in TOKEN_RE.findall(source):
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
    if not re.search(r"(?m)^- \*\*Thunk:\*\* `true`\s*$", report_text):
        return None
    match = re.search(
        r"(?m)^# Function `thunk_FUN_([0-9A-Fa-f]+)` at `0x[0-9A-Fa-f]+`\s*$",
        report_text,
    )
    return match.group(1).upper() if match is not None else None


def is_unrecovered_indirect_thunk_stub(report_text: str, target_address: str) -> bool:
    """Recognize Ghidra's one-instruction stack-indirect thunk when its C output is only a recovery stub."""
    target_address = target_address.upper().lstrip("0")
    if (
        ghidra_report_status(report_text) != "ghidra_unrecovered_control_flow"
        or direct_thunk_target_address(report_text) != target_address
    ):
        return False

    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return False
    section = low_pcode.group(1)
    instruction_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", section)
    if instruction_count is None or instruction_count.group(1) != "1":
        return False
    if not re.search(
        r"(?m)^### `0x[0-9A-Fa-f]+` `JMP qword ptr \[RSP \+ -0x0*8\]`\s*$",
        section,
    ):
        return False

    source = extract_ghidra_function(report_text)
    if source is None:
        return False
    function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    opening = function.find("{")
    closing = function.rfind("}")
    if opening < 0 or closing <= opening:
        return False
    body = function[opening + 1 : closing]
    body = re.sub(
        r"(?m)^\s*(?:undefined\d+|raw_\d+|u?int\d+|int\d+|byte)\s+UNRECOVERED_JUMPTABLE\s*;\s*",
        "",
        body,
    )
    return canonicalize(body) == [
        "(",
        "*",
        "UNRECOVERED_JUMPTABLE",
        ")",
        "(",
        ")",
        ";",
        "return",
        ";",
    ]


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


def _constant_return_value(source: str) -> tuple[int, str] | None:
    """Accept a side-effect-free body consisting of exactly one integer-literal return."""
    function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    opening = function.find("{")
    closing = function.rfind("}")
    if opening < 0 or closing <= opening:
        return None
    match = re.fullmatch(
        r"\s*return\s+(?P<sign>[+-]?)(?P<value>0[xX][0-9A-Fa-f]+|[0-9]+)(?:[uUlL]+)?\s*;\s*",
        function[opening + 1 : closing],
    )
    if match is None:
        return None
    value_text = match.group("value")
    value = int(value_text, 16 if value_text.lower().startswith("0x") else 10)
    if match.group("sign") == "-":
        value = -value
    elif match.group("sign") == "+":
        pass
    return value, str(value)


def _canonical_function_return_type(source: str) -> list[str] | None:
    """Return canonical declaration tokens before the function name."""
    function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    if "{" not in function:
        return None
    tokens = canonicalize(function)
    try:
        return [
            token
            for token in tokens[: tokens.index("FUNCTION")]
            if token.lower() not in {"__cdecl", "__thiscall", "__fastcall", "__vectorcall"}
        ]
    except ValueError:
        return None


def wrapper_parameter_types_compatible(
    left: tuple[tuple[str, ...], ...], right: tuple[tuple[str, ...], ...]
) -> bool:
    """Allow exact parameter tokens plus a one-byte `char`/signed-byte spelling pair.

    A generated ABI-forwarding wrapper may spell a signed byte as `int1` while the
    verified callee declaration uses `char`. Tail-wrapper expansion also requires
    strong caller-to-callee body evidence, so this does not erase signed/unsigned,
    width, pointer, or other ABI differences.
    """
    if len(left) != len(right):
        return False
    for left_type, right_type in zip(left, right):
        if left_type == right_type:
            continue
        if {left_type, right_type} == {("char",), ("signed_8",)}:
            continue
        return False
    return True


def normalize_verified_direct_jmp_constant_return_pair(
    report_text: str,
    report_source: str,
    generated_source: str,
    report_path: Path,
    source_root: Path,
    reports_root: Path,
) -> tuple[str, str] | None:
    """Fold a generated returning method-call wrapper only when both reports prove a JMP to a matching constant leaf.

    Ghidra can render a direct JMP wrapper as the final constant return while the generated C++ retains the
    forwarded method call. The rewrite is restricted to a one-instruction root JMP, a no-argument target whose
    complete machine listing contains only immediate register writes and RET, identical pure-constant target C
    bodies, and a generated wrapper that returns the sole call result with ``this`` as its only argument.
    """
    target_address = direct_single_jmp_target_address(report_text)
    caller_address = parse_address(report_path)
    if target_address is None or caller_address is None or target_address.lstrip("0") == caller_address.lstrip("0"):
        return None
    caller_function = extract_first_function(strip_preprocessor_lines(strip_comments(report_source)))
    if "{" not in caller_function or parameter_names(caller_function.split("{", 1)[0]):
        return None
    oracle_value = _constant_return_value(report_source)
    if oracle_value is None:
        return None

    target_report_path = reports_root / f"FUN_{target_address}.md"
    target_source_path = source_path(source_root, target_address)
    try:
        if (
            target_report_path.stat().st_size > 64 * 1024
            or target_source_path.stat().st_size > 64 * 1024
            or parse_address(target_report_path) != target_address.upper()
        ):
            return None
        target_report = target_report_path.read_text(encoding="utf-8", errors="replace")
        target_oracle = extract_ghidra_function(target_report)
        target_generated = target_source_path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    if target_oracle is None or not ghidra_report_is_scoreable(ghidra_report_status(target_report)):
        return None

    target_value = _constant_return_value(target_oracle)
    generated_target_value = _constant_return_value(target_generated)
    target_low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", target_report)
    if target_value is None or generated_target_value != target_value or target_value != oracle_value:
        return None
    if canonicalize(target_oracle) != canonicalize(target_generated):
        return None
    if (
        _canonical_function_return_type(generated_source) != _canonical_function_return_type(target_oracle)
        or _canonical_function_return_type(target_oracle) != _canonical_function_return_type(target_generated)
    ):
        return None
    if target_low_pcode is None:
        return None
    instruction_section = target_low_pcode.group(1)
    instruction_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", instruction_section)
    instructions = re.findall(r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", instruction_section)
    safe_instruction = re.compile(
        r"(?:MOV\s+[A-Z][A-Z0-9]*\s*,\s*(?:0[xX][0-9A-Fa-f]+|[0-9]+)"
        r"|XOR\s+([A-Z][A-Z0-9]*)\s*,\s*([A-Z][A-Z0-9]*)|NOP|RET)",
        re.IGNORECASE,
    )
    if (
        instruction_count is None
        or not 1 <= int(instruction_count.group(1)) <= 8
        or int(instruction_count.group(1)) != len(instructions)
        or not instructions
        or instructions[-1].upper() != "RET"
        or any(
            (match := safe_instruction.fullmatch(instruction)) is None
            or (match.group(1) is not None and match.group(1).upper() != match.group(2).upper())
            for instruction in instructions
        )
    ):
        return None

    target_name = re.search(r"(?m)^# Function `([^`]+)` at `0x[0-9A-Fa-f]+`\s*$", target_report)
    target_namespace = re.search(r"(?m)^- \*\*Namespace:\*\* `([^`]+)`\s*$", target_report)
    if target_name is None or target_namespace is None:
        return None
    method_name = target_name.group(1).rsplit("::", 1)[-1]
    namespace = re.sub(r"\s+\([^)]*\)$", "", target_namespace.group(1))
    if namespace == "Global" or not re.fullmatch(r"[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*", namespace):
        return None
    qualified_method = f"{namespace}::{method_name}"
    generated_function = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    opening = generated_function.find("{")
    closing = generated_function.rfind("}")
    if opening < 0 or closing <= opening:
        return None
    statements = [part.strip() for part in generated_function[opening + 1 : closing].split(";") if part.strip()]
    method_pattern = re.compile(rf"(?<![A-Za-z0-9_:]){re.escape(qualified_method)}\s*\(\s*this\s*\)")
    if len(statements) == 1:
        returned_call = re.fullmatch(r"return\s+(.*?)\s*", statements[0])
        if returned_call is None or method_pattern.fullmatch(returned_call.group(1)) is None:
            return None
    elif len(statements) == 3:
        declaration = re.fullmatch(r"(?P<type>[A-Za-z_]\w*)\s+(?P<local>[A-Za-z_]\w*)", statements[0])
        assignment = re.fullmatch(r"(?P<local>[A-Za-z_]\w*)\s*=\s*(?P<call>.+)", statements[1])
        returned_local = re.fullmatch(r"return\s+(?P<local>[A-Za-z_]\w*)", statements[2])
        if (
            declaration is None
            or assignment is None
            or returned_local is None
            or declaration.group("local") != assignment.group("local")
            or declaration.group("local") != returned_local.group("local")
            or TYPE_ALIASES.get(declaration.group("type").lower(), declaration.group("type").lower())
            != (_canonical_function_return_type(target_oracle) or [""])[-1]
            or method_pattern.fullmatch(assignment.group("call")) is None
        ):
            return None
    else:
        return None

    # The target has no explicit parameters, so forwarding the caller's receiver adds no observable input.
    if parameter_names(target_oracle.split("{", 1)[0]) or parameter_names(target_generated.split("{", 1)[0]):
        return None
    normalized_generated = (
        extract_first_function(strip_preprocessor_lines(strip_comments(report_source))).split("{", 1)[0]
        + "{\n  return "
        + target_value[1]
        + ";\n}"
    )
    return report_source, normalized_generated


def is_direct_forwarding_call_to_name(source: str, target_name: str) -> bool:
    """Accept only a wrapper whose complete body forwards every argument to one exact callee name."""
    tokens = canonicalize(source)
    clean_source = strip_preprocessor_lines(strip_comments(source))
    signature = clean_source[: clean_source.find("{")]
    expected_arguments = [f"ARG{index}" for index, _ in enumerate(parameter_names(signature))]
    try:
        opening = tokens.index("{")
    except ValueError:
        return False
    body = tokens[opening + 1 : -1]
    expected_target = target_name.casefold()
    statements: list[list[str]] = []
    current: list[str] = []
    for token in body:
        if token == ";":
            statements.append(current)
            current = []
        else:
            current.append(token)
    if current:
        statements.append(current)

    def call_forwards_all_arguments(call: list[str]) -> bool:
        if (
            len(call) < 3
            or call[0].upper().removeprefix("THUNK_").casefold() != expected_target
            or call[1] != "("
        ):
            return False
        cursor = 2
        arguments: list[str] = []
        if cursor < len(call) and call[cursor] != ")":
            while cursor < len(call):
                argument = call[cursor]
                if re.fullmatch(r"ARG\d+", argument) is None:
                    return False
                arguments.append(argument)
                cursor += 1
                if cursor >= len(call):
                    return False
                if call[cursor] == ")":
                    break
                if call[cursor] != ",":
                    return False
                cursor += 1
        return arguments == expected_arguments and cursor == len(call) - 1 and call[cursor] == ")"

    if len(statements) == 1:
        statement = statements[0]
        if statement and statement[0] == "return":
            return call_forwards_all_arguments(statement[1:])
        return call_forwards_all_arguments(statement)
    if len(statements) == 2:
        return call_forwards_all_arguments(statements[0]) and statements[1] == ["return"]
    if len(statements) != 3:
        return False

    # The native C printer often stores a non-void call result in a temporary before returning it:
    #   int8 result; result = FUN_target(param_1); return result;
    # Accept only this exact three-statement form so wrappers with extra effects or an altered/discarded result
    # cannot be treated as equivalent to the target body.
    declaration, assignment, returned = statements
    if len(declaration) < 2:
        return False
    local_name = declaration[-1]
    if re.fullmatch(r"LOCAL_\d+", local_name) is None or "=" in declaration[:-1]:
        return False
    return (
        len(assignment) >= 2
        and assignment[:2] == [local_name, "="]
        and call_forwards_all_arguments(assignment[2:])
        and returned == ["return", local_name]
    )


def is_direct_forwarding_thunk(source: str, target_address: str) -> bool:
    """Accept a pure wrapper that forwards every argument to the address-named target."""
    return is_direct_forwarding_call_to_name(source, f"FUN_{target_address}")


def function_name_and_signature(source: str) -> tuple[str, str] | None:
    """Return the first function's unqualified name and declaration when the signature is parseable."""
    clean_source = strip_preprocessor_lines(strip_comments(source))
    function = extract_first_function(clean_source)
    opening = function.find("{")
    if opening < 0:
        return None
    signature = function[:opening].strip()
    bounds = function_parameter_bounds(signature)
    if bounds is None:
        return None
    identifiers = list(re.finditer(r"[A-Za-z_]\w*", signature[: bounds[0]]))
    if not identifiers:
        return None
    return identifiers[-1].group(), signature


def is_verified_named_thunk_forwarder(
    wrapper_source: str, target_report_text: str, target_source: str, target_address: str
) -> bool:
    """Accept a named-symbol edge only when the target address report, both ABIs, and wrapper body agree."""
    header = re.search(r"(?m)^# Function `([^`]+)` at `0x([0-9A-Fa-f]+)`\s*$", target_report_text)
    if header is None or header.group(2).upper() != target_address.upper():
        return False
    target_name = header.group(1)
    if re.fullmatch(r"[A-Za-z_]\w*", target_name) is None:
        return False
    if not ghidra_report_is_scoreable(ghidra_report_status(target_report_text)):
        return False
    target_oracle = extract_ghidra_function(target_report_text)
    if target_oracle is None:
        return False
    wrapper_identity = function_name_and_signature(wrapper_source)
    target_identity = function_name_and_signature(target_source)
    oracle_identity = function_name_and_signature(target_oracle)
    if wrapper_identity is None or target_identity is None or oracle_identity is None:
        return False
    wrapper_name, wrapper_signature = wrapper_identity
    generated_target_name, generated_target_signature = target_identity
    oracle_target_name, oracle_target_signature = oracle_identity
    if (
        wrapper_name.casefold() == target_name.casefold()
        or generated_target_name.casefold() != target_name.casefold()
        or oracle_target_name.casefold() != target_name.casefold()
        or _canonical_function_return_type(wrapper_source) != _canonical_function_return_type(target_source)
        or _canonical_function_return_type(target_source) != _canonical_function_return_type(target_oracle)
        or function_parameter_type_tokens(wrapper_signature) is None
        or function_parameter_type_tokens(wrapper_signature)
        != function_parameter_type_tokens(generated_target_signature)
        or function_parameter_type_tokens(generated_target_signature)
        != function_parameter_type_tokens(oracle_target_signature)
    ):
        return False
    convention_pattern = r"\b__(?:thiscall|cdecl|stdcall|fastcall|vectorcall)\b"
    wrapper_conventions = tuple(re.findall(convention_pattern, wrapper_signature))
    target_conventions = tuple(re.findall(convention_pattern, generated_target_signature))
    oracle_conventions = tuple(re.findall(convention_pattern, oracle_target_signature))
    if wrapper_conventions != target_conventions or target_conventions != oracle_conventions:
        return False
    return is_direct_forwarding_call_to_name(wrapper_source, target_name)


def is_single_call_forwarding_thunk(source: str) -> bool:
    """Recognize a source-level one-call wrapper whose target name may be a Ghidra alias."""
    clean_source = strip_preprocessor_lines(strip_comments(source))
    function = extract_first_function(clean_source)
    opening = function.find("{")
    closing = function.rfind("}")
    if opening < 0 or closing <= opening:
        return False
    signature = function[:opening]
    expected_arguments = parameter_names(signature)
    body = function[opening + 1 : closing]
    match = re.fullmatch(
        r"\s*(?:return\s+)?(?:[A-Za-z_]\w*::)*(?P<target>[A-Za-z_]\w*)\s*"
        r"\((?P<arguments>[^()]*)\)\s*;\s*(?:return\s*;\s*)?",
        body,
    )
    if match is None:
        return False
    argument_text = match.group("arguments").strip()
    arguments = [] if not argument_text else [argument.strip() for argument in argument_text.split(",")]
    return arguments == expected_arguments and all(
        re.fullmatch(r"[A-Za-z_]\w*", argument) is not None for argument in arguments
    )


def direct_forwarding_target_address(source: str) -> str | None:
    """Return the target only when the whole generated function forwards directly to it."""
    tokens = canonicalize(source)
    try:
        opening = tokens.index("{")
    except ValueError:
        return None
    body = tokens[opening + 1 : -1]
    for token in body:
        match = re.fullmatch(r"FUN_([0-9A-F]+)", token, flags=re.IGNORECASE)
        if match is not None and is_direct_forwarding_thunk(source, match.group(1)):
            return match.group(1).upper()
    return None


def generated_forwarder_argument_count_matches_target(wrapper_source: str, target_source: str) -> bool:
    """Require a generated forwarding edge to preserve the target's explicit argument count."""
    wrapper = extract_first_function(strip_preprocessor_lines(strip_comments(wrapper_source)))
    target = extract_first_function(strip_preprocessor_lines(strip_comments(target_source)))
    wrapper_open = wrapper.find("{")
    target_open = target.find("{")
    if wrapper_open < 0 or target_open < 0:
        return False
    wrapper_parameters = parameter_chunks(wrapper[:wrapper_open])
    target_parameters = parameter_chunks(target[:target_open])
    if not wrapper_parameters or not target_parameters:
        return False
    if "..." in wrapper_parameters or "..." in target_parameters:
        return False
    wrapper_count = 0 if wrapper_parameters == ["void"] else len(wrapper_parameters)
    target_count = 0 if target_parameters == ["void"] else len(target_parameters)
    return wrapper_count == target_count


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
        next_path = source_path(source_root, next_address)
        if next_path.is_file():
            try:
                if current_path.stat().st_size > 256 * 1024 or next_path.stat().st_size > 256 * 1024:
                    return False
                wrapper_source = current_path.read_text(encoding="utf-8", errors="replace")
                target_source = next_path.read_text(encoding="utf-8", errors="replace")
            except OSError:
                return False
            if not generated_forwarder_argument_count_matches_target(wrapper_source, target_source):
                return False
        if next_address == target_address:
            return True
        if next_address in visited:
            return False
        visited.add(next_address)
        current_path = next_path
    return False


def normalize_verified_local_thunk_call_aliases(
    ghidra_source: str,
    generated_source: str,
    report_path: Path,
    source_root: Path,
) -> tuple[str, str] | None:
    """Match generated calls through a local one-JMP thunk to Ghidra's verified final thunk target.

    The rewrite is attempted only when Ghidra prints a ``thunk_FUN_<target>`` call, the generated caller uses an
    address fallback, the fallback has a local generated source, that source forwards directly to the same target,
    and the helper's oracle report records a one-instruction JMP to that target. Only four fallback calls are
    considered per function, and both helper artifacts are size-bounded.
    """
    oracle_targets = {
        address.upper()
        for address in re.findall(r"(?i)\bthunk_FUN_([0-9a-f]{8,16})\s*\(", ghidra_source)
    }
    if not oracle_targets:
        return None
    fallback_call = re.compile(r"(?i)(?<![A-Za-z0-9_])func_0x0*([0-9a-f]{8,16})\s*\(\s*\)")
    matches = list(fallback_call.finditer(generated_source))
    if not matches or len(matches) > 4:
        return None

    report_root = report_path.parent
    replacements: list[tuple[int, int, str, str]] = []
    for match in matches:
        address = match.group(1).upper().lstrip("0")
        if not address:
            continue
        helper_source_path = source_path(source_root, address)
        helper_report_path = report_root / f"FUN_{address}.md"
        if not helper_source_path.is_file() or not helper_report_path.is_file():
            continue
        try:
            if helper_source_path.stat().st_size > 256 * 1024 or helper_report_path.stat().st_size > 256 * 1024:
                continue
            helper_source = helper_source_path.read_text(encoding="utf-8", errors="replace")
            helper_report = helper_report_path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue

        target = direct_thunk_target_address(helper_report)
        if (
            target is None
            or target not in oracle_targets
            or direct_single_jmp_target_address(helper_report) != target
            or not generated_forwarding_chain_reaches(helper_source_path, target, source_root)
        ):
            continue
        replacements.append((match.start(), match.end(), target, f"FUN_{target}()"))

    if not replacements:
        return None
    normalized_generated = generated_source
    matched_targets: set[str] = set()
    for start, end, target, replacement in reversed(replacements):
        normalized_generated = normalized_generated[:start] + replacement + normalized_generated[end:]
        matched_targets.add(target)
    normalized_ghidra = ghidra_source
    for target in matched_targets:
        normalized_ghidra = re.sub(
            rf"\bthunk_FUN_{re.escape(target)}\b", f"FUN_{target}", normalized_ghidra, flags=re.IGNORECASE
        )
    return normalized_ghidra, normalized_generated


def direct_forwarding_call(source: str) -> tuple[str, int] | None:
    """Accept only a complete function body that forwards every parameter to one named call."""
    tokens = canonicalize(source)
    try:
        opening = tokens.index("{")
    except ValueError:
        return None
    body = tokens[opening + 1 : -1]
    parameter_count = len(parameter_names(source[: source.find("{")]))
    expected_arguments = [f"ARG{index}" for index in range(parameter_count)]
    if body and body[0] == "return":
        body = body[1:]
    if len(body) < 4 or not re.fullmatch(r"[A-Za-z_]\w*", body[0]) or body[1] != "(":
        return None
    target_name = body[0]
    cursor = 2
    arguments: list[str] = []
    if cursor < len(body) and body[cursor] != ")":
        while cursor < len(body):
            if re.fullmatch(r"ARG\d+", body[cursor]) is None:
                return None
            arguments.append(body[cursor])
            cursor += 1
            if cursor >= len(body):
                return None
            if body[cursor] == ")":
                break
            if body[cursor] != ",":
                return None
            cursor += 1
    if arguments != expected_arguments or cursor >= len(body) or body[cursor] != ")":
        return None
    tail = body[cursor + 1 :]
    if tail not in ([";", "return", ";"], [";"]):
        return None
    return target_name, parameter_count


def direct_call_argument_count(source: str, callee: str) -> int | None:
    """Count top-level arguments in the first direct call to `callee` in the function body."""
    tokens = canonicalize(source)
    address_function_name = re.compile(r"(?i)^(?:thunk_)?FUN_[0-9a-f]{8,16}$")
    expected_name = callee.casefold() if address_function_name.fullmatch(callee) else callee
    try:
        opening = tokens.index("{")
    except ValueError:
        return None
    for index in range(opening + 1, len(tokens) - 1):
        actual_name = tokens[index]
        names_match = (
            actual_name.casefold() == expected_name
            if address_function_name.fullmatch(callee)
            else actual_name == callee
        )
        if not names_match or tokens[index + 1] != "(":
            continue
        paren_depth = 1
        bracket_depth = 0
        brace_depth = 0
        commas = 0
        has_argument = False
        for token in tokens[index + 2 :]:
            if token == "(":
                if paren_depth == 1 and bracket_depth == 0 and brace_depth == 0:
                    has_argument = True
                paren_depth += 1
            elif token == ")":
                paren_depth -= 1
                if paren_depth == 0:
                    return commas + 1 if has_argument else 0
            elif token == "[":
                if paren_depth == 1 and bracket_depth == 0 and brace_depth == 0:
                    has_argument = True
                bracket_depth += 1
            elif token == "]":
                bracket_depth = max(0, bracket_depth - 1)
            elif token == "{":
                if paren_depth == 1 and bracket_depth == 0 and brace_depth == 0:
                    has_argument = True
                brace_depth += 1
            elif token == "}":
                brace_depth = max(0, brace_depth - 1)
            elif token == "," and paren_depth == 1 and bracket_depth == 0 and brace_depth == 0:
                commas += 1
            elif paren_depth == 1 and bracket_depth == 0 and brace_depth == 0:
                has_argument = True
        return None
    return None


def normalize_verified_import_thunk_call_pair(
    ghidra_source: str,
    generated_source: str,
    report_text: str,
    report_path: Path,
    source_root: Path,
) -> tuple[str, str] | None:
    """Expand only a generated call through a verified one-instruction imported API thunk.

    The caller report must link the exact local thunk, Ghidra must mark that target as an indirect one-instruction
    thunk, its report name and the generated thunk body must identify the same API, and both callers must pass the
    thunk's complete parameter list. The rewrite changes only the generated callee token; arguments and body effects
    remain visible to the comparator.
    """
    called_addresses = report_called_local_addresses(report_text)
    # Most callers name only a few helpers. Keep import-thunk lookup bounded while allowing larger
    # functions to retain several ordinary callees beside the API wrapper being compared.
    if not called_addresses or len(called_addresses) > 8:
        return None
    replacements: list[tuple[int, int, str]] = []
    for address in called_addresses:
        generated_call = re.compile(
            rf"(?i)(?<![A-Za-z0-9_])(?:thunk_)?FUN_0*{re.escape(address)}(?=\s*\()|"
            rf"(?<![A-Za-z0-9_])func_0x0*{re.escape(address)}(?=\s*\()"
        )
        matches = list(generated_call.finditer(generated_source))
        if len(matches) != 1:
            continue
        helper_report_path = report_path.parent / f"FUN_{address}.md"
        helper_source_path = source_path(source_root, address)
        try:
            if (
                helper_report_path.stat().st_size > 256 * 1024
                or helper_source_path.stat().st_size > 256 * 1024
            ):
                continue
            helper_report = helper_report_path.read_text(encoding="utf-8", errors="replace")
            helper_source = helper_source_path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        if not re.search(r"(?m)^- \*\*Thunk:\*\* `true`\s*$", helper_report):
            continue
        helper_header = re.search(
            r"(?m)^# Function `(?P<name>[A-Za-z_]\w*)` at `0x(?P<address>[0-9A-Fa-f]+)`\s*$",
            helper_report,
        )
        low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", helper_report)
        if helper_header is None or low_pcode is None:
            continue
        if helper_header.group("address").upper().lstrip("0") != address:
            continue
        instruction_count = re.search(r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", low_pcode.group(1))
        if instruction_count is None or instruction_count.group(1) != "1":
            continue
        if not re.search(
            r"(?m)^### `0x[0-9A-Fa-f]+` `JMP (?:qword|dword) ptr \[0x[0-9A-Fa-f]+\]`\s*$",
            low_pcode.group(1),
        ):
            continue
        target_name = helper_header.group("name")
        forwarding = direct_forwarding_call(helper_source)
        if forwarding is None or forwarding[0] != target_name:
            continue
        parameter_count = forwarding[1]
        if direct_call_argument_count(ghidra_source, target_name) != parameter_count:
            continue

        canonical_call_name = f"FUN_{int(address, 16):X}"
        if direct_call_argument_count(generated_source, canonical_call_name) != parameter_count:
            continue
        if direct_call_argument_count(ghidra_source, target_name) != parameter_count:
            continue
        replacements.append((matches[0].start(), matches[0].end(), target_name))
    if not replacements:
        return None
    normalized_generated = generated_source
    for start, end, target_name in sorted(replacements, reverse=True):
        normalized_generated = normalized_generated[:start] + target_name + normalized_generated[end:]
    return ghidra_source, normalized_generated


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


def ghidra_direct_jmp_chain_reaches(
    start_address: str,
    target_address: str,
    reports_root: Path,
    max_hops: int = 8,
) -> bool:
    """Verify a bounded Ghidra JMP chain, including thunk aliases that name its final target."""
    target_address = target_address.upper()
    current_address = start_address.upper()
    visited = {current_address}
    path = [current_address]
    report_texts: dict[str, str] = {}
    for _ in range(max_hops):
        if current_address == target_address:
            break
        report_path = reports_root / f"FUN_{current_address}.md"
        try:
            if report_path.stat().st_size > 1024 * 1024:
                return False
            report_text = report_path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            return False
        next_address = direct_single_jmp_target_address(report_text)
        if next_address is None:
            return False
        next_address = next_address.upper()
        if next_address in visited:
            return False
        report_texts[current_address] = report_text
        visited.add(next_address)
        path.append(next_address)
        current_address = next_address
    else:
        return False

    if current_address != target_address:
        return False
    # A thunk's displayed name can refer to the ultimate destination even when its own JMP lands on another
    # one-instruction thunk. Accept the alias only when that exact address appears later in the proven low-P-Code path.
    for index, address in enumerate(path[:-1]):
        report_text = report_texts.get(address)
        if report_text is None or ghidra_report_status(report_text) != "ghidra_thunk":
            continue
        declared_target = direct_thunk_target_address(report_text)
        if declared_target is None or declared_target.upper() not in path[index + 1 :]:
            return False
    return True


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
    generated_forwarder = generated_forwarding_chain_reaches(generated_path, target_address, source_root)
    generated_member_forwarder = False
    if not generated_forwarder:
        generated_member_forwarder = generated_member_method_forwarder_matches_target(
            generated_path, target_address, source_root
        )
    if (
        ghidra_report_status(report_text) == "ghidra_thunk"
        and ghidra_source is not None
        and is_single_call_forwarding_thunk(ghidra_source)
        and (generated_forwarder or generated_member_forwarder)
    ):
        # A thunk's C output can use its class method alias instead of the raw address name. Keep comparing the
        # wrapper when Ghidra emits only a parameter-preserving call and ReCode independently proves the same
        # one-instruction target from its generated forwarding source.
        return generated_path
    if not generated_forwarder and not generated_member_forwarder:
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
        if ghidra_report_status(current_report_text) == "ghidra_thunk":
            declared_target = direct_thunk_target_address(current_report_text)
            # Default-named thunks carry an explicit ``thunk_FUN_<target>`` alias that can name a later
            # destination in a JMP chain. Named thunks such as imported ``rand`` do not: their exact immediate
            # edge is already proven by the single-JMP Low-Pcode check above, and the generated wrapper below
            # must independently forward to that same edge.
            if declared_target is not None and declared_target != next_address and (
                not ghidra_direct_jmp_chain_reaches(next_address, declared_target, reports_root)
                or not generated_forwarding_chain_reaches(
                    source_path(source_root, current_address), declared_target, source_root
                )
            ):
                break
        next_address = next_address.upper()
        if next_address in visited:
            break
        visited.add(next_address)
        current_generated_path = source_path(source_root, current_address)
        next_generated_path = source_path(source_root, next_address)
        if not next_generated_path.is_file():
            break
        next_report_path = reports_root / f"FUN_{next_address}.md"
        if not next_report_path.is_file():
            break
        try:
            if (
                current_generated_path.stat().st_size > 256 * 1024
                or next_generated_path.stat().st_size > 256 * 1024
                or next_report_path.stat().st_size > 1024 * 1024
            ):
                break
            current_generated_source = current_generated_path.read_text(encoding="utf-8", errors="replace")
            next_generated_source = next_generated_path.read_text(encoding="utf-8", errors="replace")
            next_report_text = next_report_path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            break
        address_forwarder = is_direct_forwarding_thunk(current_generated_source, next_address)
        named_forwarder = (
            ghidra_report_status(current_report_text) == "ghidra_thunk"
            and is_verified_named_thunk_forwarder(
                current_generated_source, next_report_text, next_generated_source, next_address
            )
        )
        if not address_forwarder and not named_forwarder:
            break
        next_oracle_source = extract_ghidra_function(next_report_text)
        if (
            next_oracle_source is not None
            and normalized_report_function_tokens(next_oracle_source) == oracle_tokens
        ):
            comparison_path = next_generated_path
        current_address = next_address

    return comparison_path


def comparison_report_for_expanded_source(
    original_report_path: Path,
    original_report_text: str,
    comparison_source: Path,
    reports_root: Path,
    source_root: Path | None = None,
) -> tuple[Path, str]:
    """Use a forwarded target's raw evidence only when its oracle C body matches the original report body."""
    if comparison_source.parent.name.upper() == original_report_path.stem.upper():
        return original_report_path, original_report_text
    target_report_path = reports_root / f"{comparison_source.parent.name}.md"
    if not target_report_path.is_file():
        return original_report_path, original_report_text
    try:
        target_report_text = target_report_path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return original_report_path, original_report_text
    original_source = extract_ghidra_function(original_report_text)
    target_source = extract_ghidra_function(target_report_text)
    if (
        original_source is None
        or target_source is None
        or normalized_report_function_tokens(original_source) != normalized_report_function_tokens(target_source)
    ):
        target_address = comparison_source.parent.name.removeprefix("FUN_").upper()
        original_address = parse_address(original_report_path)
        wrapper_path = (
            source_path(source_root, original_address)
            if source_root is not None and original_address is not None
            else None
        )
        if (
            target_address
            and wrapper_path is not None
            and direct_thunk_target_address(original_report_text) == target_address
            and is_unrecovered_indirect_thunk_stub(original_report_text, target_address)
        ):
            try:
                if wrapper_path.stat().st_size <= 256 * 1024:
                    wrapper_source = wrapper_path.read_text(encoding="utf-8", errors="replace")
                else:
                    wrapper_source = ""
            except OSError:
                wrapper_source = ""
            if is_direct_forwarding_thunk(wrapper_source, target_address):
                return target_report_path, target_report_text
        return original_report_path, original_report_text
    return target_report_path, target_report_text


def generated_member_method_forwarder_matches_target(
    generated_path: Path, target_address: str, source_root: Path
) -> bool:
    """Resolve a C++ member-method spelling to a target file only for a no-effect thiscall wrapper."""
    target_path = source_path(source_root, target_address)
    try:
        if generated_path.stat().st_size > 256 * 1024 or target_path.stat().st_size > 256 * 1024:
            return False
        wrapper_source = generated_path.read_text(encoding="utf-8", errors="replace")
        target_source = target_path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return False
    wrapper = extract_first_function(strip_preprocessor_lines(strip_comments(wrapper_source)))
    target = extract_first_function(strip_preprocessor_lines(strip_comments(target_source)))
    wrapper_open = wrapper.find("{")
    target_open = target.find("{")
    if wrapper_open < 0 or target_open < 0:
        return False
    wrapper_signature = wrapper[:wrapper_open]
    target_signature = target[:target_open]
    if "__thiscall" not in wrapper_signature or "__thiscall" not in target_signature:
        return False
    wrapper_bounds = function_parameter_bounds(wrapper_signature)
    target_bounds = function_parameter_bounds(target_signature)
    if wrapper_bounds is None or target_bounds is None:
        return False
    wrapper_parameters = parameter_chunks("void _( " + wrapper_signature[wrapper_bounds[0] + 1 : wrapper_bounds[1]] + ")")
    target_parameters = parameter_chunks("void _( " + target_signature[target_bounds[0] + 1 : target_bounds[1]] + ")")
    if len(wrapper_parameters) != 1 or len(parameter_names("void _( " + wrapper_parameters[0] + ")")) != 1:
        return False
    wrapper_parameter_names = parameter_names("void _( " + wrapper_parameters[0] + ")")
    if wrapper_parameter_names != ["this"] or target_parameters not in ([], ["void"]):
        return False
    receiver_type = re.sub(r"\bthis\b", "", wrapper_parameters[0]).strip()
    receiver_type = re.sub(r"\s*\*\s*$", "", receiver_type).strip()

    wrapper_prefix = wrapper_signature[: wrapper_bounds[0]].strip()
    target_prefix = target_signature[: target_bounds[0]].strip()
    wrapper_name = re.search(r"([A-Za-z_]\w*)\s*$", wrapper_prefix)
    target_name = re.search(r"([A-Za-z_]\w*)\s*$", target_prefix)
    if wrapper_name is None or target_name is None:
        return False
    wrapper_return = wrapper_prefix[: wrapper_name.start()].strip()
    target_return = target_prefix[: target_name.start()].strip()
    wrapper_return = re.sub(r"\b(?:__cdecl|__thiscall|__fastcall|__vectorcall)\b", "", wrapper_return).strip()
    target_return = re.sub(r"\b(?:__cdecl|__thiscall|__fastcall|__vectorcall)\b", "", target_return).strip()
    canonical_wrapper_return = TYPE_ALIASES.get(wrapper_return.lower(), wrapper_return.lower())
    canonical_target_return = TYPE_ALIASES.get(target_return.lower(), target_return.lower())
    if canonical_wrapper_return != canonical_target_return:
        return False
    body = wrapper[wrapper_open + 1 : wrapper.rfind("}")]
    forwarded_call = re.fullmatch(
        r"\s*(?P<owner>(?:[A-Za-z_]\w*::)+)(?P<method>[A-Za-z_]\w*)"
        r"\s*\(\s*this\s*\)\s*;\s*return\s*;\s*",
        body,
    )
    if forwarded_call is None:
        return False
    owner = forwarded_call.group("owner").removesuffix("::")
    if owner != receiver_type or forwarded_call.group("method") != target_name.group(1):
        return False
    return True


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
    generated_forwarder = generated_forwarding_chain_reaches(generated_path, target_address, source_root)
    member_method_forwarder = False
    if not generated_forwarder:
        member_method_forwarder = generated_member_method_forwarder_matches_target(
            generated_path, target_address, source_root
        )
        if not member_method_forwarder:
            return None
    generated_target = direct_forwarding_target_address(generated_source)
    if generated_target is None:
        if not member_method_forwarder:
            return None
        generated_target = target_address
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


def report_called_local_addresses(report_text: str) -> set[str] | None:
    """Read the bounded local-call list that Ghidra recorded for one function report."""
    start = report_text.find("### Functions called")
    if start < 0:
        return None
    start = report_text.find("\n", start)
    if start < 0:
        return set()
    end = re.search(r"(?m)^### ", report_text[start + 1 :])
    section = report_text[start + 1 : start + 1 + end.start()] if end else report_text[start + 1 :]
    return {
        address.upper().lstrip("0")
        for address in re.findall(r"\[(?:thunk_)?FUN_([0-9A-Fa-f]{8,16})\.md\]", section)
    }


def function_body_tokens(source: str) -> list[str]:
    """Return canonical C tokens starting at the function body's opening brace."""
    tokens = canonicalize(source)
    try:
        return tokens[tokens.index("{") :]
    except ValueError:
        return []


def direct_branch_target_addresses(report_text: str, *, max_targets: int = 4) -> list[str] | None:
    """Read a bounded set of direct immediate branch targets from one Ghidra low-P-Code listing."""
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    targets = list(
        dict.fromkeys(
            address.upper().lstrip("0")
            for address in re.findall(
                r"(?mi)^### `0x[0-9A-Fa-f]+` `J[A-Za-z0-9]* 0x([0-9A-Fa-f]+)`\s*$",
                low_pcode.group(1),
            )
        )
    )
    return targets if len(targets) <= max_targets else None


def report_entry_direct_jmp_target_address(report_text: str) -> str | None:
    """Return only a direct JMP target shown at the exact Ghidra function entry."""
    entry_match = re.search(r"(?mi)^- \*\*Entry address:\*\* `0x([0-9A-Fa-f]+)`\s*$", report_text)
    if entry_match is None:
        entry_match = re.search(r"(?mi)^# Function `[^`]+` at `0x([0-9A-Fa-f]+)`\s*$", report_text)
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if entry_match is None or low_pcode is None:
        return None
    entry = entry_match.group(1).upper().lstrip("0") or "0"
    for instruction_address, target_address in re.findall(
        r"(?mi)^### `0x([0-9A-Fa-f]+)` `JMP 0x([0-9A-Fa-f]+)`\s*$", low_pcode.group(1)
    ):
        if (instruction_address.upper().lstrip("0") or "0") == entry:
            return target_address.upper().lstrip("0") or "0"
    return None


def bounded_direct_jmp_chain_reaches(
    start_address: str,
    target_address: str,
    reports_root: Path,
    *,
    max_hops: int = 4,
    max_file_bytes: int = 64 * 1024,
) -> bool:
    """Verify a short direct-JMP chain using only small, complete function reports."""
    current = start_address.upper().lstrip("0")
    target = target_address.upper().lstrip("0")
    if current == target:
        return True
    visited = {current}
    for _ in range(max_hops):
        path = reports_root / f"FUN_{current}.md"
        try:
            if path.stat().st_size > max_file_bytes:
                return False
            text = path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            return False
        next_address = direct_single_jmp_target_address(text)
        if next_address is None:
            return False
        next_address = next_address.upper().lstrip("0")
        if next_address == target:
            return True
        if next_address in visited:
            return False
        visited.add(next_address)
        current = next_address
    return False


def report_proves_direct_tail_transfer_to(
    report_text: str,
    target_address: str,
    reports_root: Path,
) -> bool:
    """Require a caller branch to reach the generated fallback through bounded direct-JMP function edges."""
    branch_targets = direct_branch_target_addresses(report_text)
    return branch_targets is not None and any(
        bounded_direct_jmp_chain_reaches(branch_target, target_address, reports_root)
        for branch_target in branch_targets
    )


def generated_fallback_call_is_terminal(source: str, target_address: str) -> bool:
    """Accept only one address fallback immediately followed by return at the end of the function."""
    function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
    if not function:
        return False
    address = target_address.upper().lstrip("0")
    calls = list(
        re.finditer(
            rf"(?i)(?<![A-Za-z0-9_])func_0x0*{re.escape(address)}\s*\(\s*\)\s*;",
            function,
        )
    )
    if len(calls) != 1:
        return False
    return re.fullmatch(r"\s*return\s*;\s*}\s*", function[calls[0].end() :]) is not None


def verified_generated_tail_wrapper_expansion(
    report_text: str,
    generated_source: str,
    source_root: Path,
    reports_root: Path,
    *,
    minimum_similarity: float = 90.0,
    max_file_bytes: int = 256 * 1024,
    max_body_tokens: int = 2_000,
) -> tuple[str, str, float, float] | None:
    """Use a callee body for precise comparison only when both artifacts prove the same tail-jump behavior.

    Ghidra sometimes emits a direct JMP target's body in the caller while generated C++ keeps an exact ABI-forwarding
    wrapper. This comparison-only expansion requires the JMP at the oracle entry, an argument-preserving generated
    wrapper to that same address, matching generated caller/callee signatures, a strong callee self-comparison, and a
    strong caller-oracle-to-callee-body comparison. The generated artifacts are never changed.
    """
    if len(generated_source.encode("utf-8", errors="replace")) > max_file_bytes:
        return None
    generated_function = extract_first_function(strip_preprocessor_lines(strip_comments(generated_source)))
    if not generated_function or "{" not in generated_function:
        return None
    target_address = direct_forwarding_target_address(generated_function)
    entry_target = report_entry_direct_jmp_target_address(report_text)
    if target_address is None or entry_target != target_address:
        return None

    caller_oracle = extract_ghidra_function(report_text)
    if caller_oracle is None:
        return None
    caller_oracle_tokens = normalized_report_function_tokens(caller_oracle)
    if not caller_oracle_tokens or len(caller_oracle_tokens) > max_body_tokens:
        return None

    target_generated_path = source_path(source_root, target_address)
    target_report_path = reports_root / f"FUN_{target_address}.md"
    try:
        if target_generated_path.stat().st_size > max_file_bytes or target_report_path.stat().st_size > max_file_bytes:
            return None
        target_generated_source = target_generated_path.read_text(encoding="utf-8", errors="replace")
        target_report = target_report_path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None

    target_entry = re.search(r"(?mi)^# Function `[^`]+` at `0x([0-9A-Fa-f]+)`\s*$", target_report)
    target_oracle = extract_ghidra_function(target_report)
    target_function = extract_first_function(strip_preprocessor_lines(strip_comments(target_generated_source)))
    if (
        target_entry is None
        or (target_entry.group(1).upper().lstrip("0") or "0") != target_address
        or target_oracle is None
        or not ghidra_report_is_scoreable(ghidra_report_status(target_report))
        or not target_function
        or "{" not in target_function
    ):
        return None
    target_symbol = re.compile(rf"(?i)\b(?:thunk_)?FUN_0*{re.escape(target_address)}\s*\(")
    if target_symbol.search(target_function.split("{", 1)[0]) is None:
        return None

    caller_signature = generated_function.split("{", 1)[0]
    target_signature = target_function.split("{", 1)[0]
    caller_oracle_signature = extract_first_function(strip_preprocessor_lines(strip_comments(caller_oracle))).split(
        "{", 1
    )[0]
    if (
        _canonical_function_return_type(generated_function) != _canonical_function_return_type(target_function)
        or _canonical_function_return_type(caller_oracle) != _canonical_function_return_type(target_function)
        or function_parameter_type_tokens(caller_signature) is None
        or function_parameter_type_tokens(target_signature) is None
        or not wrapper_parameter_types_compatible(
            function_parameter_type_tokens(caller_signature) or (),
            function_parameter_type_tokens(target_signature) or (),
        )
    ):
        return None

    target_oracle_tokens = normalized_report_function_tokens(target_oracle)
    target_generated_tokens = canonicalize(target_function)
    if (
        not target_oracle_tokens
        or len(target_oracle_tokens) > max_body_tokens
        or len(target_generated_tokens) > max_body_tokens
    ):
        return None
    target_self_similarity = similarity(target_oracle_tokens, target_generated_tokens, precise=True)[0]
    caller_body_similarity = similarity(caller_oracle_tokens, target_generated_tokens, precise=True)[0]
    if target_self_similarity < minimum_similarity or caller_body_similarity < minimum_similarity:
        return None
    return target_function, target_address, target_self_similarity, caller_body_similarity


def verified_outlined_helper_expansion(
    report_text: str,
    generated_source: str,
    source_root: Path,
    reports_root: Path,
    *,
    max_targets: int = 2,
    max_file_bytes: int = 256 * 1024,
    max_body_tokens: int = 2_000,
) -> tuple[str, list[str]]:
    """Inline a verified no-argument helper only when Ghidra shows the same body inside its caller.

    This handles compiler continuation blocks that the project model materializes as local functions while Ghidra
    emits their instructions directly in the caller. The exact helper must be absent from Ghidra's caller-call list,
    use a shared frame register, match its own Ghidra report, and have at least 85% of its oracle body tokens present
    in the caller's oracle body. The caller is changed only for comparison; generated source files are untouched.
    """
    if max_targets <= 0:
        return generated_source, []
    caller_oracle = extract_ghidra_function(report_text)
    called_local = report_called_local_addresses(report_text)
    if caller_oracle is None or called_local is None:
        return generated_source, []
    caller_address = re.search(r"(?i)^# Function `[^`]+` at `0x([0-9a-f]+)`", report_text)
    caller_address_value = caller_address.group(1).upper().lstrip("0") if caller_address else None
    caller_body_tokens = function_body_tokens(caller_oracle)
    if not caller_body_tokens or len(caller_body_tokens) > max_body_tokens:
        return generated_source, []

    call_pattern = re.compile(r"(?i)(?<![A-Za-z0-9_])func_0x([0-9a-f]{8,16})\s*\(\s*\)\s*;")
    candidates: list[tuple[re.Match[str], str, str]] = []
    seen: set[str] = set()
    for match in call_pattern.finditer(generated_source):
        address = match.group(1).upper().lstrip("0")
        if not address or address == caller_address_value or address in called_local or address in seen:
            continue
        # If Ghidra itself emits a call to this address, its body is not an inline-only continuation.
        if re.search(rf"(?i)(?<![A-Za-z0-9_])(?:FUN_|func_0x0*){re.escape(address)}\s*\(", caller_oracle):
            continue
        seen.add(address)
        candidates.append((match, address, match.group(0)))
        if len(candidates) >= max_targets:
            break

    expanded = generated_source
    expanded_targets: list[str] = []
    for match, address, call_text in reversed(candidates):
        helper_source_path = source_path(source_root, address)
        helper_report_path = reports_root / f"FUN_{address}.md"
        if not helper_source_path.is_file() or not helper_report_path.is_file():
            continue
        try:
            if helper_source_path.stat().st_size > max_file_bytes or helper_report_path.stat().st_size > max_file_bytes:
                continue
            helper_generated_text = helper_source_path.read_text(encoding="utf-8", errors="replace")
            helper_report_text = helper_report_path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        helper_oracle = extract_ghidra_function(helper_report_text)
        if helper_oracle is None or not ghidra_report_is_scoreable(ghidra_report_status(helper_report_text)):
            continue
        helper_function = extract_first_function(strip_comments(strip_preprocessor_lines(helper_generated_text)))
        opening = helper_function.find("{")
        if opening < 0:
            continue
        helper_signature = helper_function[:opening]
        if not re.search(r"(?is)\b(?:void|void_t)\s+[A-Za-z_]\w*\s*\(\s*(?:void)?\s*\)\s*$", helper_signature):
            continue
        shares_unmodified_frame = re.search(r"\bunaff_(?:RBP|RSP)\b", helper_function) is not None
        if not shares_unmodified_frame and not (
            generated_fallback_call_is_terminal(generated_source, address)
            and report_proves_direct_tail_transfer_to(report_text, address, reports_root)
        ):
            continue

        helper_oracle_tokens = normalized_report_function_tokens(helper_oracle)
        helper_generated_tokens = canonicalize(helper_function)
        if similarity(helper_oracle_tokens, helper_generated_tokens, precise=True)[0] < 90.0:
            continue
        helper_body_tokens = function_body_tokens(helper_oracle)
        if not helper_body_tokens or len(helper_body_tokens) < 32 or len(helper_body_tokens) > max_body_tokens:
            continue
        matched_tokens = sum(
            block.size
            for block in difflib.SequenceMatcher(
                None, caller_body_tokens, helper_body_tokens, autojunk=False
            ).get_matching_blocks()
        )
        if matched_tokens / len(helper_body_tokens) < 0.85:
            continue

        expanded = expanded[: match.start()] + helper_function[opening:] + expanded[match.end() :]
        expanded_targets.append(address)

    return expanded, expanded_targets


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


@dataclass(frozen=True)
class _CopyAddress:
    terms: tuple[tuple[str, int], ...]
    offset: int = 0
    byte_arithmetic: bool = False


@dataclass(frozen=True)
class _CopyMemory:
    address: _CopyAddress
    width: int


@dataclass(frozen=True)
class _CopyLoadedValue:
    identifier: int
    memory: _CopyMemory


def normalize_verified_contiguous_pointer_copy_pair(
    ghidra_source: str, generated_source: str, report_text: str
) -> tuple[str, str] | None:
    """Compare bounded straight-line/static-loop copies by the exact bytes copied.

    The subset intentionally rejects calls, computed values, dynamic loop bounds, non-copy stores, gaps,
    duplicate destinations, and ranges above 1 KiB. It supports scalarized Ghidra copies and generated vector
    copies, including statically bounded do/while loops, and checks overlapping-buffer execution schedules.
    Its narrow Low-P-code gate keeps the proof available to fast scans without parsing ordinary functions.
    """
    if "do" not in ghidra_source or "do" not in generated_source:
        return None
    low_pcode = re.search(r"(?ms)^## Low p-code\s*\n(.*?)(?=^##\s|\Z)", report_text)
    if low_pcode is None:
        return None
    instruction_count = re.search(
        r"(?m)^- \*\*Original instructions:\*\* `(\d+)`\s*$", low_pcode.group(1)
    )
    instruction_headings = re.findall(
        r"(?m)^### `0x[0-9A-Fa-f]+` `([^`]+)`\s*$", low_pcode.group(1)
    )
    if (
        instruction_count is None
        or int(instruction_count.group(1)) != len(instruction_headings)
        or not any(instruction.upper().startswith("MOVAPS") for instruction in instruction_headings)
        or not any(re.match(r"J(?:NZ|NE)\b", instruction, re.IGNORECASE) for instruction in instruction_headings)
        or any(re.match(r"CALL\b", instruction, re.IGNORECASE) for instruction in instruction_headings)
    ):
        return None

    def integer(text: str) -> int:
        return int(text, 16) if text.lower().startswith("0x") else int(text, 10)

    def memory_width(type_name: str) -> int | None:
        widths = {
            "undefined1": 1, "int1": 1, "uint1": 1, "byte": 1, "char": 1, "uchar": 1,
            "undefined2": 2, "int2": 2, "uint2": 2, "short": 2, "ushort": 2,
            "undefined4": 4, "int4": 4, "uint4": 4, "int": 4, "uint": 4, "float": 4,
            "undefined8": 8, "int8": 8, "uint8": 8, "longlong": 8, "ulonglong": 8,
            "int64_t": 8, "uint64_t": 8, "double": 8,
        }
        return widths.get(type_name.lower())

    def clean_function(source: str) -> tuple[str, str, str, list[str], dict[str, int]] | None:
        function = extract_first_function(strip_preprocessor_lines(strip_comments(source)))
        opening = function.find("{")
        closing = function.rfind("}")
        if opening < 0 or closing <= opening:
            return None
        signature = function[:opening].strip()
        parameters = parameter_chunks(signature)
        names = parameter_names(signature)
        if len(parameters) != 2 or len(names) != 2:
            return None

        def element_width(declaration: str) -> int | None:
            array_pointer = re.fullmatch(
                r"\s*(?P<base>[A-Za-z_]\w*)\s*\(\s*\*\s*[A-Za-z_]\w*\s*\)\s*"
                r"\[\s*(?P<count>[0-9]+)\s*\]\s*",
                declaration,
            )
            if array_pointer is not None:
                width = memory_width(array_pointer.group("base"))
                return width * int(array_pointer.group("count")) if width is not None else None
            return scalar_pointer_element_width(declaration)

        pointer_strides: dict[str, int] = {}
        parameter_indices: dict[str, str] = {}
        for index, (declaration, name) in enumerate(zip(parameters, names)):
            stride = element_width(declaration)
            if stride not in {1, 2, 4, 8, 16}:
                return None
            pointer_strides[name] = stride
            parameter_indices[name] = f"ARG{index}"

        body = function[opening + 1 : closing]
        for match in re.finditer(
            r"(?m)^\s*undefined1\s*\(\s*\*\s*(?P<name>[A-Za-z_]\w*)\s*\)\s*"
            r"\[\s*(?P<count>[0-9]+)\s*\]\s*;",
            body,
        ):
            pointer_strides[match.group("name")] = int(match.group("count"))
        for match in re.finditer(
            r"(?m)^\s*(?P<type>undefined[1248]|int[1248]|uint[1248]|longlong|ulonglong|"
            r"int64_t|uint64_t|float|double)\s*\*\s*(?P<name>[A-Za-z_]\w*)\s*;",
            body,
        ):
            width = memory_width(match.group("type"))
            if width is not None:
                pointer_strides[match.group("name")] = width

        body = function[opening + 1 : closing]
        return function, signature, body, names, pointer_strides

    def split_nodes(body: str) -> list[tuple[str, Any, Any]] | None:
        nodes: list[tuple[str, Any, Any]] = []
        index = 0
        while index < len(body):
            while index < len(body) and body[index].isspace():
                index += 1
            if index >= len(body):
                break
            loop = re.match(r"do\s*\{", body[index:])
            if loop is not None:
                open_brace = index + loop.end() - 1
                depth = 1
                cursor = open_brace + 1
                while cursor < len(body) and depth:
                    depth += body[cursor] == "{"
                    depth -= body[cursor] == "}"
                    cursor += 1
                if depth:
                    return None
                nested = split_nodes(body[open_brace + 1 : cursor - 1])
                if nested is None:
                    return None
                tail = re.match(r"\s*while\s*\(", body[cursor:])
                if tail is None:
                    return None
                condition_start = cursor + tail.end()
                condition_depth = 1
                condition_end = condition_start
                while condition_end < len(body) and condition_depth:
                    condition_depth += body[condition_end] == "("
                    condition_depth -= body[condition_end] == ")"
                    condition_end += 1
                if condition_depth:
                    return None
                condition = body[condition_start : condition_end - 1].strip()
                terminator = re.match(r"\s*;", body[condition_end:])
                if terminator is None:
                    return None
                index = condition_end + terminator.end()
                nodes.append(("loop", nested, condition))
                continue
            depth = 0
            cursor = index
            while cursor < len(body):
                character = body[cursor]
                if character == "(":
                    depth += 1
                elif character == ")":
                    depth -= 1
                    if depth < 0:
                        return None
                elif character == "{" or character == "}":
                    return None
                elif character == ";" and depth == 0:
                    break
                cursor += 1
            if cursor >= len(body) or depth != 0:
                return None
            statement = body[index:cursor].strip()
            if statement:
                nodes.append(("statement", statement, None))
            index = cursor + 1
        return nodes

    def strip_outer_parentheses(expression: str) -> str:
        expression = expression.strip()
        while expression.startswith("(") and expression.endswith(")"):
            depth = 0
            encloses_all = True
            for position, character in enumerate(expression):
                depth += character == "("
                depth -= character == ")"
                if depth == 0 and position != len(expression) - 1:
                    encloses_all = False
                    break
            if not encloses_all:
                break
            expression = expression[1:-1].strip()
        return expression

    def split_assignment(statement: str) -> tuple[str, str] | None:
        depth = 0
        for position, character in enumerate(statement):
            if character == "(":
                depth += 1
            elif character == ")":
                depth -= 1
            elif character == "=" and depth == 0:
                previous = statement[position - 1] if position else ""
                following = statement[position + 1] if position + 1 < len(statement) else ""
                if previous not in "!<>=" and following != "=":
                    return statement[:position].strip(), statement[position + 1 :].strip()
        return None

    report_name = re.search(r"(?m)^# Function `([^`]+)` at `0x[0-9A-Fa-f]+`\s*$", report_text)
    if report_name is None:
        return None
    expected_name = report_name.group(1).rsplit("::", 1)[-1]

    def run_function(source: str) -> int | None:
        parsed = clean_function(source)
        if parsed is None:
            return None
        function, signature, body, names, pointer_strides = parsed
        normalized_function = function
        if re.search(rf"(?<![A-Za-z0-9_]){re.escape(expected_name)}\s*\(", signature) is None:
            return None
        nodes = split_nodes(body)
        if nodes is None or not nodes:
            return None

        parameter_indices = {name: f"ARG{index}" for index, name in enumerate(names)}
        env: dict[str, Any] = {
            name: _CopyAddress(((parameter_indices[name], 1),)) for name in names
        }
        next_load_id = 0
        loaded_use_counts: Counter[int] = Counter()
        copy_operations: list[tuple[_CopyAddress, _CopyAddress, int]] = []
        memory_events: list[tuple[str, int, _CopyAddress, int]] = []
        returned: _CopyAddress | None = None
        step_limit = 4096

        def normalize_address(terms: dict[str, int], offset: int, byte_arithmetic: bool) -> _CopyAddress:
            return _CopyAddress(tuple(sorted((base, coefficient) for base, coefficient in terms.items() if coefficient)), offset, byte_arithmetic)

        def prepare_expression(expression: str) -> str:
            expression = re.sub(
                r"\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]\s*\)", "", expression
            )
            expression = re.sub(
                r"\(\s*(?:undefined[1248]|int[1248]|uint[1248]|longlong|ulonglong|int64_t|uint64_t)\s*\*\s*\)",
                "",
                expression,
            )
            expression = re.sub(
                r"\(\s*(?:longlong|int8|signed_64|int64_t|uint64_t)\s*\)\s*([A-Za-z_]\w*)",
                r"BYTEPTR(\1)",
                expression,
            )
            return expression.strip()

        def eval_expression(expression: str) -> Any:
            prepared = prepare_expression(strip_outer_parentheses(expression))
            try:
                node = ast.parse(prepared, mode="eval").body
            except (SyntaxError, ValueError):
                return None

            def evaluate(item: ast.AST) -> Any:
                if isinstance(item, ast.Constant) and isinstance(item.value, int):
                    return item.value
                if isinstance(item, ast.Name):
                    return env.get(item.id)
                if isinstance(item, ast.Call) and isinstance(item.func, ast.Name) and item.func.id == "BYTEPTR" and len(item.args) == 1:
                    value = evaluate(item.args[0])
                    return _CopyAddress(value.terms, value.offset, True) if isinstance(value, _CopyAddress) else None
                if isinstance(item, ast.UnaryOp) and isinstance(item.op, (ast.USub, ast.UAdd)):
                    value = evaluate(item.operand)
                    if isinstance(value, int):
                        return -value if isinstance(item.op, ast.USub) else value
                    return None
                if isinstance(item, ast.BinOp) and isinstance(item.op, (ast.Add, ast.Sub)):
                    left = evaluate(item.left)
                    right = evaluate(item.right)
                    subtract = isinstance(item.op, ast.Sub)
                    if isinstance(left, int) and isinstance(right, int):
                        return left - right if subtract else left + right
                    if isinstance(left, _CopyAddress) and isinstance(right, int):
                        scale = 1 if left.byte_arithmetic else (
                            pointer_strides.get(item.left.id, 1) if isinstance(item.left, ast.Name) else 1
                        )
                        amount = right * scale
                        return _CopyAddress(left.terms, left.offset - amount if subtract else left.offset + amount, left.byte_arithmetic)
                    if not subtract and isinstance(left, int) and isinstance(right, _CopyAddress):
                        scale = 1 if right.byte_arithmetic else (
                            pointer_strides.get(item.right.id, 1) if isinstance(item.right, ast.Name) else 1
                        )
                        return _CopyAddress(right.terms, right.offset + left * scale, right.byte_arithmetic)
                    if isinstance(left, _CopyAddress) and isinstance(right, _CopyAddress):
                        terms = dict(left.terms)
                        sign = -1 if subtract else 1
                        for base, coefficient in right.terms:
                            terms[base] = terms.get(base, 0) + sign * coefficient
                        return normalize_address(terms, left.offset + sign * right.offset, True)
                    return None
                return None

            return evaluate(node)

        def memory_location(expression: str) -> _CopyMemory | None:
            expression = strip_outer_parentheses(expression)
            vector_cast = re.fullmatch(
                r"\*\s*\(\s*undefined1\s*\(\s*\*\s*\)\s*\[\s*(?P<count>[0-9]+)\s*\]\s*\)\s*"
                r"(?P<address>.+)",
                expression,
                re.DOTALL,
            )
            if vector_cast is not None:
                width = int(vector_cast.group("count"))
                address = eval_expression(vector_cast.group("address"))
                return _CopyMemory(address, width) if isinstance(address, _CopyAddress) else None
            scalar_cast = re.fullmatch(
                r"\*\s*\(\s*(?P<type>[A-Za-z_]\w*)\s*\*\s*\)\s*(?P<address>.+)",
                expression,
                re.DOTALL,
            )
            if scalar_cast is not None:
                width = memory_width(scalar_cast.group("type"))
                address = eval_expression(scalar_cast.group("address"))
                return _CopyMemory(address, width) if width is not None and isinstance(address, _CopyAddress) else None
            indexed = re.fullmatch(
                r"(?P<base>[A-Za-z_]\w*)\s*\[\s*(?P<index>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\]"
                r"(?:\s*\[\s*(?P<lane>0[xX][0-9A-Fa-f]+|[0-9]+)\s*\])?",
                expression,
            )
            if indexed is not None:
                base = indexed.group("base")
                address = env.get(base)
                stride = pointer_strides.get(base)
                if not isinstance(address, _CopyAddress) or stride is None:
                    return None
                offset = integer(indexed.group("index")) * stride
                lane = indexed.group("lane")
                width = stride
                if lane is not None:
                    if stride != 16:
                        return None
                    offset += integer(lane)
                    width = 1
                return _CopyMemory(_CopyAddress(address.terms, address.offset + offset, address.byte_arithmetic), width)
            direct = re.fullmatch(r"\*\s*(?P<base>[A-Za-z_]\w*)", expression)
            if direct is not None:
                base = direct.group("base")
                address = env.get(base)
                width = pointer_strides.get(base)
                return _CopyMemory(address, width) if isinstance(address, _CopyAddress) and width is not None else None
            return None

        def read_value(expression: str) -> Any:
            nonlocal next_load_id
            location = memory_location(expression)
            if location is None:
                return eval_expression(expression)
            loaded = _CopyLoadedValue(next_load_id, location)
            next_load_id += 1
            memory_events.append(("read", loaded.identifier, location.address, location.width))
            return loaded

        def store_copy(destination: _CopyMemory, value: Any) -> bool:
            if not isinstance(value, _CopyLoadedValue) or value.memory.width != destination.width:
                return False
            copy_operations.append((destination.address, value.memory.address, destination.width))
            loaded_use_counts[value.identifier] += 1
            memory_events.append(("write", value.identifier, destination.address, destination.width))
            return True

        def execute(statement_nodes: list[tuple[str, Any, Any]], *, in_loop: bool = False) -> bool:
            nonlocal returned
            for position, (kind, value, condition) in enumerate(statement_nodes):
                if kind == "loop":
                    iterations = 0
                    while True:
                        iterations += 1
                        if iterations > step_limit or not execute(value, in_loop=True):
                            return False
                        if not evaluate_condition(condition):
                            break
                    continue
                statement = value
                if re.fullmatch(
                    r"undefined1\s*\(\s*\*\s*[A-Za-z_]\w*\s*\)\s*\[\s*[0-9]+\s*\]",
                    statement,
                ) or re.fullmatch(
                    r"(?:undefined[1248]|int[1248]|uint[1248]|longlong|ulonglong|int64_t|uint64_t|"
                    r"float|double|int|uint|short|ushort|char|byte)\s+\*?\s*[A-Za-z_]\w*",
                    statement,
                ):
                    continue
                if statement.startswith("return"):
                    if in_loop or position != len(statement_nodes) - 1 or returned is not None:
                        return False
                    expression = statement[len("return") :].strip()
                    if not expression:
                        return False
                    result = eval_expression(expression)
                    if not isinstance(result, _CopyAddress):
                        return False
                    returned = result
                    continue
                assignment = split_assignment(statement)
                if assignment is None:
                    return False
                lhs, rhs = assignment
                destination = memory_location(lhs)
                value = read_value(rhs)
                if destination is not None:
                    if not store_copy(destination, value):
                        return False
                    continue
                if re.fullmatch(r"[A-Za-z_]\w*", lhs) is None:
                    return False
                env[lhs] = value
            return True

        def evaluate_condition(condition: str) -> bool:
            match = re.fullmatch(r"\s*([A-Za-z_]\w*)\s*(!=|==)\s*(0[xX][0-9A-Fa-f]+|[0-9]+)\s*", condition)
            if match is None:
                return False
            value = env.get(match.group(1))
            if not isinstance(value, int):
                return False
            expected = integer(match.group(3))
            return value != expected if match.group(2) == "!=" else value == expected

        if not execute(nodes) or returned is None:
            return None
        if returned.terms != (("ARG0", 1),) or returned.offset != 0:
            return None
        if any(uses != 1 for uses in loaded_use_counts.values()) or len(loaded_use_counts) != next_load_id:
            return None

        byte_map: dict[int, int] = {}
        for destination, source_address, width in copy_operations:
            if (
                destination.terms != (("ARG0", 1),)
                or source_address.terms != (("ARG1", 1),)
                or destination.offset < 0
                or destination.offset != source_address.offset
                or width <= 0
                or destination.offset + width > 0x400
            ):
                return None
            for lane in range(width):
                output_offset = destination.offset + lane
                if output_offset in byte_map:
                    return None
                byte_map[output_offset] = source_address.offset + lane
        if not byte_map:
            return None
        ordered_offsets = sorted(byte_map)
        if ordered_offsets != list(range(len(ordered_offsets))) or any(
            byte_map[offset] != offset for offset in ordered_offsets
        ):
            return None
        return len(ordered_offsets), memory_events

    oracle = run_function(ghidra_source)
    generated = run_function(generated_source)
    if oracle is None or generated is None or oracle[0] != generated[0]:
        return None
    size = oracle[0]
    name = expected_name
    if size > 0x400:
        return None

    def simulate(
        events: list[tuple[str, int, _CopyAddress, int]], source_delta: int
    ) -> tuple[tuple[int, Any], ...] | None:
        memory: dict[int, Any] = {}
        loaded: dict[int, tuple[Any, ...]] = {}
        written: set[int] = set()

        def physical_address(address: _CopyAddress) -> int | None:
            terms = dict(address.terms)
            if terms == {"ARG0": 1}:
                return address.offset
            if terms == {"ARG1": 1}:
                return source_delta + address.offset
            return None

        for operation, identifier, address, width in events:
            start = physical_address(address)
            if start is None or width <= 0:
                return None
            if operation == "read":
                loaded[identifier] = tuple(
                    memory.setdefault(start + lane, ("initial", start + lane)) for lane in range(width)
                )
                continue
            value = loaded.pop(identifier, None)
            if value is None or len(value) != width:
                return None
            for lane, byte in enumerate(value):
                memory[start + lane] = byte
                written.add(start + lane)
        if loaded:
            return None
        return tuple((address, memory[address]) for address in sorted(written))

    for source_delta in range(-size, size + 1):
        if simulate(oracle[1], source_delta) != simulate(generated[1], source_delta):
            return None
    canonical = f"void *{name}(void *destination, const void *source) {{\n    COPY_BYTES(destination, 0, source, 0, 0x{size:X});\n    return destination;\n}}"
    return canonical, canonical


def mask_c_literals(source: str) -> str:
    """Replace string and character literal contents with spaces while preserving source offsets."""
    characters = list(source)
    state: str | None = None
    escaped = False
    for index, char in enumerate(source):
        if state is not None:
            if char not in "\r\n":
                characters[index] = " "
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == state:
                state = None
        elif char in {'"', "'"}:
            state = char
            characters[index] = " "
    return "".join(characters)


def c_call_sites(source: str) -> dict[str, list[tuple[int, int, int]]]:
    """Return direct FUN_<address> call spans and argument counts from C source."""
    call_pattern = re.compile(r"\b(?P<name>FUN_[0-9A-Fa-f]{1,16})\s*\(", re.IGNORECASE)
    result: dict[str, list[tuple[int, int, int]]] = {}
    scan = mask_c_literals(source)
    for match in call_pattern.finditer(scan):
        open_index = scan.find("(", match.start(), match.end())
        stack = [")"]
        commas = 0
        close_index = None
        for index in range(open_index + 1, len(scan)):
            char = scan[index]
            if char == "(":
                stack.append(")")
            elif char == "[":
                stack.append("]")
            elif char == "{":
                stack.append("}")
            elif char in ")]}" and stack and char == stack[-1]:
                stack.pop()
                if not stack:
                    close_index = index
                    break
            elif char == "," and len(stack) == 1:
                commas += 1
        if close_index is None:
            continue
        arguments = scan[open_index + 1 : close_index].strip()
        argument_count = 0 if not arguments else commas + 1
        result.setdefault(match.group("name").upper(), []).append(
            (match.start("name"), close_index + 1, argument_count)
        )
    return result


def c_parameter_list_count(parameters: str) -> int | None:
    """Count a simple C parameter list; return None for variadic or malformed lists."""
    stripped = parameters.strip()
    if not stripped or stripped == "void":
        return 0
    chunks = parameter_chunks("void (" + parameters + ")")
    if not chunks or any(not chunk or "..." in chunk for chunk in chunks):
        return None
    return len(chunks)


@lru_cache(maxsize=4096)
def verified_local_callee_parameter_count(
    reports_root: str, source_root: str, canonical_name: str
) -> int | None:
    """Read both artifacts for one local target and require their declared arities to agree."""
    match = re.fullmatch(r"FUN_([0-9A-F]+)", canonical_name, re.IGNORECASE)
    if match is None:
        return None
    address = match.group(1).upper()
    function_name = f"FUN_{address}"
    report_path = Path(reports_root) / f"{function_name}.md"
    generated_header = Path(source_root) / "functions" / function_name / f"{function_name}.h"
    if not report_path.is_file() or not generated_header.is_file():
        return None
    try:
        report_text = report_path.read_text(encoding="utf-8", errors="replace")
        header_text = generated_header.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    oracle_source = extract_ghidra_function(report_text)
    if oracle_source is None:
        return None
    oracle_function = extract_first_function(strip_preprocessor_lines(strip_comments(oracle_source)))
    body_open = oracle_function.find("{")
    if body_open < 0:
        return None
    oracle_signature = oracle_function[:body_open]
    oracle_bounds = function_parameter_bounds(oracle_signature)
    if oracle_bounds is None:
        return None
    oracle_count = c_parameter_list_count(
        oracle_signature[oracle_bounds[0] + 1 : oracle_bounds[1]]
    )
    declaration = re.search(
        rf"\b{re.escape(function_name)}\s*\(", header_text, re.IGNORECASE
    )
    if declaration is None:
        return None
    open_index = header_text.find("(", declaration.start(), declaration.end())
    depth = 0
    close_index = None
    for index in range(open_index, len(header_text)):
        if header_text[index] == "(":
            depth += 1
        elif header_text[index] == ")":
            depth -= 1
            if depth == 0:
                close_index = index
                break
    if close_index is None:
        return None
    generated_count = c_parameter_list_count(header_text[open_index + 1 : close_index])
    return oracle_count if oracle_count is not None and oracle_count == generated_count else None


def normalize_verified_oracle_missing_call_arguments(
    ghidra_source: str,
    generated_source: str,
    report_path: Path,
    source_root: Path | None,
) -> tuple[str, str, dict[str, Any]] | None:
    """Discount call arguments omitted by Ghidra only when both callee artifacts prove their arity.

    The argument expressions remain explicitly marked as unrecovered in the comparison. This avoids claiming that
    the values match while preventing a stale call-site prototype from dominating the caller's score.
    """
    if source_root is None:
        return None
    oracle_empty_calls = {
        name.upper()
        for name in re.findall(
            r"\b(FUN_[0-9A-Fa-f]{1,16})\s*\(\s*\)", ghidra_source, re.IGNORECASE
        )
    }
    generated_call_names = {
        name.upper()
        for name in re.findall(r"\b(FUN_[0-9A-Fa-f]{1,16})\s*\(", generated_source, re.IGNORECASE)
    }
    if not oracle_empty_calls.intersection(generated_call_names):
        return None

    def clean_function(source: str) -> str:
        return extract_first_function(strip_preprocessor_lines(strip_comments(source)))

    ghidra = clean_function(ghidra_source)
    generated = clean_function(generated_source)
    ghidra_open = ghidra.find("{")
    generated_open = generated.find("{")
    if ghidra_open < 0 or generated_open < 0:
        return None
    ghidra_calls = c_call_sites(ghidra[ghidra_open + 1 : ghidra.rfind("}")])
    generated_calls = c_call_sites(generated[generated_open + 1 : generated.rfind("}")])
    verified: dict[str, int] = {}
    for name, oracle_sites in ghidra_calls.items():
        generated_sites = generated_calls.get(name, [])
        if not generated_sites or len(oracle_sites) != len(generated_sites):
            continue
        oracle_arities = {site[2] for site in oracle_sites}
        generated_arities = {site[2] for site in generated_sites}
        if oracle_arities != {0} or len(generated_arities) != 1:
            continue
        generated_arity = next(iter(generated_arities))
        if generated_arity <= 0:
            continue
        verified_arity = verified_local_callee_parameter_count(
            str(report_path.parent.resolve()), str(source_root.resolve()), name
        )
        if verified_arity == generated_arity:
            verified[name] = generated_arity
    if not verified:
        return None

    def replace_verified_calls(
        function: str, body_open: int, calls: dict[str, list[tuple[int, int, int]]]
    ) -> str:
        body_start = body_open + 1
        replacements: list[tuple[int, int, str]] = []
        for name, arity in verified.items():
            for start, end, _ in calls.get(name, []):
                replacements.append(
                    (body_start + start, body_start + end, f"{name}(ORACLE_ARGUMENTS_UNRECOVERED_{arity})")
                )
        for start, end, replacement in sorted(replacements, reverse=True):
            function = function[:start] + replacement + function[end:]
        return function

    normalized_ghidra = replace_verified_calls(ghidra, ghidra_open, ghidra_calls)
    normalized_generated = replace_verified_calls(generated, generated_open, generated_calls)
    evidence = {
        "kind": "verified_oracle_call_argument_omissions",
        "callees": sorted(verified),
        "call_sites": sum(len(ghidra_calls[name]) for name in verified),
        "unrecovered_argument_values": sum(
            len(ghidra_calls[name]) * arity for name, arity in verified.items()
        ),
    }
    return normalized_ghidra, normalized_generated, evidence


def load_pair(
    report_path: Path,
    generated_path: Path,
    report_text: str | None = None,
    source_root: Path | None = None,
    generated_source_text: str | None = None,
    *,
    precise: bool = False,
    fast_scan: bool = False,
    normalization_metadata: dict[str, Any] | None = None,
) -> tuple[list[str] | None, list[str] | None]:
    if report_text is None:
        report_text = report_path.read_text(encoding="utf-8", errors="replace")
    report = extract_ghidra_function(report_text)
    generated = (
        generated_source_text
        if generated_source_text is not None
        else generated_path.read_text(encoding="utf-8", errors="replace")
    )
    if fast_scan:
        # Bulk ranking uses only lexical cleanup and type aliases. Verified type/layout, thunk, and control-flow
        # normalization is reserved for selected candidates.
        if (
            report is not None
            and "return" in report
            and "&" in report
            and "return" in generated
            and "*" in generated
        ):
            generated_pointer_literal = re.search(
                r"\breturn\s*\(\s*(?:const\s+)?[A-Za-z_][\w:.$]*\s*\*\s*\)\s*"
                r"(?:0[xX][0-9A-Fa-f]+|[0-9]+)[uUlL]*\s*;",
                generated,
            )
            if generated_pointer_literal is not None and report_path.stat().st_size <= 64 * 1024:
                # These tiny LEA/RET functions often differ only because Ghidra names an RTTI global while
                # the generated C++ renders its verified address as a typed literal. The fast reader skips
                # Low-P-code for larger bodies, so reload only small, shape-matching reports.
                complete_report = report_path.read_text(encoding="utf-8", errors="replace")
                normalized_constant_return = normalize_verified_constant_address_return_pair(
                    complete_report, report, generated
                )
                if normalized_constant_return is not None:
                    if normalization_metadata is not None:
                        normalization_metadata.update({"kind": "verified_constant_address_return"})
                    return (
                        canonicalize_fast_scan(normalized_constant_return[0]),
                        canonicalize_fast_scan(normalized_constant_return[1]),
                    )
        return (
            canonicalize_fast_scan(report) if report is not None else None,
            canonicalize_fast_scan(generated),
        )
    if report is not None:
        if source_root is None and generated_path.parent.parent.name == "functions":
            source_root = generated_path.parent.parent.parent
        normalized_struct_pointer = normalize_verified_struct_pointer_accesses(
            report, generated, source_root
        )
        if normalized_struct_pointer is not None:
            report, generated = normalized_struct_pointer
            if normalization_metadata is not None:
                normalization_metadata.update({"kind": "verified_struct_pointer_accesses"})
        normalized_parameter_class_data = normalize_verified_parameter_class_data_accesses(
            report, generated, source_root
        )
        if normalized_parameter_class_data is not None:
            report, generated = normalized_parameter_class_data
            if normalization_metadata is not None:
                normalization_metadata.update({"kind": "verified_parameter_class_data_accesses"})
        if (
            source_root is not None
            and "._0_4_" in report
            and "._4_4_" in report
            and "MOV RAX,qword ptr [RCX" in report_text
        ):
            normalized_split_qword_return = normalize_verified_split_qword_field_return_pair(
                report_text, report, generated, source_root
            )
            if normalized_split_qword_return is not None:
                if normalization_metadata is not None:
                    normalization_metadata.update({"kind": "verified_split_qword_field_return"})
                return canonicalize(normalized_split_qword_return[0]), canonicalize(
                    normalized_split_qword_return[1]
                )
        if source_root is not None and "`JMP 0x" in report_text:
            normalized_direct_jmp_return = normalize_verified_direct_jmp_constant_return_pair(
                report_text, report, generated, report_path, source_root, report_path.parent
            )
            if normalized_direct_jmp_return is not None:
                if normalization_metadata is not None:
                    normalization_metadata.update(
                        {
                            "kind": "verified_direct_jmp_constant_return",
                            "target": f"0x{direct_single_jmp_target_address(report_text)}",
                        }
                    )
                return canonicalize(normalized_direct_jmp_return[0]), canonicalize(normalized_direct_jmp_return[1])
        normalized_vector_pointer_layout = normalize_verified_vector_pointer_stack_layout(
            report, generated, report_text
        )
        if normalized_vector_pointer_layout is not None:
            report, generated = normalized_vector_pointer_layout
        if source_root is not None and "MOVAPS" in report_text and "SUBPS" in report_text and "axStack_" in generated:
            normalized_this_vector_lanes = normalize_verified_this_vector_lane_stack_pair(
                report, generated, report_text, source_root
            )
            if normalized_this_vector_lanes is not None:
                report, generated = normalized_this_vector_lanes
        normalized_forwarded_vector_call = normalize_verified_forwarded_vector_pointer_call(
            report, generated, report_text, report_path
        )
        if normalized_forwarded_vector_call is not None:
            report, generated = normalized_forwarded_vector_call
        normalized_pointer_initializers = normalize_verified_global_pointer_initializers(
            report, generated, report_text
        )
        if normalized_pointer_initializers is not None:
            report, generated = normalized_pointer_initializers
        normalized_zero_fill = normalize_verified_contiguous_zero_fill_pair(report, generated)
        if normalized_zero_fill is not None:
            report, generated = normalized_zero_fill
        else:
            normalized_constant_address_return = normalize_verified_constant_address_return_pair(
                report_text, report, generated
            )
            if normalized_constant_address_return is not None:
                report, generated = normalized_constant_address_return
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
        if source_root is not None:
            normalized_local_thunk_calls = normalize_verified_local_thunk_call_aliases(
                report, generated, report_path, source_root
            )
            if normalized_local_thunk_calls is not None:
                report, generated = normalized_local_thunk_calls
            normalized_import_thunk_call = normalize_verified_import_thunk_call_pair(
                report, generated, report_text, report_path, source_root
            )
            if normalized_import_thunk_call is not None:
                report, generated = normalized_import_thunk_call
        normalized_virtual_calls = normalize_verified_virtual_call_slot_aliases(report, generated, report_text)
        if normalized_virtual_calls is not None:
            report, generated = normalized_virtual_calls
        normalized_global_vtable_calls = normalize_verified_global_vtable_call_aliases(
            report, generated, report_text, source_root
        )
        if normalized_global_vtable_calls is not None:
            report, generated = normalized_global_vtable_calls
        normalized_branch_vector_copy = normalize_verified_conditional_vector_copy_pair(
            report, generated, report_text
        )
        if normalized_branch_vector_copy is not None:
            report, generated = normalized_branch_vector_copy
        normalized_complementary_branches = normalize_complementary_terminal_call_branches(report, generated)
        if normalized_complementary_branches is not None:
            report, generated = normalized_complementary_branches
        for parameter, stride in infer_parameter_object_array_strides(report, generated).items():
            confirmed_offsets = parameter_object_array_field_offsets(report, parameter, stride) & (
                generated_parameter_pointer_offsets(generated, parameter)
            )
            report = normalize_parameter_object_array_accesses(report, parameter, stride, confirmed_offsets)
            generated = normalize_parameter_object_array_accesses(generated, parameter, stride, confirmed_offsets)
        if report is not None and "do" in report and "do" in generated and "MOVAPS" in report_text:
            normalized_copy_pair = normalize_verified_contiguous_pointer_copy_pair(report, generated, report_text)
            if normalized_copy_pair is not None:
                report, generated = normalized_copy_pair
    if report is not None:
        if (
            source_root is not None
            and "MOVAPS" in report_text
            and re.search(r"\bthis\s*->\s*[A-Za-z_]\w*_data\b", report)
            and re.search(r"undefined1\s*\(\s*\*\s*\)\s*\[\s*16\s*\]", generated)
        ):
            normalized_this_vector_zero_stores = normalize_verified_this_vector_zero_store_pair(
                report, generated, report_text, source_root
            )
            if normalized_this_vector_zero_stores is not None:
                report, generated = normalized_this_vector_zero_stores
            else:
                _, verified_this_class_member_offsets = verified_this_class_layout(source_root, report)
                normalized_this_vector_copies = normalize_verified_this_vector_copy_pair(
                    report, generated, report_text, verified_this_class_member_offsets
                )
                if normalized_this_vector_copies is not None:
                    report, generated = normalized_this_vector_copies
        normalized_typed_pointer_return = normalize_verified_typed_pointer_return(
            report, generated, report_text, generated_path, source_root
        )
        if normalized_typed_pointer_return is not None:
            report, generated = normalized_typed_pointer_return
        normalized_signed_branch = normalize_signed_zero_return_branch_pair(report, generated, report_text)
        if normalized_signed_branch is not None:
            report, generated = normalized_signed_branch
        normalized_typed_pointer_return = normalize_verified_typed_pointer_return(
            report, generated, report_text, generated_path, source_root
        )
        if normalized_typed_pointer_return is not None:
            report, generated = normalized_typed_pointer_return
        normalized_table_load = normalize_verified_global_table_load(report, generated, report_text)
        if normalized_table_load is not None:
            report, generated = normalized_table_load
        else:
            normalized_indexed_vector_copy = normalize_verified_indexed_global_vector_writes(
                report, generated, report_text
            )
            normalized_global_vector_copy = (
                None
                if normalized_indexed_vector_copy is not None
                else normalize_global_16byte_vector_writes(report, generated, report_text)
            )
            normalized_aggregate_copy = (
                None
                if normalized_indexed_vector_copy is not None or normalized_global_vector_copy is not None
                else normalize_16byte_aggregate_copy(report, generated)
            )
            if normalized_indexed_vector_copy is not None:
                report, generated = normalized_indexed_vector_copy
            elif normalized_global_vector_copy is not None:
                report, generated = normalized_global_vector_copy
            elif normalized_aggregate_copy is not None:
                report, generated = normalized_aggregate_copy
            else:
                normalized_local_class_pair = normalize_verified_local_class_pointer_accesses(
                    report, generated, source_root
                )
                if normalized_local_class_pair is not None:
                    report, generated = normalized_local_class_pair
                normalized_branch_vector_source = normalize_generated_branch_vector_stores(report, generated)
                if normalized_branch_vector_source != generated:
                    generated = normalized_branch_vector_source
                    report = strip_local_declaration_statements(report)
                    generated = strip_local_declaration_statements(generated)
                else:
                    normalized_stack_vector_copy = normalize_verified_vector_stack_copy_call_pair(
                        report, generated, report_text
                    )
                    if normalized_stack_vector_copy is not None:
                        report, generated = normalized_stack_vector_copy
                        report = strip_local_declaration_statements(report)
                        generated = strip_local_declaration_statements(generated)
                    else:
                        normalized_vector_source = normalize_generated_vector_lanes(
                            report, generated, report_text=report_text
                        )
                        if normalized_vector_source != generated:
                            normalized_stack_copies = normalize_verified_stack_memory_copy_pair(
                                report, normalized_vector_source
                            )
                            if normalized_stack_copies is not None:
                                report, generated = normalized_stack_copies
                            else:
                                generated = normalized_vector_source
                            report = strip_local_declaration_statements(report)
                            generated = strip_local_declaration_statements(generated)
                        elif normalized_local_class_pair is not None:
                            report = strip_local_declaration_statements(report)
                            generated = strip_local_declaration_statements(generated)
        normalized_global_arrays = normalize_verified_global_array_accesses(
            report, generated, report_text
        )
        if normalized_global_arrays is not None:
            report, generated = normalized_global_arrays
    if report is not None:
        normalized_function_pointer_arguments = normalize_verified_function_pointer_constants(
            report, generated, report_text
        )
        if normalized_function_pointer_arguments is not None:
            generated = normalized_function_pointer_arguments
        normalized_call_arguments = normalize_verified_oracle_missing_call_arguments(
            report, generated, report_path, source_root
        )
        if normalized_call_arguments is not None:
            report, generated, call_evidence = normalized_call_arguments
            if normalization_metadata is not None:
                normalization_metadata.setdefault("kind", call_evidence["kind"])
                normalization_metadata.setdefault("verified_additional_normalizations", []).append(
                    call_evidence
                )
    verified_member_field_offsets = None
    if report is not None and source_root is not None and re.search(
        r"\bthis\s*->\s*[A-Za-z_]\w*(?:<[^<>]+>)?_data\s*\)?\s*\.\s*(?:field|offset)_0x",
        report,
    ):
        verified_member_field_offsets = verified_this_member_field_offsets(source_root)
    verified_class_stride, verified_data_member_offsets = (
        verified_this_class_layout(source_root, report)
        if report is not None and source_root is not None
        else (None, {})
    )
    verified_class_member_offsets = (
        verified_this_root_member_offsets(source_root, report)
        if report is not None and source_root is not None
        else verified_data_member_offsets
    )
    if report is not None:
        verified_class_member_offsets = dict(verified_class_member_offsets)
        verified_class_member_offsets.update(
            verified_direct_this_field_offsets(report, generated, report_text, verified_class_stride)
        )
    array_stride = (
        verified_class_stride
        if verified_class_stride is not None
        else infer_this_array_stride(report, generated) if report is not None else None
    )
    return (
        canonicalize(report, array_stride, verified_member_field_offsets, verified_class_member_offsets)
        if report is not None
        else None,
        canonicalize(generated, array_stride, verified_member_field_offsets, verified_class_member_offsets),
    )


def compare_pair(
    report_path: Path,
    generated_path: Path,
    report_text: str,
    source_root: Path,
    reports_root: Path,
    *,
    precise: bool,
    normalization_metadata: dict[str, Any] | None = None,
) -> tuple[list[str] | None, list[str] | None, list[str], float | None]:
    """Compare one function and selectively account for Ghidra-inlined local continuation helpers."""
    generated_source = generated_path.read_text(encoding="utf-8", errors="replace")
    ghidra_tokens, generated_tokens = load_pair(
        report_path,
        generated_path,
        report_text=report_text,
        source_root=source_root,
        generated_source_text=generated_source,
        precise=precise,
        normalization_metadata=normalization_metadata,
    )
    if ghidra_tokens is None or not precise:
        return ghidra_tokens, generated_tokens, [], None

    raw_score = similarity(ghidra_tokens, generated_tokens or [], precise=True)[0]
    tail_expansion = verified_generated_tail_wrapper_expansion(
        report_text, generated_source, source_root, reports_root
    )
    if tail_expansion is not None:
        target_source, target_address, target_self_score, caller_body_score = tail_expansion
        expanded_ghidra_tokens, expanded_generated_tokens = load_pair(
            report_path,
            generated_path,
            report_text=report_text,
            source_root=source_root,
            generated_source_text=target_source,
            precise=True,
        )
        expanded_score = similarity(
            expanded_ghidra_tokens or [], expanded_generated_tokens or [], precise=True
        )[0]
        if expanded_score >= 90.0 and expanded_score > raw_score:
            if normalization_metadata is not None:
                normalization_metadata.clear()
                normalization_metadata.update(
                    {
                        "kind": "verified_generated_tail_wrapper_expansion",
                        "target": f"0x{target_address}",
                        "raw_similarity_percent": raw_score,
                        "target_self_similarity_percent": target_self_score,
                        "caller_body_similarity_percent": caller_body_score,
                    }
                )
            return expanded_ghidra_tokens, expanded_generated_tokens, [], raw_score

    expanded_source, expanded_targets = verified_outlined_helper_expansion(
        report_text, generated_source, source_root, reports_root
    )
    if not expanded_targets:
        return ghidra_tokens, generated_tokens, [], None
    expanded_ghidra_tokens, expanded_generated_tokens = load_pair(
        report_path,
        generated_path,
        report_text=report_text,
        source_root=source_root,
        generated_source_text=expanded_source,
        precise=True,
    )
    expanded_score = similarity(expanded_ghidra_tokens or [], expanded_generated_tokens or [], precise=True)[0]
    if expanded_score <= raw_score:
        return ghidra_tokens, generated_tokens, [], None
    return expanded_ghidra_tokens, expanded_generated_tokens, expanded_targets, raw_score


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
    parser.add_argument(
        "--fast-scan",
        action="store_true",
        help="Use only syntax/type-alias normalization during the bulk scan; reserve verified semantic normalizers for selected candidates",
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
    if args.precise and args.fast_scan:
        print("--fast-scan cannot be combined with --precise", file=sys.stderr)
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
        "oracle_inlined_helper_expanded": 0,
        "generated_tail_wrapper_expanded": 0,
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
                report_text = (
                    read_fast_scan_report(report_path)
                    if args.fast_scan
                    else report_path.read_text(encoding="utf-8", errors="replace")
                )
                report_status = ghidra_report_status(report_text)
                if not ghidra_report_is_scoreable(report_status):
                    totals[report_status] += 1
                    result.update({"status": report_status, "similarity_percent": None})
                else:
                    if report_status in GHIDRA_COMPARISON_WARNING_STATUSES:
                        # Keep the warning count for triage while still scoring the C output Ghidra did produce.
                        totals[report_status] += 1
                    if args.fast_scan:
                        comparison_source = generated_path
                        comparison_report_path, comparison_report_text = report_path, report_text
                    else:
                        comparison_source = expanded_thunk_comparison_source(
                            report_text, generated_path, source_root, reports_root
                        )
                        if comparison_source is None:
                            comparison_source = generated_path
                        elif comparison_source != generated_path:
                            result["comparison_source"] = relative(comparison_source, source_root)
                        comparison_report_path, comparison_report_text = comparison_report_for_expanded_source(
                            report_path, report_text, comparison_source, reports_root, source_root
                        )
                        if comparison_report_path != report_path:
                            result["comparison_report"] = relative(comparison_report_path, reports_root)
                    outlined_helper_targets: list[str] = []
                    raw_similarity_percent: float | None = None
                    verified_normalization: dict[str, Any] = {}
                    if args.precise:
                        (
                            ghidra_tokens,
                            generated_tokens,
                            outlined_helper_targets,
                            raw_similarity_percent,
                        ) = compare_pair(
                            comparison_report_path,
                            comparison_source,
                            comparison_report_text,
                            source_root,
                            reports_root,
                            precise=True,
                            normalization_metadata=verified_normalization,
                        )
                    else:
                        ghidra_tokens, generated_tokens = load_pair(
                            comparison_report_path,
                            comparison_source,
                            report_text=comparison_report_text,
                            source_root=source_root,
                            normalization_metadata=verified_normalization,
                            fast_scan=args.fast_scan,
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
                                "comparison_mode": (
                                    "precise_token_alignment"
                                    if args.precise
                                    else "fast_token_shingles_lightweight"
                                    if args.fast_scan
                                    else "fast_token_shingles"
                                ),
                                "similarity_percent": score,
                                "sequence_similarity_percent": sequence_score,
                                "logic_similarity_percent": logic_score,
                                "token_multiset_similarity_percent": token_multiset_score,
                                "named_local_sequence_similarity_percent": named_sequence_score,
                                "ghidra_token_count": len(ghidra_tokens),
                                "generated_token_count": len(generated_tokens or []),
                            }
                        )
                        if verified_normalization:
                            result["verified_semantic_normalizations"] = [verified_normalization]
                            if verified_normalization.get("kind") == "verified_generated_tail_wrapper_expansion":
                                totals["generated_tail_wrapper_expanded"] += 1
                        if outlined_helper_targets:
                            totals["oracle_inlined_helper_expanded"] += 1
                            result["semantic_normalization"] = {
                                "kind": "verified_oracle_inlined_helper",
                                "targets": [f"0x{target}" for target in outlined_helper_targets],
                                "raw_similarity_percent": raw_similarity_percent,
                            }
                        if report_status in GHIDRA_COMPARISON_WARNING_STATUSES:
                            result["ghidra_report_warning"] = report_status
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
            normalization = selected_result.get("semantic_normalization")
            if normalization:
                targets = ", ".join(normalization["targets"])
                print(
                    f"  verified Ghidra-inline helper normalization ({targets}); "
                    f"raw score {normalization['raw_similarity_percent']:.2f}%"
                )
            for diff in selected_result.get("diff", []):
                print(f"  {diff['kind']}: Ghidra [{diff['ghidra']}] | generated [{diff['generated']}]")

    print("\nLowest-scoring matched functions:")
    for score, address, comparison_source in sorted(top):
        if args.fast_scan:
            print(f"  FUN_{address}: {score:.2f}% (fast-scan candidate; rerun with --precise)")
            continue
        report_path = reports_root / f"FUN_{address}.md"
        if not report_path.is_file():
            # Reports may live in subdirectories when a caller supplies a nested layout.
            report_path = next((p for p in iter_report_paths(reports_root) if parse_address(p) == address), report_path)
        try:
            report_text = report_path.read_text(encoding="utf-8", errors="replace")
            comparison_report_path, comparison_report_text = comparison_report_for_expanded_source(
                report_path, report_text, comparison_source, reports_root, source_root
            )
            if args.precise:
                ghidra_tokens, generated_tokens, _, _ = compare_pair(
                    comparison_report_path,
                    comparison_source,
                    comparison_report_text,
                    source_root,
                    reports_root,
                    precise=True,
                )
            else:
                ghidra_tokens, generated_tokens = load_pair(
                    comparison_report_path,
                    comparison_source,
                    report_text=comparison_report_text,
                    source_root=source_root,
                )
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
