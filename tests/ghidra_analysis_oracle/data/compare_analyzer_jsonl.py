#!/usr/bin/env python3
"""Compare native and Ghidra analyzer JSONL traces at invocation and semantic-event boundaries."""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from itertools import zip_longest
from pathlib import Path
from typing import Any, Iterator, TextIO


IGNORED_FIELDS = {
    "run_id",
    "invocation_id",
    "detail_file",
    "callback_methods",
    "trigger_kinds",  # native records all registered trigger kinds; Ghidra records only the callback's one kind
    "sequence",
    "last_sequence",
    "first_sequence",
    "elapsed_microseconds",
    "duration_microseconds",
    "duration_ms",
    "duration_seconds",
    "started_at",
    "finished_at",
    "timestamp",
}


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native_run", type=Path, help="Native run directory containing analyzer-invocations.jsonl")
    parser.add_argument("ghidra_run", type=Path, help="Ghidra run directory containing analyzer-invocations.jsonl")
    parser.add_argument(
        "--skip-native-analyzer",
        action="append",
        default=[],
        metavar="NAME",
        help="Skip a named native-only phase (for example, an empty phase unavailable in this Ghidra build).",
    )
    parser.add_argument(
        "--only-analyzer",
        action="append",
        default=[],
        metavar="NAME",
        help="Compare only callbacks for this analyzer name; may be repeated to select several analyzers.",
    )
    parser.add_argument(
        "--include-work-progress",
        action="store_true",
        help="Compare progress snapshots too; by default they are summarized separately because sampling differs.",
    )
    parser.add_argument(
        "--reference-edge-diff",
        action="store_true",
        help=("When detailed mutation rows include relation metadata, compare reference edge multisets even if event "
              "order differs. Native FALL_THROUGH rows are reported but excluded because Ghidra models sequential "
              "instruction flow implicitly instead of storing those references."),
    )
    parser.add_argument(
        "--reference-edge-limit",
        type=int,
        default=100_000,
        metavar="COUNT",
        help="Maximum distinct reference edges retained per callback for --reference-edge-diff (default: 100000).",
    )
    parser.add_argument(
        "--code-range-diff",
        action="store_true",
        help="Compare code_added byte coverage using each mutation's address/address_end, ignoring row order and range segmentation.",
    )
    parser.add_argument(
        "--code-range-limit",
        type=int,
        default=100_000,
        metavar="COUNT",
        help="Maximum code mutation ranges retained per callback and side for --code-range-diff (default: 100000).",
    )
    return parser.parse_args()


def normalized(value: Any) -> Any:
    """Drop run identity and telemetry-only fields while preserving semantic order and values."""
    if isinstance(value, dict):
        return {key: normalized(child) for key, child in value.items() if key not in IGNORED_FIELDS}
    if isinstance(value, list):
        return [normalized(child) for child in value]
    return value


def first_difference(left: Any, right: Any, path: str = "$") -> tuple[str, Any, Any] | None:
    """Return the first structural difference in stable sorted-key order."""
    if isinstance(left, dict) and isinstance(right, dict):
        # The two runtimes expose different cheap aggregate counts; event mutations and entities are compared below.
        if path.endswith(".artifacts_before") or path.endswith(".artifacts_after"):
            return None
        for key in sorted(set(left) | set(right)):
            child_path = f"{path}.{key}"
            if key not in left:
                return child_path, "<missing>", right[key]
            if key not in right:
                return child_path, left[key], "<missing>"
            difference = first_difference(left[key], right[key], child_path)
            if difference is not None:
                return difference
        return None
    if isinstance(left, list) and isinstance(right, list):
        for index, (left_item, right_item) in enumerate(zip(left, right)):
            difference = first_difference(left_item, right_item, f"{path}[{index}]")
            if difference is not None:
                return difference
        if len(left) != len(right):
            return f"{path}.length", len(left), len(right)
        return None
    return None if type(left) is type(right) and left == right else (path, left, right)


