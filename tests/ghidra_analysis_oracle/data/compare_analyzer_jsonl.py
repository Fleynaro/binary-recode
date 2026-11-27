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
    "mutation_sequence",
    "last_sequence",
    "first_sequence",
    "elapsed_microseconds",
    "duration_microseconds",
    "duration_ms",
    "duration_seconds",
    "started_at",
    "finished_at",
    "timestamp",
    # Ghidra's ProgramChangeRecord exposes address-space and symbol-table details that the native context does not
    # model as independent reference fields. The common reference kind/target/access tuple is compared below.
    "ghidra_reference_kind",
    "reference_source",
    "is_primary",
    "is_external_reference",
}

# Native emits these as extra explanations for changed sources that cannot produce a candidate or references that
# Ghidra's FunctionAnalyzer silently ignores. Keep them in the JSONL and report their counts, but do not compare them
# as candidate decisions that the Ghidra callback never exposes.
NATIVE_ONLY_CANDIDATE_DIAGNOSTICS = {
    "call_instruction_reference_kind_is_not_call",
    "call_target_is_call_fallthrough",
    "changed_source_has_no_outgoing_references",
    # Generic native context lifecycle hooks remain in JSONL; phase-aligned analyzer rows are the comparable steps.
    "function_creation_requested",
    "function_body_committed",
    # Ghidra records the failed new-function boundary at the existing body; native also explains that the pattern's
    # independent name/no-return/thunk action was applied to the existing function, already visible in mutations.
    "pattern_action_targets_existing_function",
}
CANDIDATE_DECISION_LIMIT = 100_000
OTHER_MUTATION_LIMIT = 100_000
FLOW_CHANGE_SEQUENCE_LIMIT = 100_000
GHIDRA_ONLY_NRD_DIAGNOSTIC_TYPES = {
    "no_return_call_flow_change",
    "no_return_flow_repair_plan",
    "no_return_flow_repair_function",
    # ClearCmd diagnostics summarize Ghidra's repair operation; native records its resulting mutations directly.
    "no_return_flow_repair_clear_result",
    "no_return_flow_repair_pass_summary",
}
GHIDRA_ONLY_DISASSEMBLY_DETAIL_TYPES = {"disassembly_block_start"}
GHIDRA_INPUT_RANGE_SUMMARY_LIMIT = 4_096
# These mutation families have dedicated semantic comparisons over the detailed trace. Their summary row counts and
# address lists describe different storage shapes in the two runtimes: native records decoded instruction addresses
# and implicit fall-through edges, while Ghidra reports disassembly memory ranges and explicit references.
DETAIL_COMPARED_OUTPUT_KINDS = {"code_added", "reference_added"}
# Ghidra's report counts every symbol in its global symbol table, while the native artifact statistic does not count
# generated function symbols. Exact symbol mutations are still compared from the detailed mutation stream.
NON_COMPARABLE_ARTIFACT_STATISTICS = {"symbols"}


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
    parser.add_argument(
        "--all-divergences",
        action="store_true",
        help="Continue to later callbacks after a mismatch and report each callback's first divergence.",
    )
    return parser.parse_args()


def normalized(value: Any) -> Any:
    """Drop run identity and telemetry-only fields while preserving semantic order and values."""
    if isinstance(value, dict):
        result = {key: normalized(child) for key, child in value.items() if key not in IGNORED_FIELDS}
        if result.get("record_type") == "analyzer_invocation_started":
            input_events = result.get("input_events")
            if isinstance(input_events, list):
                result["input_events"] = [normalized_input_event(event) for event in input_events]
        if result.get("record_type") in {"invocation_finished", "analyzer_invocation_finished"}:
            # Ghidra's Analyzer.added() boolean is an analysis-success signal, not a mutation count. For example,
            # FunctionAnalyzer returns true even when it found no function to create. Native has no corresponding
            # callback boolean, so compare the actual published output mutations as the shared completion contract.
            output_count = result.get("output_event_count", result.get("mutation_count"))
            if output_count is None and isinstance(result.get("output_events"), list):
                output_count = sum(
                    int(event.get("address_count", 0))
                    for event in result["output_events"]
                    if isinstance(event, dict)
                )
            if isinstance(output_count, int) and result.get("outcome") in {
                "completed_with_changes",
                "completed_no_changes",
            }:
                result["outcome"] = "completed_with_changes" if output_count > 0 else "completed_no_changes"
        if result.get("event_kind") == "reference_added":
            # Ghidra's ProgramChangeRecord omits access for flow references; native's model records the equivalent
            # default explicitly. Canonicalize the two representations before comparing the edge mutation itself.
            result.setdefault("access", "unspecified")
            if result.get("reference_kind") in {
                "FALL_THROUGH",
                "CONDITIONAL_CALL",
                "UNCONDITIONAL_CALL",
                "COMPUTED_CALL",
                "CONDITIONAL_JUMP",
                "UNCONDITIONAL_JUMP",
                "COMPUTED_JUMP",
            }:
                # Flow references are attached to the instruction's flow operand by Ghidra; native stores flow
                # destinations separately from explicit operand indexes. Keep operand indexes for data relations.
                result["operand_index"] = None
        return result
    if isinstance(value, list):
        return [normalized(child) for child in value]
    return value


