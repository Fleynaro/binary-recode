#!/usr/bin/env python3
"""Compare generated GTA V C++ functions with the matching Ghidra Markdown reports.

The scan is streaming: it opens at most one report/source pair at a time and retains only
fixed-size score buckets and the requested number of lowest-scoring function addresses.
"""

from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import sys
import time
from collections.abc import Iterator
from pathlib import Path
from typing import Any


DEFAULT_REPORTS_ROOT = Path(__file__).resolve().parent / "report" / "gta5"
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
    "byte": "raw_8",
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
}
TOKEN_RE = re.compile(
    r'''(?:u8|u|U|L|LL)?(?:"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')'''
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


def parameter_names(prefix: str) -> list[str]:
    """Find simple parameter declarator names so harmless naming differences do not dominate scores."""
    open_paren = prefix.rfind("(")
    close_paren = prefix.rfind(")")
    if open_paren < 0 or close_paren < open_paren:
        return []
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


def canonicalize(source: str) -> list[str]:
    source = strip_preprocessor_lines(strip_comments(source))
    source = extract_first_function(source)
    source = re.sub(r"\b(?:[A-Za-z_]\w*::)+(?=[A-Za-z_]\w*)", "", source)
    source = re.sub(r"\b(?:__ptr64|__unaligned|__restrict__?)\b", " ", source)

    brace = source.find("{")
    parameter_map = {name: f"ARG{index}" for index, name in enumerate(parameter_names(source[:brace]))}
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


def similarity(left: list[str], right: list[str]) -> tuple[float, float, float, float]:
    named_sequence = difflib.SequenceMatcher(None, left, right, autojunk=True).ratio() * 100.0
    sequence = difflib.SequenceMatcher(
        None, generic_local_tokens(left), generic_local_tokens(right), autojunk=True
    ).ratio() * 100.0
    left_logic = logic_tokens(left)
    right_logic = logic_tokens(right)
    logic = difflib.SequenceMatcher(None, left_logic, right_logic, autojunk=True).ratio() * 100.0
    return round(0.8 * sequence + 0.2 * logic, 2), round(sequence, 2), round(logic, 2), round(named_sequence, 2)


def text_diff(left: list[str], right: list[str], max_blocks: int = 4, context_tokens: int = 10) -> list[dict[str, str]]:
    matcher = difflib.SequenceMatcher(None, left, right, autojunk=True)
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


def load_pair(report_path: Path, generated_path: Path) -> tuple[list[str] | None, list[str] | None]:
    report_text = report_path.read_text(encoding="utf-8", errors="replace")
    report = extract_ghidra_function(report_text)
    generated = generated_path.read_text(encoding="utf-8", errors="replace")
    if report is not None:
        report = normalize_linked_local_thunk_aliases(report, report_text)
    return (canonicalize(report) if report is not None else None, canonicalize(generated))


def relative(path: Path, root: Path) -> str:
    try:
        return path.relative_to(root).as_posix()
    except ValueError:
        return path.as_posix()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reports-root", type=Path, default=DEFAULT_REPORTS_ROOT)
    parser.add_argument("--source-root", type=Path, required=True, help="Generated recode/ source root")
    parser.add_argument("--address", help="Compare one address, with or without 0x/FUN_ prefix")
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
    if args.address:
        requested_address = re.sub(r"^(?:0x|FUN_)", "", args.address.strip(), flags=re.IGNORECASE).upper()

    output = args.output_jsonl.open("w", encoding="utf-8", newline="\n") if args.output_jsonl else None
    totals = {"reports": 0, "matched": 0, "missing_source": 0, "missing_ghidra_code": 0}
    score_sum = 0.0
    score_histogram = [0] * 101
    top: list[tuple[float, str]] = []
    selected_result: dict[str, Any] | None = None
    started_at = time.perf_counter()
    try:
        report_paths = (
            [reports_root / f"FUN_{requested_address}.md"]
            if requested_address is not None and (reports_root / f"FUN_{requested_address}.md").is_file()
            else iter_report_paths(reports_root)
        )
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
            if not generated_path.is_file():
                totals["missing_source"] += 1
                result.update({"status": "missing_source", "similarity_percent": None})
            else:
                ghidra_tokens, generated_tokens = load_pair(report_path, generated_path)
                if ghidra_tokens is None:
                    totals["missing_ghidra_code"] += 1
                    result.update({"status": "missing_ghidra_code", "similarity_percent": None})
                else:
                    score, sequence_score, logic_score, named_sequence_score = similarity(ghidra_tokens, generated_tokens)
                    totals["matched"] += 1
                    score_sum += score
                    score_histogram[min(100, max(0, round(score)))] += 1
                    result.update(
                        {
                            "status": "compared",
                            "similarity_percent": score,
                            "sequence_similarity_percent": sequence_score,
                            "logic_similarity_percent": logic_score,
                            "named_local_sequence_similarity_percent": named_sequence_score,
                            "ghidra_token_count": len(ghidra_tokens),
                            "generated_token_count": len(generated_tokens),
                        }
                    )
                    if requested_address is not None:
                        result["diff"] = text_diff(
                            generic_local_tokens(ghidra_tokens),
                            generic_local_tokens(generated_tokens),
                            max_blocks=args.show_diff,
                        )
                        selected_result = result
                    if args.top:
                        entry = (score, address)
                        if len(top) < args.top:
                            top.append(entry)
                            top.sort(reverse=True)
                        elif score < top[-1][0]:
                            top[-1] = entry
                            top.sort(reverse=True)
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
        print(
            f"\nSelected function FUN_{requested_address}: "
            f"{selected_result['similarity_percent']}% weighted similarity "
            f"(structure {selected_result['sequence_similarity_percent']}%, "
            f"logic/operators {selected_result['logic_similarity_percent']}%, "
            f"local-name identity {selected_result['named_local_sequence_similarity_percent']}%)"
        )
        for diff in selected_result.get("diff", []):
            print(f"  {diff['kind']}: Ghidra [{diff['ghidra']}] | generated [{diff['generated']}]")

    print("\nLowest-scoring matched functions:")
    for score, address in sorted(top):
        report_path = reports_root / f"FUN_{address}.md"
        if not report_path.is_file():
            # Reports may live in subdirectories when a caller supplies a nested layout.
            report_path = next((p for p in iter_report_paths(reports_root) if parse_address(p) == address), report_path)
        generated_path = source_path(source_root, address)
        try:
            ghidra_tokens, generated_tokens = load_pair(report_path, generated_path)
        except OSError as error:
            print(f"  FUN_{address}: {score:.2f}% (could not reopen for diff: {error})")
            continue
        _, sequence_score, logic_score, named_sequence_score = similarity(ghidra_tokens or [], generated_tokens or [])
        print(f"  FUN_{address}: {score:.2f}% weighted "
              f"(structure {sequence_score:.2f}%, logic/operators {logic_score:.2f}%, "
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