def read_json_line(stream: TextIO, path: Path, line_number: int) -> dict[str, Any] | None:
    line = stream.readline()
    if line == "":
        return None
    try:
        row = json.loads(line)
    except json.JSONDecodeError as error:
        raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
    if not isinstance(row, dict):
        raise ValueError(f"Expected a JSON object in {path}:{line_number}")
    return row


def invocation_pairs(
    run: Path,
    side: str,
    skipped_native_names: set[str],
    selected_analyzer_names: set[str],
) -> Iterator[tuple[dict[str, Any], dict[str, Any]]]:
    """Yield callbacks in start order, pairing by ID because Ghidra callbacks can nest."""
    path = run / "analyzer-invocations.jsonl"
    starts: dict[int, dict[str, Any]] = {}
    finishes: dict[int, dict[str, Any]] = {}
    start_order: list[int] = []
    with path.open("r", encoding="utf-8") as stream:
        line_number = 0
        while True:
            line_number += 1
            row = read_json_line(stream, path, line_number)
            if row is None:
                break
            record_type = row.get("record_type")
            invocation_id = row.get("invocation_id")
            if not isinstance(invocation_id, int):
                raise ValueError(f"Missing numeric invocation_id in {path}:{line_number}")
            if record_type == "analyzer_invocation_started":
                if invocation_id in starts:
                    raise ValueError(f"Duplicate analyzer invocation start #{invocation_id} in {path}:{line_number}")
                starts[invocation_id] = row
                start_order.append(invocation_id)
            elif record_type == "analyzer_invocation_finished":
                if invocation_id in finishes:
                    raise ValueError(f"Duplicate analyzer invocation finish #{invocation_id} in {path}:{line_number}")
                finishes[invocation_id] = row
            else:
                raise ValueError(f"Unexpected analyzer invocation record type in {path}:{line_number}: {record_type}")

    missing_finishes = [invocation_id for invocation_id in start_order if invocation_id not in finishes]
    orphan_finishes = [invocation_id for invocation_id in finishes if invocation_id not in starts]
    if missing_finishes or orphan_finishes:
        raise ValueError(
            f"Unpaired analyzer invocation records in {path}: missing finishes={missing_finishes[:8]}, "
            f"orphan finishes={orphan_finishes[:8]}"
        )

    for invocation_id in start_order:
        start = starts[invocation_id]
        finish = finishes[invocation_id]
        # Native captures its lifecycle-only analysis_ended callback for every registered descriptor. Ghidra has
        # no equivalent callback; it is not an analyzer run and must not shift the scheduler comparison.
        if start.get("callback_methods") == ["analysis_ended"]:
            continue
        analyzer = start.get("analyzer")
        if side == "native" and analyzer in skipped_native_names:
            print(f"SKIPPED native-only phase: {analyzer} (invocation {invocation_id})")
            continue
        if selected_analyzer_names and analyzer not in selected_analyzer_names:
            continue
        yield start, finish


def normalized_invocation(row: dict[str, Any]) -> dict[str, Any]:
    """Map native scheduler phase names onto their Ghidra callback families where the phase is the same."""
    value = dict(row)
    name = value.get("analyzer")
    priority = value.get("priority")
    if name == "Create Thunks Early" and priority == 202:
        value["analyzer"] = "Subroutine References"
    elif name == "Function Start Search In Functions" and priority == 498:
        value["analyzer"] = "Function Start Search"
    return normalized(value)


def detail_rows(path: Path, include_progress: bool) -> Iterator[dict[str, Any]]:
    with path.open("r", encoding="utf-8") as stream:
        for line_number, line in enumerate(stream, start=1):
            try:
                row = json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
            if not isinstance(row, dict):
                raise ValueError(f"Expected a JSON object in {path}:{line_number}")
            if not include_progress and row.get("record_type") == "work_progress":
                continue
            yield row