def normalized_input_event(value: Any) -> Any:
    """Compare full native ranges with Ghidra's bounded input-range summary."""
    if not isinstance(value, dict):
        return value
    ranges = value.get("memory_ranges")
    if not isinstance(ranges, list):
        return value
    truncated_count = value.get("truncated_range_count", 0)
    if not isinstance(truncated_count, int) or truncated_count < 0:
        return value
    if len(ranges) < GHIDRA_INPUT_RANGE_SUMMARY_LIMIT and truncated_count == 0:
        return value

    # AnalyzerJsonlTrace caps input-event memory_ranges at 4,096, recording the omitted range count. Native traces
    # retain every range. Compare the common ordered prefix and total cardinality so truncation does not masquerade as
    # a runtime scheduler mismatch; the complete analyzer input cardinality remains checked on the parent record.
    result = dict(value)
    result["memory_ranges"] = ranges[:GHIDRA_INPUT_RANGE_SUMMARY_LIMIT]
    addresses = result.get("addresses")
    if isinstance(addresses, list):
        result["addresses"] = addresses[:GHIDRA_INPUT_RANGE_SUMMARY_LIMIT]
    result.pop("truncated_range_count", None)
    result["total_range_count"] = len(ranges) + truncated_count
    return result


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
        canonical_analyzer = normalized_invocation(start).get("analyzer")
        if side == "native" and analyzer in skipped_native_names:
            print(f"SKIPPED native-only phase: {analyzer} (invocation {invocation_id})")
            continue
        if selected_analyzer_names and analyzer not in selected_analyzer_names and canonical_analyzer not in selected_analyzer_names:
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
    elif name in {"Shared Return Calls - Function", "Shared Return Calls - Instruction"} and priority == 398:
        # Ghidra registers these as two AnalyzerType instances under one user-visible name.
        value["analyzer"] = "Shared Return Calls"
    return normalized(value)


def ghidra_disassembly_block_marker_summary(path: Path) -> Counter[str]:
    """Count Java InstructionBlock start diagnostics that native does not model as separate trace events."""
    counts: Counter[str] = Counter()
    with path.open("r", encoding="utf-8") as stream:
        for line_number, line in enumerate(stream, start=1):
            try:
                row = json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
            if row.get("record_type") == "disassembly_block_start":
                counts[str(row.get("phase", "unknown"))] += 1
    return counts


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
            # Candidate and entry-point seed decisions have dedicated diagnostic comparisons. Keep them out of the
            # lifecycle zipper so diagnostic rows do not shift event-to-event alignment.
            if row.get("record_type") in {"function_candidate_decision", "entry_point_seed_decision"}:
                continue
            # Disassembly decode order is compared in its own streaming pass so large traces stay bounded.
            if row.get("record_type") == "disassembly_instruction":
                continue
            # Ghidra reports Java InstructionBlock starts; native exposes the ordered instruction stream but does not
            # model InstructionBlock boundaries. Compare the successful `(address, length)` sequence separately.
            if row.get("record_type") in GHIDRA_ONLY_DISASSEMBLY_DETAIL_TYPES:
                continue
            # Native represents this action as a synchronous flow_changed mutation; Ghidra's direct action row
            # is compared against that mutation in compare_no_return_flow_change_order().
            if row.get("record_type") in GHIDRA_ONLY_NRD_DIAGNOSTIC_TYPES:
                continue
            # Mutation families have dedicated comparisons below (ordered candidate decisions, non-code mutation
            # multisets, explicit reference edges, and code-byte coverage). Zipping their raw rows falsely reports
            # a divergence when one runtime batches a range and the other emits one row per instruction.
            if row.get("record_type") == "mutation":
                continue
            yield row


def mutation_rows(path: Path) -> Iterator[dict[str, Any]]:
    """Yield mutation rows for their set/range comparisons without zipping representation-dependent batches."""
    with path.open("r", encoding="utf-8") as stream:
        line_number = 0
        while True:
            line_number += 1
            row = read_json_line(stream, path, line_number)
            if row is None:
                break
            if row.get("record_type") == "mutation":
                yield row


def decoded_instruction_key(row: dict[str, Any]) -> tuple[Any, Any]:
    address = row.get("address")
    try:
        normalized_address: Any = int(str(address), 0)
    except (TypeError, ValueError):
        normalized_address = str(address).lower()
    return normalized_address, row.get("length")


def compare_disassembly_instruction_order(native_path: Path, ghidra_path: Path) -> bool:
    """Compare decoded instruction address/length streams without retaining the full binary trace in memory."""

    def decoded_instructions(path: Path) -> Iterator[tuple[Any, Any]]:
        with path.open("r", encoding="utf-8") as stream:
            for line_number, line in enumerate(stream, start=1):
                try:
                    row = json.loads(line)
                except json.JSONDecodeError as error:
                    raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
                if not isinstance(row, dict):
                    raise ValueError(f"Expected a JSON object in {path}:{line_number}")
                if row.get("record_type") == "disassembly_instruction":
                    yield decoded_instruction_key(row)

    native_count = 0
    ghidra_count = 0
    first_mismatch: tuple[int, tuple[Any, Any] | None, tuple[Any, Any] | None] | None = None
    for index, (native_instruction, ghidra_instruction) in enumerate(
        zip_longest(decoded_instructions(native_path), decoded_instructions(ghidra_path)),
    ):
        if native_instruction is not None:
            native_count += 1
        if ghidra_instruction is not None:
            ghidra_count += 1
        if native_instruction != ghidra_instruction and first_mismatch is None:
            first_mismatch = (index, native_instruction, ghidra_instruction)

    if native_count == 0 and ghidra_count == 0:
        print("DISASSEMBLY DECODE ORDER: unavailable in both traces")
        return True

    matches = first_mismatch is None
    print("DISASSEMBLY DECODE ORDER (successful instruction parse order):")
    print(f"  instructions: native={native_count} Ghidra={ghidra_count}; match={str(matches).lower()}")
    if first_mismatch is not None:
        index, native_instruction, ghidra_instruction = first_mismatch
        print(f"  first mismatch at index {index}: native={native_instruction} Ghidra={ghidra_instruction}")
    return matches