def compare_detail_file(
    native_run: Path,
    ghidra_run: Path,
    native_start: dict[str, Any],
    ghidra_start: dict[str, Any],
    include_progress: bool,
    compare_reference_edges: bool,
    reference_edge_limit: int,
    compare_code_ranges: bool,
    code_range_limit: int,
) -> bool:
    native_path = native_run / str(native_start.get("detail_file", ""))
    ghidra_path = ghidra_run / str(ghidra_start.get("detail_file", ""))
    if not native_path.is_file() or not ghidra_path.is_file():
        print(f"FIRST DIVERGENCE in detail file availability: native={native_path.is_file()} Ghidra={ghidra_path.is_file()}")
        return False

    native_rows = detail_rows(native_path, include_progress)
    ghidra_rows = detail_rows(ghidra_path, include_progress)
    native_edges: Counter[tuple[Any, ...]] = Counter()
    ghidra_edges: Counter[tuple[Any, ...]] = Counter()
    native_fallthrough_rows = 0
    native_edge_overflow = False
    ghidra_edge_overflow = False
    native_code_ranges: dict[bool, list[tuple[int, int]]] = {False: [], True: []}
    ghidra_code_ranges: dict[bool, list[tuple[int, int]]] = {False: [], True: []}
    native_code_overflow = False
    ghidra_code_overflow = False
    first_raw_difference: tuple[int, dict[str, Any] | None, dict[str, Any] | None, tuple[str, Any, Any]] | None = None

    def add_reference_edge(
        row: dict[str, Any] | None,
        counts: Counter[tuple[Any, ...]],
        overflowed: bool,
        *,
        is_native: bool,
    ) -> bool:
        nonlocal native_fallthrough_rows
        if not compare_reference_edges or row is None or row.get("record_type") != "mutation":
            return overflowed
        if row.get("event_kind") != "reference_added" or "target" not in row or "reference_kind" not in row:
            return overflowed
        if is_native and row.get("reference_kind") == "FALL_THROUGH":
            # Native stores sequential flow as a relation; Ghidra models it as implicit instruction flow.
            # Preserve the row count in the report, but exclude it from explicit-reference set comparison.
            native_fallthrough_rows += 1
            return overflowed
        key = (
            row.get("address"), row.get("target"), row.get("reference_kind"),
            row.get("access", "unspecified"), bool(row.get("removed", False)),
        )
        if key not in counts and len(counts) >= reference_edge_limit:
            return True
        counts[key] += 1
        return overflowed

    def add_code_range(
        row: dict[str, Any] | None,
        ranges_by_removal: dict[bool, list[tuple[int, int]]],
        overflowed: bool,
    ) -> bool:
        if not compare_code_ranges or row is None or row.get("record_type") != "mutation":
            return overflowed
        if row.get("event_kind") != "code_added":
            return overflowed
        try:
            start = int(str(row["address"]), 0)
            end = int(str(row.get("address_end", row["address"])), 0)
        except (KeyError, TypeError, ValueError):
            return True
        if end < start:
            return True
        removed = bool(row.get("removed", False))
        ranges = ranges_by_removal[removed]
        if len(ranges) >= code_range_limit:
            return True
        ranges.append((start, end))
        return overflowed

    def merged_code_ranges(ranges: list[tuple[int, int]]) -> list[tuple[int, int]]:
        merged: list[tuple[int, int]] = []
        for start, end in sorted(ranges):
            if not merged or start > merged[-1][1] + 1:
                merged.append((start, end))
            else:
                previous_start, previous_end = merged[-1]
                merged[-1] = (previous_start, max(previous_end, end))
        return merged

    for line_number, (native_row, ghidra_row) in enumerate(zip_longest(native_rows, ghidra_rows), start=1):
        native_edge_overflow = add_reference_edge(
            native_row, native_edges, native_edge_overflow, is_native=True,
        )
        ghidra_edge_overflow = add_reference_edge(
            ghidra_row, ghidra_edges, ghidra_edge_overflow, is_native=False,
        )
        native_code_overflow = add_code_range(native_row, native_code_ranges, native_code_overflow)
        ghidra_code_overflow = add_code_range(ghidra_row, ghidra_code_ranges, ghidra_code_overflow)
        if native_row is None or ghidra_row is None:
            if first_raw_difference is None:
                first_raw_difference = (line_number, native_row, ghidra_row,
                                        ("$", row_label(native_row), row_label(ghidra_row)))
            continue
        difference = first_difference(normalized(native_row), normalized(ghidra_row))
        if difference is not None and first_raw_difference is None:
            first_raw_difference = (line_number, native_row, ghidra_row, difference)

    if first_raw_difference is not None:
        line_number, native_row, ghidra_row, (field, native_value, ghidra_value) = first_raw_difference
        print(f"FIRST DIVERGENCE in detail record {line_number} ({native_path.name} vs {ghidra_path.name}):")
        print(f"  native: {row_label(native_row)}")
        print(f"  Ghidra: {row_label(ghidra_row)}")
        print(f"  field:  {field}")
        print(f"  native: {display(native_value)}")
        print(f"  Ghidra: {display(ghidra_value)}")

    edge_match = True
    if compare_reference_edges:
        native_only = native_edges - ghidra_edges
        ghidra_only = ghidra_edges - native_edges
        edge_match = not (native_only or ghidra_only or native_edge_overflow or ghidra_edge_overflow)
        print("REFERENCE EDGE MULTISET COMPARISON (mutation order ignored):")
        print(f"  compared explicit edges: native={sum(native_edges.values())} Ghidra={sum(ghidra_edges.values())}; "
              f"distinct={len(native_edges)}/{len(ghidra_edges)}; limit={reference_edge_limit}; "
              f"match={str(edge_match).lower()}")
        print(f"  excluded native FALL_THROUGH rows: {native_fallthrough_rows} "
              "(Ghidra models sequential flow implicitly)")
        if native_only or ghidra_only or native_edge_overflow or ghidra_edge_overflow:
            if native_edge_overflow or ghidra_edge_overflow:
                print(f"  incomplete due to distinct-edge cap: native={native_edge_overflow} "
                      f"Ghidra={ghidra_edge_overflow}")
            for label, differences in (("native only", native_only), ("Ghidra only", ghidra_only)):
                if differences:
                    print(f"  {label}: {sum(differences.values())} rows, {len(differences)} distinct")
                    for edge, count in differences.most_common(12):
                        source, target, kind, access, removed = edge
                        print(f"    count={count} {source}->{target} kind={kind} access={access} "
                              f"removed={str(removed).lower()}")

    code_match = True
    if compare_code_ranges:
        print("CODE BYTE-RANGE COMPARISON (mutation order and range segmentation ignored):")
        if native_code_overflow or ghidra_code_overflow:
            code_match = False
            print(f"  incomplete at retained-range cap {code_range_limit}: "
                  f"native_overflow={native_code_overflow} Ghidra_overflow={ghidra_code_overflow}")
        for removed in (False, True):
            native_merged = merged_code_ranges(native_code_ranges[removed])
            ghidra_merged = merged_code_ranges(ghidra_code_ranges[removed])
            native_bytes = sum(end - start + 1 for start, end in native_merged)
            ghidra_bytes = sum(end - start + 1 for start, end in ghidra_merged)
            matched = native_merged == ghidra_merged and not native_code_overflow and not ghidra_code_overflow
            code_match = code_match and matched
            label = "removed" if removed else "added"
            print(f"  {label}: rows={len(native_code_ranges[removed])}/{len(ghidra_code_ranges[removed])}; "
                  f"merged_ranges={len(native_merged)}/{len(ghidra_merged)}; bytes={native_bytes}/{ghidra_bytes}; "
                  f"match={str(matched).lower()}")
            if not matched:
                native_only = sorted(set(native_merged) - set(ghidra_merged))
                ghidra_only = sorted(set(ghidra_merged) - set(native_merged))
                if native_only:
                    print(f"    native-only ranges: {native_only[:8]}")
                if ghidra_only:
                    print(f"    Ghidra-only ranges: {ghidra_only[:8]}")
    return first_raw_difference is None and edge_match and code_match


def output_event_counts(row: dict[str, Any]) -> dict[tuple[str, bool], int]:
    counts: dict[tuple[str, bool], int] = {}
    for event in row.get("output_events", []):
        key = (str(event.get("kind", "?")), bool(event.get("removed", False)))
        counts[key] = counts.get(key, 0) + int(event.get("source_event_count", 0))
    return counts


def output_event_addresses(row: dict[str, Any], kind: str) -> set[str]:
    return {
        str(address)
        for event in row.get("output_events", [])
        if event.get("kind") == kind
        for address in event.get("addresses", [])
    }


def compare_callback_outputs(
    native_start: dict[str, Any],
    native_finish: dict[str, Any],
    ghidra_start: dict[str, Any],
    ghidra_finish: dict[str, Any],
) -> bool:
    """Compare mutation families and state counts, reporting differences in a compact actionable form."""
    native_counts = output_event_counts(native_finish)
    ghidra_counts = output_event_counts(ghidra_finish)
    count_differences = [
        (kind, removed, native_counts.get((kind, removed), 0), ghidra_counts.get((kind, removed), 0))
        for kind, removed in sorted(set(native_counts) | set(ghidra_counts))
        if native_counts.get((kind, removed), 0) != ghidra_counts.get((kind, removed), 0)
    ]
    kinds = sorted({kind for kind, _ in set(native_counts) | set(ghidra_counts)})
    address_differences = []
    for kind in kinds:
        native_addresses = output_event_addresses(native_finish, kind)
        ghidra_addresses = output_event_addresses(ghidra_finish, kind)
        if native_addresses != ghidra_addresses:
            address_differences.append(
                (kind, len(native_addresses), len(ghidra_addresses), sorted(native_addresses - ghidra_addresses)[:6],
                 sorted(ghidra_addresses - native_addresses)[:6])
            )

    native_before = native_start.get("artifacts_before", {})
    ghidra_before = ghidra_start.get("artifacts_before", {})
    native_after = native_finish.get("artifacts_after", {})
    ghidra_after = ghidra_finish.get("artifacts_after", {})
    artifact_differences = [
        (key, native_after[key] - native_before[key], ghidra_after[key] - ghidra_before[key])
        for key in sorted(set(native_before) & set(ghidra_before) & set(native_after) & set(ghidra_after))
        if native_after[key] - native_before[key] != ghidra_after[key] - ghidra_before[key]
    ]
    if not (count_differences or address_differences or artifact_differences):
        return True

    print("FIRST DIVERGENCE in callback output:")
    for kind, removed, native_count, ghidra_count in count_differences:
        print(f"  {kind} removed={str(removed).lower()}: native={native_count} Ghidra={ghidra_count}")
    for kind, native_count, ghidra_count, native_only, ghidra_only in address_differences:
        print(f"  {kind} distinct addresses: native={native_count} Ghidra={ghidra_count}")
        if native_only:
            print(f"    native only sample: {', '.join(native_only)}")
        if ghidra_only:
            print(f"    Ghidra only sample: {', '.join(ghidra_only)}")
    for key, native_value, ghidra_value in artifact_differences:
        print(f"  artifact delta.{key}: native={native_value} Ghidra={ghidra_value}")
    return False