def candidate_decision_summary(path: Path) -> tuple[Counter[tuple[Any, ...]], list[tuple[Any, ...]], Counter[str], bool]:
    """Collect comparable candidate decisions while bounding retained data for large traces."""
    decisions: Counter[tuple[Any, ...]] = Counter()
    ordered: list[tuple[Any, ...]] = []
    native_only_diagnostics: Counter[str] = Counter()
    overflowed = False
    with path.open("r", encoding="utf-8") as stream:
        for line_number, line in enumerate(stream, start=1):
            try:
                row = json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
            if not isinstance(row, dict):
                raise ValueError(f"Expected a JSON object in {path}:{line_number}")
            if row.get("record_type") != "function_candidate_decision":
                continue
            reason = str(row.get("reason", ""))
            if reason in NATIVE_ONLY_CANDIDATE_DIAGNOSTICS:
                native_only_diagnostics[reason] += 1
                continue
            key = (
                row.get("producer"), row.get("entry"), row.get("outcome"), reason,
                row.get("conflicting_owner"), row.get("phase"), row.get("source_address"),
                row.get("reference_type"),
            )
            if len(ordered) >= CANDIDATE_DECISION_LIMIT:
                overflowed = True
                continue
            decisions[key] += 1
            ordered.append(key)
    return decisions, ordered, native_only_diagnostics, overflowed


def entry_point_seed_decision_summary(path: Path) -> tuple[Counter[tuple[Any, ...]], list[tuple[Any, ...]], bool]:
    """Collect bounded EntryPointAnalyzer seed discovery and validation steps in their recorded order."""
    decisions: Counter[tuple[Any, ...]] = Counter()
    ordered: list[tuple[Any, ...]] = []
    overflowed = False
    with path.open("r", encoding="utf-8") as stream:
        for line_number, line in enumerate(stream, start=1):
            try:
                row = json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
            if not isinstance(row, dict):
                raise ValueError(f"Expected a JSON object in {path}:{line_number}")
            if row.get("record_type") != "entry_point_seed_decision":
                continue
            key = (row.get("entry"), row.get("stage"), row.get("outcome"), row.get("reason"))
            if len(ordered) >= CANDIDATE_DECISION_LIMIT:
                overflowed = True
                continue
            decisions[key] += 1
            ordered.append(key)
    return decisions, ordered, overflowed


def compare_entry_point_seed_decisions(native_path: Path, ghidra_path: Path) -> bool:
    """Compare EntryPointAnalyzer seed discovery and validation steps independently of mutations."""
    native_counts, native_order, native_overflow = entry_point_seed_decision_summary(native_path)
    ghidra_counts, ghidra_order, ghidra_overflow = entry_point_seed_decision_summary(ghidra_path)
    multiset_match = native_counts == ghidra_counts and not native_overflow and not ghidra_overflow
    order_match = native_order == ghidra_order and not native_overflow and not ghidra_overflow
    print("ENTRY-POINT SEED DISCOVERY / VALIDATION:")
    print(f"  decisions: native={sum(native_counts.values())} Ghidra={sum(ghidra_counts.values())}; "
          f"multiset_match={str(multiset_match).lower()} ordered_match={str(order_match).lower()}")
    if native_overflow or ghidra_overflow:
        print(f"  comparison truncated at {CANDIDATE_DECISION_LIMIT}: "
              f"native_overflow={native_overflow} Ghidra_overflow={ghidra_overflow}")
    native_only = native_counts - ghidra_counts
    ghidra_only = ghidra_counts - native_counts
    for label, differences in (("native only", native_only), ("Ghidra only", ghidra_only)):
        for key, count in differences.most_common(6):
            entry, stage, outcome, reason = key
            print(f"  {label}: count={count} entry={entry} stage={stage} outcome={outcome} reason={reason}")
    return multiset_match and order_match


def comparable_other_mutation_key(row: dict[str, Any]) -> str | None:
    """Return an order-independent key for mutation families compared outside raw row alignment."""
    if row.get("record_type") != "mutation" or row.get("event_kind") in {"code_added", "reference_added"}:
        return None
    return json.dumps(normalized(row), sort_keys=True, separators=(",", ":"))


def other_mutation_summary(path: Path) -> tuple[Counter[str], bool]:
    """Collect bounded multisets for function, symbol, flow, data, and other non-code/reference mutations."""
    counts: Counter[str] = Counter()
    overflowed = False
    with path.open("r", encoding="utf-8") as stream:
        for line_number, line in enumerate(stream, start=1):
            try:
                row = json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
            if not isinstance(row, dict):
                raise ValueError(f"Expected a JSON object in {path}:{line_number}")
            key = comparable_other_mutation_key(row)
            if key is None:
                continue
            if key not in counts and len(counts) >= OTHER_MUTATION_LIMIT:
                overflowed = True
                continue
            counts[key] += 1
    return counts, overflowed


def flow_change_sequence(path: Path, *, native: bool) -> tuple[list[str], bool]:
    """Read ordered NRD call-flow changes, using the native mutation or Ghidra's synchronous action record."""
    addresses: list[str] = []
    overflowed = False
    with path.open("r", encoding="utf-8") as stream:
        line_number = 0
        while True:
            line_number += 1
            row = read_json_line(stream, path, line_number)
            if row is None:
                break
            if native:
                if row.get("record_type") != "mutation" or row.get("event_kind") != "flow_changed":
                    continue
                address = row.get("address")
            else:
                if row.get("record_type") != "no_return_call_flow_change":
                    continue
                address = row.get("call_site")
            if address is None:
                continue
            if len(addresses) >= FLOW_CHANGE_SEQUENCE_LIMIT:
                overflowed = True
                continue
            addresses.append(str(address).lower())
    return addresses, overflowed


def compare_no_return_flow_change_order(native_path: Path, ghidra_path: Path) -> bool | None:
    """Compare synchronous NRD call-flow updates in order; None means the Ghidra run lacks direct-action tracing."""
    native, native_overflow = flow_change_sequence(native_path, native=True)
    ghidra, ghidra_overflow = flow_change_sequence(ghidra_path, native=False)
    if not ghidra and native:
        print("NRD CALL-FLOW ACTION ORDER: unavailable (Ghidra trace has no synchronous action rows)")
        return None
    matched = native == ghidra and not native_overflow and not ghidra_overflow
    print("NRD CALL-FLOW ACTION ORDER (native flow_changed vs Ghidra setNoFallThru):")
    print(f"  actions: native={len(native)} Ghidra={len(ghidra)}; limit={FLOW_CHANGE_SEQUENCE_LIMIT}; "
          f"match={str(matched).lower()}")
    if native_overflow or ghidra_overflow:
        print(f"  sequence truncated: native_overflow={native_overflow} Ghidra_overflow={ghidra_overflow}")
    if not matched:
        first = next((index for index, (left, right) in enumerate(zip_longest(native, ghidra), start=1)
                      if left != right), None)
        if first is not None:
            left = native[first - 1] if first <= len(native) else None
            right = ghidra[first - 1] if first <= len(ghidra) else None
            print(f"  first order difference at action #{first}: native={left} Ghidra={right}")
    return matched


def ghidra_only_nrd_diagnostic_summary(path: Path) -> tuple[Counter[str], list[dict[str, Any]]]:
    """Summarize additional Ghidra repair instrumentation without zipping it against native lifecycle rows."""
    counts: Counter[str] = Counter()
    repair_plan_samples: list[dict[str, Any]] = []
    with path.open("r", encoding="utf-8") as stream:
        line_number = 0
        while True:
            line_number += 1
            row = read_json_line(stream, path, line_number)
            if row is None:
                break
            record_type = row.get("record_type")
            if record_type not in GHIDRA_ONLY_NRD_DIAGNOSTIC_TYPES:
                continue
            counts[str(record_type)] += 1
            if record_type == "no_return_flow_repair_plan" and len(repair_plan_samples) < 3:
                repair_plan_samples.append(row)
    return counts, repair_plan_samples


def compare_other_mutations(native_path: Path, ghidra_path: Path) -> bool:
    """Compare non-code/reference analyzer outputs as a multiset, independent of event delivery order."""
    native_counts, native_overflow = other_mutation_summary(native_path)
    ghidra_counts, ghidra_overflow = other_mutation_summary(ghidra_path)
    native_only = native_counts - ghidra_counts
    ghidra_only = ghidra_counts - native_counts
    matches = not (native_only or ghidra_only or native_overflow or ghidra_overflow)
    print("OTHER MUTATION MULTISET (row order ignored; code and references compared separately):")
    print(f"  native={sum(native_counts.values())} Ghidra={sum(ghidra_counts.values())}; "
          f"distinct={len(native_counts)}/{len(ghidra_counts)}; limit={OTHER_MUTATION_LIMIT}; "
          f"match={str(matches).lower()}")
    if native_overflow or ghidra_overflow:
        print(f"  incomplete due to distinct-mutation cap: native={native_overflow} Ghidra={ghidra_overflow}")
    for label, differences in (("native only", native_only), ("Ghidra only", ghidra_only)):
        for key, count in differences.most_common(6):
            row = json.loads(key)
            details = {
                field: value
                for field, value in row.items()
                if field not in {"record_type", "event_kind", "address", "removed"}
            }
            print(f"  {label}: count={count} kind={row.get('event_kind')} address={row.get('address')} "
                  f"details={display(details)}")
    return matches


def compare_candidate_decisions(native_path: Path, ghidra_path: Path) -> bool:
    """Compare analyzer candidate decisions separately from committed program mutations."""
    native_counts, native_order, native_diagnostics, native_overflow = candidate_decision_summary(native_path)
    ghidra_counts, ghidra_order, ghidra_diagnostics, ghidra_overflow = candidate_decision_summary(ghidra_path)
    multiset_match = native_counts == ghidra_counts and not native_overflow and not ghidra_overflow
    order_match = native_order == ghidra_order and not native_overflow and not ghidra_overflow
    print("FUNCTION CANDIDATE DECISIONS (diagnostics separated from mutations):")
    print(f"  comparable decisions: native={sum(native_counts.values())} Ghidra={sum(ghidra_counts.values())}; "
          f"multiset_match={str(multiset_match).lower()} ordered_match={str(order_match).lower()}")
    if native_overflow or ghidra_overflow:
        print(f"  comparison truncated at {CANDIDATE_DECISION_LIMIT}: "
              f"native_overflow={native_overflow} Ghidra_overflow={ghidra_overflow}")
    native_only = native_counts - ghidra_counts
    ghidra_only = ghidra_counts - native_counts
    if native_only or ghidra_only:
        for label, differences in (("native only", native_only), ("Ghidra only", ghidra_only)):
            for key, count in differences.most_common(8):
                producer, entry, outcome, reason, conflicting_owner, phase, *causal_facts = key
                source_address = causal_facts[0] if causal_facts else None
                reference_type = causal_facts[1] if len(causal_facts) > 1 else None
                print(f"  {label}: count={count} producer={producer} entry={entry} "
                      f"phase={phase} outcome={outcome} reason={reason} conflicting_owner={conflicting_owner} "
                      f"source_address={source_address} reference_type={reference_type}")
    if not order_match and native_order and ghidra_order:
        first = next((index for index, (left, right) in enumerate(zip_longest(native_order, ghidra_order), start=1)
                      if left != right), None)
        if first is not None:
            left = native_order[first - 1] if first <= len(native_order) else None
            right = ghidra_order[first - 1] if first <= len(ghidra_order) else None
            print(f"  first order difference at decision #{first}: native={display(left)} Ghidra={display(right)}")
    if native_diagnostics:
        print("  native-only explanatory diagnostics: " + ", ".join(
            f"{reason}={count}" for reason, count in sorted(native_diagnostics.items())))
    if ghidra_diagnostics:
        print("  Ghidra-only explanatory diagnostics: " + ", ".join(
            f"{reason}={count}" for reason, count in sorted(ghidra_diagnostics.items())))
    return multiset_match and order_match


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

    candidate_matches = compare_candidate_decisions(native_path, ghidra_path)
    seed_decisions_match = compare_entry_point_seed_decisions(native_path, ghidra_path)
    other_mutations_match = compare_other_mutations(native_path, ghidra_path)
    call_flow_order_match: bool | None = None
    if (native_start.get("analyzer") == "Non-Returning Functions - Discovered" and
            ghidra_start.get("analyzer") == "Non-Returning Functions - Discovered"):
        call_flow_order_match = compare_no_return_flow_change_order(native_path, ghidra_path)
        supplemental_counts, repair_plan_samples = ghidra_only_nrd_diagnostic_summary(ghidra_path)
        supplemental_counts.pop("no_return_call_flow_change", None)
        if supplemental_counts:
            print("GHIDRA-ONLY NRD REPAIR DIAGNOSTICS (reported separately; not native lifecycle rows): "
                  + ", ".join(f"{kind}={count}" for kind, count in sorted(supplemental_counts.items())))
            for index, row in enumerate(repair_plan_samples, start=1):
                starts = row.get("start_addresses", [])
                print(f"  repair plan #{index}: starts={display(starts[:8] if isinstance(starts, list) else starts)}; "
                      f"clear_addresses={row.get('clear_set_address_count')} "
                      f"captured_instructions={row.get('clear_instruction_count_captured')} "
                      f"truncated={row.get('truncated')}")

    decode_order_match = True
    if (native_start.get("analyzer") == "Disassemble Entry Points" or
            ghidra_start.get("analyzer") == "Disassemble Entry Points"):
        # Keep this scan bounded in RAM even when a full-binary disassembly produces millions of rows.
        decode_order_match = compare_disassembly_instruction_order(native_path, ghidra_path)
        block_markers = ghidra_disassembly_block_marker_summary(ghidra_path)
        if block_markers:
            print("GHIDRA-ONLY DISASSEMBLY BLOCK MARKERS (InstructionBlock diagnostics; decode order is compared separately): "
                  + ", ".join(f"{phase}={count}" for phase, count in sorted(block_markers.items())))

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

    # Mutation records are excluded from the ordered detail zipper above because native and Ghidra batch them
    # differently. Read those same records independently for the semantic edge and code-coverage comparisons.
    if compare_reference_edges or compare_code_ranges:
        for row in mutation_rows(native_path):
            native_edge_overflow = add_reference_edge(
                row, native_edges, native_edge_overflow, is_native=True,
            )
            native_code_overflow = add_code_range(row, native_code_ranges, native_code_overflow)
        for row in mutation_rows(ghidra_path):
            ghidra_edge_overflow = add_reference_edge(
                row, ghidra_edges, ghidra_edge_overflow, is_native=False,
            )
            ghidra_code_overflow = add_code_range(row, ghidra_code_ranges, ghidra_code_overflow)

    for line_number, (native_row, ghidra_row) in enumerate(zip_longest(native_rows, ghidra_rows), start=1):
        if native_row is None or ghidra_row is None:
            if first_raw_difference is None:
                first_raw_difference = (line_number, native_row, ghidra_row,
                                        ("$", row_label(native_row), row_label(ghidra_row)))
            continue
        native_comparable = normalized_invocation(native_row) if native_row.get("record_type") == "invocation_started" else native_row
        ghidra_comparable = normalized_invocation(ghidra_row) if ghidra_row.get("record_type") == "invocation_started" else ghidra_row
        difference = first_difference(normalized(native_comparable), normalized(ghidra_comparable))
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
    return (first_raw_difference is None and edge_match and code_match and candidate_matches and seed_decisions_match and
            decode_order_match and other_mutations_match and call_flow_order_match is not False)