def display(value: Any) -> str:
    rendered = json.dumps(value, ensure_ascii=False, sort_keys=True)
    return rendered if len(rendered) <= 500 else rendered[:497] + "..."


def row_label(row: dict[str, Any] | None) -> str:
    if row is None:
        return "<end of file>"
    return " ".join(
        f"{field}={row[field]}" for field in ("record_type", "event_kind", "analyzer", "entry", "address") if field in row
    ) or "<JSON row>"


def compare_run(
    native_run: Path,
    ghidra_run: Path,
    skipped_native_names: set[str],
    selected_analyzer_names: set[str],
    include_progress: bool,
    compare_reference_edges: bool,
    reference_edge_limit: int,
    compare_code_ranges: bool,
    code_range_limit: int,
) -> bool:
    for run in (native_run, ghidra_run):
        if not (run / "analyzer-invocations.jsonl").is_file():
            raise ValueError(f"Run directory does not contain analyzer-invocations.jsonl: {run}")

    native_pairs = list(invocation_pairs(native_run, "native", skipped_native_names, selected_analyzer_names))
    ghidra_pairs = list(invocation_pairs(ghidra_run, "ghidra", skipped_native_names, selected_analyzer_names))
    print(f"ANALYZER CALLBACK COUNTS: native={len(native_pairs)} Ghidra={len(ghidra_pairs)}")
    if selected_analyzer_names:
        if not native_pairs or not ghidra_pairs:
            raise ValueError(
                "No callbacks found for selected analyzer(s): " + ", ".join(sorted(selected_analyzer_names))
            )
        print("SELECTED ANALYZERS: " + ", ".join(sorted(selected_analyzer_names)))
    compared = 0
    for position, pair in enumerate(zip_longest(native_pairs, ghidra_pairs), start=1):
        native_pair, ghidra_pair = pair
        if native_pair is None or ghidra_pair is None:
            print(f"FIRST DIVERGENCE in analyzer callback sequence at position {position}:")
            print(f"  native: {row_label(native_pair[0]) if native_pair else '<end of run>'}")
            print(f"  Ghidra: {row_label(ghidra_pair[0]) if ghidra_pair else '<end of run>'}")
            return False
        native_start, native_finish = native_pair
        ghidra_start, ghidra_finish = ghidra_pair
        compared += 1

        difference = first_difference(normalized_invocation(native_start), normalized_invocation(ghidra_start))
        if difference is not None:
            field, native_value, ghidra_value = difference
            print(f"FIRST DIVERGENCE in callback input at position {position}:")
            print(f"  native: {row_label(native_start)} priority={native_start.get('priority')}")
            print(f"  Ghidra: {row_label(ghidra_start)} priority={ghidra_start.get('priority')}")
            print(f"  field:  {field}")
            print(f"  native: {display(native_value)}")
            print(f"  Ghidra: {display(ghidra_value)}")
            return False

        outputs_match = compare_callback_outputs(native_start, native_finish, ghidra_start, ghidra_finish)
        if not outputs_match:
            print(f"  invocation: native #{native_start.get('invocation_id')} {native_start.get('analyzer')} | "
                  f"Ghidra #{ghidra_start.get('invocation_id')} {ghidra_start.get('analyzer')}")
        if not compare_detail_file(
            native_run, ghidra_run, native_start, ghidra_start, include_progress,
            compare_reference_edges, reference_edge_limit, compare_code_ranges, code_range_limit,
        ):
            print(f"Invocation position: {position}")
            print(f"Native analyzer: {native_start.get('analyzer')} (priority {native_start.get('priority')})")
            print(f"Ghidra analyzer: {ghidra_start.get('analyzer')} (priority {ghidra_start.get('priority')})")
            return False
        if not outputs_match:
            return False

    print(f"NO DIVERGENCE FOUND across {compared} comparable analyzer callbacks.")
    print(f"  native: {native_run}")
    print(f"  Ghidra: {ghidra_run}")
    return True


def main() -> int:
    arguments = parse_arguments()
    native_run = arguments.native_run.resolve()
    ghidra_run = arguments.ghidra_run.resolve()
    if arguments.reference_edge_limit <= 0 or arguments.code_range_limit <= 0:
        print("ERROR: edge and code-range limits must be positive", file=sys.stderr)
        return 2
    if not native_run.is_dir() or not ghidra_run.is_dir():
        print("ERROR: both arguments must be run directories", file=sys.stderr)
        return 2
    try:
        return 0 if compare_run(
            native_run,
            ghidra_run,
            set(arguments.skip_native_analyzer),
            set(arguments.only_analyzer),
            arguments.include_work_progress,
            arguments.reference_edge_diff,
            arguments.reference_edge_limit,
            arguments.code_range_diff,
            arguments.code_range_limit,
        ) else 1
    except (OSError, ValueError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