def output_event_counts(
    row: dict[str, Any], *, excluded_kinds: set[str] | None = None,
) -> dict[tuple[str, bool], int]:
    counts: dict[tuple[str, bool], int] = {}
    for event in row.get("output_events", []):
        if event.get("kind") in (excluded_kinds or set()):
            continue
        key = (str(event.get("kind", "?")), bool(event.get("removed", False)))
        counts[key] = counts.get(key, 0) + int(event.get("source_event_count", 0))
    return counts


def compare_callback_outputs(
    native_start: dict[str, Any],
    native_finish: dict[str, Any],
    ghidra_start: dict[str, Any],
    ghidra_finish: dict[str, Any],
) -> bool:
    """Compare mutation families and state counts, reporting differences in a compact actionable form."""
    # Event counts are exact, but address arrays in callback summaries are bounded and may be truncated on Ghidra's
    # side. Exact addresses and mutation payloads are compared from detailed records later in the same invocation.
    # Code and reference summary counts are representation-dependent (for example, native includes fall-through refs).
    native_counts = output_event_counts(native_finish, excluded_kinds=DETAIL_COMPARED_OUTPUT_KINDS)
    ghidra_counts = output_event_counts(ghidra_finish, excluded_kinds=DETAIL_COMPARED_OUTPUT_KINDS)
    count_differences = [
        (kind, removed, native_counts.get((kind, removed), 0), ghidra_counts.get((kind, removed), 0))
        for kind, removed in sorted(set(native_counts) | set(ghidra_counts))
        if native_counts.get((kind, removed), 0) != ghidra_counts.get((kind, removed), 0)
    ]
    native_before = native_start.get("artifacts_before", {})
    ghidra_before = ghidra_start.get("artifacts_before", {})
    native_after = native_finish.get("artifacts_after", {})
    ghidra_after = ghidra_finish.get("artifacts_after", {})
    artifact_differences = [
        (key, native_after[key] - native_before[key], ghidra_after[key] - ghidra_before[key])
        for key in sorted(set(native_before) & set(ghidra_before) & set(native_after) & set(ghidra_after))
        if key not in NON_COMPARABLE_ARTIFACT_STATISTICS
        and native_after[key] - native_before[key] != ghidra_after[key] - ghidra_before[key]
    ]
    if not (count_differences or artifact_differences):
        return True

    print("FIRST DIVERGENCE in callback output summary (code/reference events are compared in detail):")
    for kind, removed, native_count, ghidra_count in count_differences:
        print(f"  {kind} removed={str(removed).lower()}: native={native_count} Ghidra={ghidra_count}")
    for key, native_value, ghidra_value in artifact_differences:
        print(f"  artifact delta.{key}: native={native_value} Ghidra={ghidra_value}")
    return False


def canonical_producer(value: Any) -> Any:
    """Map native scheduler phase labels to the Ghidra analyzer which owns the equivalent command."""
    if value == "Create Thunks Early":
        return "Subroutine References"
    if value in {"Shared Return Calls - Function", "Shared Return Calls - Instruction"}:
        return "Shared Return Calls"
    return value


def deferred_commands(
    run: Path,
    parent_invocation_ids: set[int] | None = None,
) -> list[dict[str, Any]]:
    """Read command inputs and outcomes while validating each command's lifecycle rows."""
    path = run / "deferred-function-creations.jsonl"
    if not path.is_file():
        raise ValueError(f"Run directory does not contain deferred-function-creations.jsonl: {run}")
    commands: dict[int, dict[str, Any]] = {}
    order: list[int] = []
    ignored_command_ids: set[int] = set()
    with path.open("r", encoding="utf-8") as stream:
        for line_number, line in enumerate(stream, start=1):
            try:
                row = json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"Invalid JSON in {path}:{line_number}: {error}") from error
            record_type = row.get("record_type")
            command_id = row.get("command_id")
            if not isinstance(command_id, int):
                raise ValueError(f"Missing numeric command_id in {path}:{line_number}")
            if record_type == "function_creation_command_started":
                if (parent_invocation_ids is not None and
                        row.get("parent_invocation_id") not in parent_invocation_ids):
                    ignored_command_ids.add(command_id)
                    continue
                if command_id in commands:
                    raise ValueError(f"Duplicate function-creation command start #{command_id} in {path}:{line_number}")
                commands[command_id] = {
                    "start": row,
                    "decisions": [],
                    "targets": [],
                    "mutations": [],
                    "finish": None,
                }
                order.append(command_id)
            elif record_type == "function_creation_command_decision":
                if command_id in ignored_command_ids:
                    continue
                if command_id not in commands:
                    raise ValueError(f"Decision row precedes command start #{command_id} in {path}:{line_number}")
                # Native emits these as supplemental scheduler diagnostics. The same candidate decisions
                # are compared against Ghidra in each analyzer's detail JSONL, where both runtimes have
                # equivalent decision records; these extra command-side rows are not a separate oracle.
                commands[command_id]["decisions"].append(row)
            elif record_type == "function_creation_command_target":
                if command_id in ignored_command_ids:
                    continue
                if command_id not in commands:
                    raise ValueError(f"Target row precedes command start #{command_id} in {path}:{line_number}")
                commands[command_id]["targets"].append(row)
            elif record_type == "function_creation_command_mutation":
                if command_id in ignored_command_ids:
                    continue
                if command_id not in commands:
                    raise ValueError(f"Mutation row precedes command start #{command_id} in {path}:{line_number}")
                commands[command_id]["mutations"].append(row)
            elif record_type == "function_creation_command_finished":
                if command_id in ignored_command_ids:
                    continue
                if command_id not in commands or commands[command_id]["finish"] is not None:
                    raise ValueError(f"Unmatched or duplicate function-creation command finish #{command_id} in {path}:{line_number}")
                commands[command_id]["finish"] = row
            else:
                raise ValueError(f"Unexpected deferred function-creation record in {path}:{line_number}: {record_type}")
    incomplete = [command_id for command_id in order if commands[command_id]["finish"] is None]
    if incomplete:
        raise ValueError(f"Unfinished function-creation commands in {path}: {incomplete[:8]}")
    return [commands[command_id] for command_id in order]


def deferred_command_output_summary(
    finish: dict[str, Any], *, include_reference_counts: bool = True
) -> Counter[tuple[str, bool, str]]:
    """Expand command output address batches into order-independent semantic mutations."""
    mutations: Counter[tuple[str, bool, str]] = Counter()
    for event in finish.get("output_events", []):
        kind = str(event.get("kind", "?"))
        if kind == "reference_added" and not include_reference_counts:
            # Full command traces compare concrete reference edges below. The aggregate event only contains source
            # counts and therefore also counts native FALL_THROUGH refs that Ghidra represents implicitly.
            continue
        removed = bool(event.get("removed", False))
        addresses = event.get("addresses", [])
        ranges = event.get("memory_ranges", [])
        if kind == "code_added" and ranges:
            # Native traces preserve each instruction's byte range; Ghidra's ProgramChangeRecord may group several
            # adjacent CodeUnits. Compare the covered bytes after merging segmentation, not a runtime-specific
            # number of mutation callbacks or address-list representation.
            parsed_ranges: list[tuple[int, int]] = []
            for address_range in ranges:
                try:
                    start = int(str(address_range["start"]), 0)
                    end = int(str(address_range["end"]), 0)
                except (KeyError, TypeError, ValueError):
                    continue
                if start <= end:
                    parsed_ranges.append((start, end))
            parsed_ranges.sort()
            merged_ranges: list[tuple[int, int]] = []
            for start, end in parsed_ranges:
                if merged_ranges and start <= merged_ranges[-1][1] + 1:
                    previous_start, previous_end = merged_ranges[-1]
                    merged_ranges[-1] = (previous_start, max(previous_end, end))
                else:
                    merged_ranges.append((start, end))
            for start, end in merged_ranges:
                mutations[(kind, removed, f"0x{start:X}-0x{end:X}")] += 1
            continue
        if addresses:
            for address in addresses:
                try:
                    address_key = f"0x{int(str(address), 0):X}"
                except (TypeError, ValueError):
                    address_key = str(address).lower()
                mutations[(kind, removed, address_key)] += 1
            continue
        if ranges:
            for address_range in ranges:
                try:
                    start = int(str(address_range["start"]), 0)
                    end = int(str(address_range["end"]), 0)
                    range_key = f"0x{start:X}-0x{end:X}"
                except (KeyError, TypeError, ValueError):
                    range_key = json.dumps(address_range, sort_keys=True, separators=(",", ":"))
                mutations[(kind, removed, range_key)] += 1
            continue
        count = int(event.get("source_event_count", 0))
        if count:
            mutations[(kind, removed, "<address-unavailable>")] += count
    return mutations


def canonical_deferred_command_mutation(row: dict[str, Any]) -> dict[str, Any]:
    """Keep the shared semantic fields and normalize reference defaults across runtimes."""
    fields = (
        "event_kind",
        "address",
        "address_end",
        "removed",
        "target",
        "reference_kind",
        "operand_index",
        "access",
        "is_external",
        "address_space",
        "target_address_space",
        "old_reference_kind",
        "new_reference_kind",
    )
    canonical = {field: row.get(field) for field in fields if field in row}
    if canonical.get("operand_index") == -1:
        # Ghidra uses -1 for references attached to a mnemonic; native has no operand index there.
        canonical["operand_index"] = None
    if canonical.get("event_kind") == "reference_added" and canonical.get("reference_kind") in {
        "FALL_THROUGH",
        "CONDITIONAL_CALL",
        "UNCONDITIONAL_CALL",
        "COMPUTED_CALL",
        "CONDITIONAL_JUMP",
        "UNCONDITIONAL_JUMP",
        "COMPUTED_JUMP",
    }:
        canonical["operand_index"] = None
    if canonical.get("event_kind") == "reference_added":
        canonical.setdefault("access", "unspecified")
    return canonical


def compare_deferred_function_creations(
    native_run: Path,
    ghidra_run: Path,
    native_parent_invocation_ids: set[int] | None = None,
    ghidra_parent_invocation_ids: set[int] | None = None,
) -> bool:
    """Compare queued function-creation command order, inputs, per-entry results, and command outcomes."""
    native_commands = deferred_commands(native_run, native_parent_invocation_ids)
    ghidra_commands = deferred_commands(ghidra_run, ghidra_parent_invocation_ids)
    print(f"DEFERRED FUNCTION-CREATION COMMANDS: native={len(native_commands)} Ghidra={len(ghidra_commands)}")
    native_decisions = sum(len(command["decisions"]) for command in native_commands)
    ghidra_decisions = sum(len(command["decisions"]) for command in ghidra_commands)
    if native_decisions or ghidra_decisions:
        print("  supplemental command-decision rows (canonical candidate decisions are compared in analyzer details): "
              f"native={native_decisions} Ghidra={ghidra_decisions}")
    policy_pairs: set[tuple[Any, ...]] = set()
    for position, (native, ghidra) in enumerate(zip_longest(native_commands, ghidra_commands), start=1):
        if native is None or ghidra is None:
            print(f"FIRST DIVERGENCE in deferred function-creation command sequence at position {position}:")
            print(f"  native: {display(native['start']) if native else '<end of run>'}")
            print(f"  Ghidra: {display(ghidra['start']) if ghidra else '<end of run>'}")
            return False
        native_start = native["start"]
        ghidra_start = ghidra["start"]
        native_input = {
            "parent_invocation_id": native_start.get("parent_invocation_id"),
            "priority": native_start.get("priority"),
            "producer": canonical_producer(native_start.get("producer")),
            "entries": native_start.get("entries"),
        }
        ghidra_input = {
            "parent_invocation_id": ghidra_start.get("parent_invocation_id"),
            "priority": ghidra_start.get("priority"),
            "producer": canonical_producer(ghidra_start.get("producer")),
            "entries": ghidra_start.get("entries"),
        }
        difference = first_difference(native_input, ghidra_input)
        if difference is not None:
            path, native_value, ghidra_value = difference
            print(f"FIRST DIVERGENCE in deferred command input at position {position}:")
            print(f"  native: #{native_start.get('command_id')} {native_start.get('producer')} parent={native_start.get('parent_invocation_id')}")
            print(f"  Ghidra: #{ghidra_start.get('command_id')} {ghidra_start.get('producer')} parent={ghidra_start.get('parent_invocation_id')}")
            print(f"  field:  {path}")
            print(f"  native: {display(native_value)}")
            print(f"  Ghidra: {display(ghidra_value)}")
            return False

        native_targets = [(row.get("entry"), row.get("outcome")) for row in native["targets"]]
        ghidra_targets = [(row.get("entry"), row.get("outcome")) for row in ghidra["targets"]]
        difference = first_difference(native_targets, ghidra_targets)
        if difference is not None:
            path, native_value, ghidra_value = difference
            print(f"FIRST DIVERGENCE in deferred command target results at command position {position}:")
            print(f"  parent={native_start.get('parent_invocation_id')} producer={native_start.get('producer')}")
            print(f"  field:  {path}")
            print(f"  native: {display(native_value)}")
            print(f"  Ghidra: {display(ghidra_value)}")
            return False

        native_finish = native["finish"]
        ghidra_finish = ghidra["finish"]
        native_counts = {key: count for key, count in native_finish.get("target_outcome_counts", {}).items() if count}
        ghidra_counts = {key: count for key, count in ghidra_finish.get("target_outcome_counts", {}).items() if count}
        native_output = (native_finish.get("outcome"), native_counts)
        ghidra_output = (ghidra_finish.get("outcome"), ghidra_counts)
        difference = first_difference(native_output, ghidra_output)
        if difference is not None:
            path, native_value, ghidra_value = difference
            print(f"FIRST DIVERGENCE in deferred command output at command position {position}:")
            print(f"  parent={native_start.get('parent_invocation_id')} producer={native_start.get('producer')}")
            print(f"  field:  {path}")
            print(f"  native: {display(native_value)}")
            print(f"  Ghidra: {display(ghidra_value)}")
            return False

        # Deferred disassembly often reports each native instruction extent while Ghidra groups adjacent CodeUnits
        # into one ProgramChangeRecord. Compare code coverage through the normalized command output summary below;
        # retain the ordered mutation stream here for references, bodies, symbols, and function lifecycle changes.
        native_detail = [
            canonical_deferred_command_mutation(row)
            for row in native["mutations"]
            if row.get("event_kind") != "code_added"
            and not (
                row.get("event_kind") == "reference_added"
                and row.get("reference_kind") == "FALL_THROUGH"
            )
        ]
        ghidra_detail = [
            canonical_deferred_command_mutation(row)
            for row in ghidra["mutations"]
            if row.get("event_kind") != "code_added"
            and not (
                row.get("event_kind") == "reference_added"
                and row.get("reference_kind") == "FALL_THROUGH"
            )
        ]
        if bool(native_detail) != bool(ghidra_detail):
            print(f"FIRST DIVERGENCE in deferred command mutation trace coverage at command position {position}:")
            print(f"  parent={native_start.get('parent_invocation_id')} producer={native_start.get('producer')}")
            print(f"  native detailed mutations: {len(native_detail)}")
            print(f"  Ghidra detailed mutations: {len(ghidra_detail)}")
            return False
        difference = first_difference(native_detail, ghidra_detail)
        if difference is not None:
            path, native_value, ghidra_value = difference
            print(f"FIRST DIVERGENCE in deferred command mutation details at command position {position}:")
            print(f"  parent={native_start.get('parent_invocation_id')} producer={native_start.get('producer')}")
            print(f"  field:  {path}")
            print(f"  native: {display(native_value)}")
            print(f"  Ghidra: {display(ghidra_value)}")
            return False

        native_name_annotations = Counter(
            (row.get("event_kind"), row.get("address"), row.get("function_name"))
            for row in native["mutations"]
            if row.get("function_name")
        )
        ghidra_name_annotations = Counter(
            (row.get("event_kind"), row.get("address"), row.get("function_name"))
            for row in ghidra["mutations"]
            if row.get("function_name")
        )
        if native_name_annotations != ghidra_name_annotations:
            print(
                f"  context-only function-name annotations differ at command position {position}; "
                "they are not part of the mutation payload:"
            )
            for label, differences in (
                ("native annotation", native_name_annotations - ghidra_name_annotations),
                ("Ghidra annotation", ghidra_name_annotations - native_name_annotations),
            ):
                for (kind, address, name), count in differences.most_common(8):
                    print(f"    {label}: count={count} kind={kind} address={address} name={name}")

        # In full mode, mutation rows carry concrete references and the exact comparison above is authoritative. In
        # compact mode there are no mutation details, so retain the weaker aggregate source-count comparison.
        compare_reference_counts = not (native["mutations"] and ghidra["mutations"])
        native_mutations = deferred_command_output_summary(
            native_finish, include_reference_counts=compare_reference_counts
        )
        ghidra_mutations = deferred_command_output_summary(
            ghidra_finish, include_reference_counts=compare_reference_counts
        )
        if native_mutations != ghidra_mutations:
            print(f"FIRST DIVERGENCE in deferred command output mutations at command position {position}:")
            print(f"  parent={native_start.get('parent_invocation_id')} producer={native_start.get('producer')}")
            for label, differences in (("native only", native_mutations - ghidra_mutations),
                                       ("Ghidra only", ghidra_mutations - native_mutations)):
                for (kind, removed, address), count in differences.most_common(12):
                    print(f"  {label}: count={count} kind={kind} removed={str(removed).lower()} address={address}")
            return False
        # These are different API controls: keep their values for diagnosis, not as parity keys.
        policy_pairs.add((native_start.get("repair_placeholders"), ghidra_start.get("find_entry_point"),
                          ghidra_start.get("recreate_function")))
    for native_repair, ghidra_find_entry, ghidra_recreate in sorted(policy_pairs, key=str):
        print(f"  command policy metadata (different API fields, not compared): native repair_placeholders="
              f"{native_repair}; Ghidra find_entry_point={ghidra_find_entry} recreate_function={ghidra_recreate}")
    if len(native_commands) == len(ghidra_commands):
        print(f"NO DIVERGENCE FOUND across {len(native_commands)} deferred function-creation commands.")
    return True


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
    all_divergences: bool,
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
    all_match = True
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
            all_match = False
            field, native_value, ghidra_value = difference
            print(f"FIRST DIVERGENCE in callback input at position {position}:")
            print(f"  native: {row_label(native_start)} priority={native_start.get('priority')}")
            print(f"  Ghidra: {row_label(ghidra_start)} priority={ghidra_start.get('priority')}")
            print(f"  field:  {field}")
            print(f"  native: {display(native_value)}")
            print(f"  Ghidra: {display(ghidra_value)}")
            if not all_divergences:
                return False
            continue

        outputs_match = compare_callback_outputs(native_start, native_finish, ghidra_start, ghidra_finish)
        if not outputs_match:
            print(f"  invocation: native #{native_start.get('invocation_id')} {native_start.get('analyzer')} | "
                  f"Ghidra #{ghidra_start.get('invocation_id')} {ghidra_start.get('analyzer')}")
        detail_matches = compare_detail_file(
            native_run, ghidra_run, native_start, ghidra_start, include_progress,
            compare_reference_edges, reference_edge_limit, compare_code_ranges, code_range_limit,
        )
        if not detail_matches:
            all_match = False
            print(f"Invocation position: {position}")
            print(f"Native analyzer: {native_start.get('analyzer')} (priority {native_start.get('priority')})")
            print(f"Ghidra analyzer: {ghidra_start.get('analyzer')} (priority {ghidra_start.get('priority')})")
        if not outputs_match:
            all_match = False
        if not all_divergences and not all_match:
            return False

    native_command_parent_ids = None
    ghidra_command_parent_ids = None
    if selected_analyzer_names or skipped_native_names:
        native_command_parent_ids = {int(start["invocation_id"]) for start, _finish in native_pairs}
        ghidra_command_parent_ids = {int(start["invocation_id"]) for start, _finish in ghidra_pairs}
    all_match = compare_deferred_function_creations(
        native_run, ghidra_run, native_command_parent_ids, ghidra_command_parent_ids,
    ) and all_match
    if all_match:
        print(f"NO DIVERGENCE FOUND across {compared} comparable analyzer callbacks.")
    else:
        print(f"DIVERGENCES FOUND across {compared} comparable analyzer callbacks.")
    print(f"  native: {native_run}")
    print(f"  Ghidra: {ghidra_run}")
    return all_match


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
            arguments.all_divergences,
        ) else 1
    except (OSError, ValueError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
