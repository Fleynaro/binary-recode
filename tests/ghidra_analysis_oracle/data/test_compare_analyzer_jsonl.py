"""Focused tests for native/Ghidra analyzer trace semantic normalization."""

from __future__ import annotations

import importlib.util
import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path


MODULE_PATH = Path(__file__).with_name("compare_analyzer_jsonl.py")
SPEC = importlib.util.spec_from_file_location("compare_analyzer_jsonl", MODULE_PATH)
assert SPEC is not None and SPEC.loader is not None
COMPARATOR = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(COMPARATOR)


class CompletionOutcomeNormalizationTests(unittest.TestCase):
    def test_ghidra_success_return_without_mutations_matches_native_no_change(self) -> None:
        ghidra = {
            "record_type": "invocation_finished",
            "outcome": "completed_with_changes",
            "output_event_count": 0,
        }
        native = {
            "record_type": "invocation_finished",
            "outcome": "completed_no_changes",
            "output_event_count": 0,
        }

        self.assertEqual(COMPARATOR.normalized(ghidra), COMPARATOR.normalized(native))

    def test_invocation_stream_uses_mutation_count(self) -> None:
        row = {
            "record_type": "analyzer_invocation_finished",
            "outcome": "completed_with_changes",
            "mutation_count": 0,
            "output_events": [],
        }

        self.assertEqual(COMPARATOR.normalized(row)["outcome"], "completed_no_changes")

    def test_published_mutation_preserves_changed_outcome(self) -> None:
        row = {
            "record_type": "analyzer_invocation_finished",
            "outcome": "completed_no_changes",
            "mutation_count": 1,
            "output_events": [{"address_count": 1}],
        }

        self.assertEqual(COMPARATOR.normalized(row)["outcome"], "completed_with_changes")

    def test_failure_and_cancellation_are_not_normalized(self) -> None:
        for outcome in ("failed", "cancelled"):
            with self.subTest(outcome=outcome):
                row = {
                    "record_type": "invocation_finished",
                    "outcome": outcome,
                    "output_event_count": 0,
                }
                self.assertEqual(COMPARATOR.normalized(row)["outcome"], outcome)


class InvocationInputNormalizationTests(unittest.TestCase):
    @staticmethod
    def _range_event(ranges: list[dict[str, str]]) -> dict:
        return {
            "kind": "code_added",
            "removed": False,
            "source_event_count": 1,
            "addresses": [item["start"] for item in ranges],
            "memory_ranges": ranges,
        }

    def test_ghidra_capped_input_ranges_match_full_native_ordered_ranges(self) -> None:
        ranges = [
            {"start": f"0x{0x140001000 + index * 2:X}", "end": f"0x{0x140001000 + index * 2:X}"}
            for index in range(5_000)
        ]
        native = {
            "record_type": "analyzer_invocation_started",
            "analyzer": "Fixture Analyzer",
            "input_address_count": len(ranges),
            "input_events": [self._range_event(ranges)],
        }
        ghidra_event = self._range_event(ranges[:COMPARATOR.GHIDRA_INPUT_RANGE_SUMMARY_LIMIT])
        ghidra_event["truncated_range_count"] = len(ranges) - len(ghidra_event["memory_ranges"])
        ghidra = {
            **native,
            "input_events": [ghidra_event],
        }

        self.assertEqual(COMPARATOR.normalized(native), COMPARATOR.normalized(ghidra))

    def test_capped_input_range_total_and_prefix_remain_checked(self) -> None:
        ranges = [
            {"start": f"0x{index:X}", "end": f"0x{index:X}"}
            for index in range(5_000)
        ]
        native = {
            "record_type": "analyzer_invocation_started",
            "analyzer": "Fixture Analyzer",
            "input_address_count": len(ranges),
            "input_events": [self._range_event(ranges)],
        }
        ghidra_event = self._range_event(ranges[:COMPARATOR.GHIDRA_INPUT_RANGE_SUMMARY_LIMIT])
        ghidra_event["truncated_range_count"] = len(ranges) - len(ghidra_event["memory_ranges"]) - 1
        ghidra = {**native, "input_events": [ghidra_event]}

        difference = COMPARATOR.first_difference(COMPARATOR.normalized(native), COMPARATOR.normalized(ghidra))

        self.assertIsNotNone(difference)
        assert difference is not None
        self.assertEqual(difference[0], "$.input_events[0].total_range_count")


class SemanticMutationNormalizationTests(unittest.TestCase):
    def test_non_code_mutation_key_ignores_delivery_sequence(self) -> None:
        first = {
            "record_type": "mutation",
            "event_kind": "function_body_changed",
            "address": "0x140001000",
            "sequence": 4,
            "removed": False,
            "function_name": "entry",
            "is_external": False,
        }
        second = {**first, "sequence": 900}

        self.assertEqual(
            COMPARATOR.comparable_other_mutation_key(first),
            COMPARATOR.comparable_other_mutation_key(second),
        )

    def test_detail_order_and_mutation_ordinal_are_nonsemantic_fields(self) -> None:
        first = {
            "record_type": "mutation",
            "sequence": 3,
            "mutation_sequence": 108,
            "event_kind": "function_body_changed",
            "address": "0x140001000",
        }
        second = {**first, "sequence": 17, "mutation_sequence": 9901}

        self.assertEqual(COMPARATOR.normalized(first), COMPARATOR.normalized(second))

    def test_non_code_mutation_key_keeps_semantic_function_facts(self) -> None:
        first = {
            "record_type": "mutation",
            "event_kind": "function_body_changed",
            "address": "0x140001000",
            "function_name": "entry",
        }
        second = {**first, "function_name": "different_entry"}

        self.assertNotEqual(
            COMPARATOR.comparable_other_mutation_key(first),
            COMPARATOR.comparable_other_mutation_key(second),
        )

    def test_code_and_reference_mutations_use_specialized_comparisons(self) -> None:
        for event_kind in ("code_added", "reference_added"):
            with self.subTest(event_kind=event_kind):
                row = {"record_type": "mutation", "event_kind": event_kind}
                self.assertIsNone(COMPARATOR.comparable_other_mutation_key(row))

    def test_detail_stream_does_not_zip_representation_dependent_mutation_rows(self) -> None:
        rows = [
            {"record_type": "invocation_started"},
            {"record_type": "disassembly_block_start", "phase": "code_map", "address": "0x1000"},
            {"record_type": "mutation", "event_kind": "code_added"},
            {"record_type": "mutation", "event_kind": "reference_added"},
            {"record_type": "mutation", "event_kind": "function_added"},
            {"record_type": "entry_point_seed_decision", "reason": "code_label_in_new_memory"},
            {"record_type": "no_return_call_flow_change", "call_site": "0x1010"},
            {"record_type": "no_return_flow_repair_plan", "start_addresses": ["0x1020"]},
            {"record_type": "no_return_flow_repair_clear_result", "cleared_address_count": 3},
            {"record_type": "no_return_flow_repair_pass_summary", "pass": 1},
            {"record_type": "invocation_finished"},
        ]
        with tempfile.TemporaryDirectory() as temporary_directory:
            path = Path(temporary_directory) / "detail.jsonl"
            path.write_text("".join(json.dumps(row) + "\n" for row in rows), encoding="utf-8")
            actual = [row["record_type"] for row in COMPARATOR.detail_rows(path, include_progress=False)]

        self.assertEqual(actual, ["invocation_started", "invocation_finished"])

    def test_disassembly_block_markers_are_reported_as_ghidra_only_diagnostics(self) -> None:
        rows = [
            {"record_type": "disassembly_block_start", "phase": "code_map", "address": "0x1000"},
            {"record_type": "disassembly_block_start", "phase": "code_map", "address": "0x1005"},
            {"record_type": "disassembly_block_start", "phase": "do_now", "address": "0x2000"},
        ]
        with tempfile.TemporaryDirectory() as temporary_directory:
            path = Path(temporary_directory) / "detail.jsonl"
            path.write_text("".join(json.dumps(row) + "\n" for row in rows), encoding="utf-8")
            actual = COMPARATOR.ghidra_disassembly_block_marker_summary(path)

        self.assertEqual(actual, {"code_map": 2, "do_now": 1})


class CallbackOutputComparisonTests(unittest.TestCase):
    def test_code_and_reference_summary_shapes_are_checked_by_detail_comparators(self) -> None:
        native_start = {"artifacts_before": {"instructions": 0, "functions": 1}}
        ghidra_start = {"artifacts_before": {"instructions": 0, "functions": 1}}
        native_finish = {
            "output_events": [
                {"kind": "code_added", "removed": False, "source_event_count": 3, "addresses": ["a", "b", "c"]},
                {"kind": "reference_added", "removed": False, "source_event_count": 5, "addresses": ["a", "b"]},
            ],
            "artifacts_after": {"instructions": 3, "functions": 1},
        }
        ghidra_finish = {
            "output_events": [
                {"kind": "code_added", "removed": False, "source_event_count": 1, "addresses": ["a"]},
                {"kind": "reference_added", "removed": False, "source_event_count": 2, "addresses": ["x", "y"]},
            ],
            "artifacts_after": {"instructions": 3, "functions": 1},
        }

        with contextlib.redirect_stdout(io.StringIO()):
            matches = COMPARATOR.compare_callback_outputs(
                native_start, native_finish, ghidra_start, ghidra_finish,
            )

        self.assertTrue(matches)

    def test_other_callback_output_families_remain_compared(self) -> None:
        start = {"artifacts_before": {"functions": 1}}
        native_finish = {
            "output_events": [{"kind": "function_added", "removed": False, "source_event_count": 1,
                               "addresses": ["0x1000"]}],
            "artifacts_after": {"functions": 2},
        }
        ghidra_finish = {
            "output_events": [{"kind": "function_added", "removed": False, "source_event_count": 0,
                               "addresses": []}],
            "artifacts_after": {"functions": 1},
        }

        with contextlib.redirect_stdout(io.StringIO()):
            matches = COMPARATOR.compare_callback_outputs(start, native_finish, start, ghidra_finish)

        self.assertFalse(matches)

    def test_ignores_truncated_summary_addresses_and_incomparable_symbol_totals(self) -> None:
        native_start = {"artifacts_before": {"functions": 10, "symbols": 0}}
        ghidra_start = {"artifacts_before": {"functions": 10, "symbols": 85_699}}
        native_finish = {
            "output_events": [{
                "kind": "function_body_changed",
                "removed": False,
                "source_event_count": 88_226,
                "addresses": [f"0x{index:X}" for index in range(88_226)],
            }],
            "artifacts_after": {"functions": 10, "symbols": 0},
        }
        ghidra_finish = {
            "output_events": [{
                "kind": "function_body_changed",
                "removed": False,
                "source_event_count": 88_226,
                "addresses": [f"0x{index:X}" for index in range(16_384)],
            }],
            "artifacts_after": {"functions": 10, "symbols": 88_806},
        }

        with contextlib.redirect_stdout(io.StringIO()):
            matches = COMPARATOR.compare_callback_outputs(
                native_start, native_finish, ghidra_start, ghidra_finish,
            )

        self.assertTrue(matches)


class DetailedMutationComparisonTests(unittest.TestCase):
    def _compare(self, native_mutations: list[dict], ghidra_mutations: list[dict]) -> tuple[bool, str]:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            native_run = root / "native"
            ghidra_run = root / "ghidra"
            (native_run / "details").mkdir(parents=True)
            (ghidra_run / "details").mkdir(parents=True)
            native_path = native_run / "details" / "trace.jsonl"
            ghidra_path = ghidra_run / "details" / "trace.jsonl"
            native_path.write_text(
                "".join(json.dumps(row) + "\n" for row in native_mutations), encoding="utf-8",
            )
            ghidra_path.write_text(
                "".join(json.dumps(row) + "\n" for row in ghidra_mutations), encoding="utf-8",
            )
            start = {"analyzer": "Fixture Analyzer", "detail_file": "details/trace.jsonl"}
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                matched = COMPARATOR.compare_detail_file(
                    native_run, ghidra_run, start, start, False, True, 1000, True, 1000,
                )
            return matched, output.getvalue()

    def test_reference_edge_mutations_are_compared_from_raw_rows(self) -> None:
        native = [{
            "record_type": "mutation",
            "event_kind": "reference_added",
            "address": "0x1000",
            "target": "0x2000",
            "reference_kind": "UNCONDITIONAL_CALL",
            "access": "unspecified",
            "removed": False,
        }]
        ghidra = [{**native[0], "target": "0x3000"}]

        matched, output = self._compare(native, ghidra)

        self.assertFalse(matched)
        self.assertIn("REFERENCE EDGE MULTISET COMPARISON", output)
        self.assertIn("match=false", output)
        self.assertIn("0x1000->0x2000", output)
        self.assertIn("0x1000->0x3000", output)

    def test_code_byte_comparison_reads_mutations_and_ignores_range_segmentation(self) -> None:
        native = [{
            "record_type": "mutation",
            "event_kind": "code_added",
            "address": "0x1000",
            "address_end": "0x100F",
            "removed": False,
        }]
        ghidra = [
            {**native[0], "address_end": "0x1007"},
            {**native[0], "address": "0x1008", "address_end": "0x100F"},
        ]

        matched, output = self._compare(native, ghidra)

        self.assertTrue(matched)
        self.assertIn("rows=1/2", output)
        self.assertIn("merged_ranges=1/1", output)
        self.assertIn("bytes=16/16", output)

    def test_code_byte_comparison_detects_missing_coverage(self) -> None:
        native = [{
            "record_type": "mutation",
            "event_kind": "code_added",
            "address": "0x1000",
            "address_end": "0x100F",
            "removed": True,
        }]
        ghidra = [{**native[0], "address_end": "0x100E"}]

        matched, output = self._compare(native, ghidra)

        self.assertFalse(matched)
        self.assertIn("removed: rows=1/1", output)
        self.assertIn("bytes=16/15", output)


class NonReturningFlowChangeOrderTests(unittest.TestCase):
    def _compare(self, native_rows: list[dict], ghidra_rows: list[dict]) -> tuple[bool | None, str]:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            native_path = root / "native.jsonl"
            ghidra_path = root / "ghidra.jsonl"
            native_path.write_text("".join(json.dumps(row) + "\n" for row in native_rows), encoding="utf-8")
            ghidra_path.write_text("".join(json.dumps(row) + "\n" for row in ghidra_rows), encoding="utf-8")
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                matched = COMPARATOR.compare_no_return_flow_change_order(native_path, ghidra_path)
            return matched, output.getvalue()

    def test_matches_native_flow_mutations_to_ghidra_synchronous_actions(self) -> None:
        native = [
            {"record_type": "mutation", "event_kind": "flow_changed", "address": "0x1010"},
            {"record_type": "mutation", "event_kind": "flow_changed", "address": "0x1020"},
        ]
        ghidra = [
            {"record_type": "no_return_call_flow_change", "call_site": "0x1010"},
            {"record_type": "no_return_call_flow_change", "call_site": "0x1020"},
        ]

        matched, output = self._compare(native, ghidra)

        self.assertTrue(matched)
        self.assertIn("actions: native=2 Ghidra=2", output)
        self.assertIn("match=true", output)

    def test_reports_the_first_ordered_call_flow_difference(self) -> None:
        native = [
            {"record_type": "mutation", "event_kind": "flow_changed", "address": "0x1010"},
            {"record_type": "mutation", "event_kind": "flow_changed", "address": "0x1020"},
        ]
        ghidra = [
            {"record_type": "no_return_call_flow_change", "call_site": "0x1020"},
            {"record_type": "no_return_call_flow_change", "call_site": "0x1010"},
        ]

        matched, output = self._compare(native, ghidra)

        self.assertFalse(matched)
        self.assertIn("first order difference at action #1: native=0x1010 Ghidra=0x1020", output)

    def test_marks_legacy_ghidra_trace_without_synchronous_rows_unavailable(self) -> None:
        native = [{"record_type": "mutation", "event_kind": "flow_changed", "address": "0x1010"}]

        matched, output = self._compare(native, [])

        self.assertIsNone(matched)
        self.assertIn("unavailable", output)


class CandidateDecisionComparisonTests(unittest.TestCase):
    def test_no_outgoing_reference_rows_are_preserved_as_diagnostics(self) -> None:
        row = {
            "record_type": "function_candidate_decision",
            "producer": "Subroutine References",
            "entry": "0x140001006",
            "outcome": "rejected",
            "reason": "changed_source_has_no_outgoing_references",
            "source_address": "140001006",
            "outgoing_reference_count": "0",
        }

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            native_path.write_text(json.dumps(row) + "\n", encoding="utf-8")

            decisions, ordered, diagnostics, overflowed = COMPARATOR.candidate_decision_summary(native_path)

        self.assertEqual(dict(decisions), {})
        self.assertEqual(ordered, [])
        self.assertEqual(diagnostics["changed_source_has_no_outgoing_references"], 1)
        self.assertFalse(overflowed)

    def test_existing_function_pattern_action_is_reported_as_explanatory_detail(self) -> None:
        row = {
            "record_type": "function_candidate_decision",
            "producer": "Function Start Search",
            "entry": "0x14000B440",
            "outcome": "accepted",
            "reason": "pattern_action_targets_existing_function",
        }

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            native_path.write_text(json.dumps(row) + "\n", encoding="utf-8")

            decisions, ordered, diagnostics, overflowed = COMPARATOR.candidate_decision_summary(native_path)

        self.assertEqual(dict(decisions), {})
        self.assertEqual(ordered, [])
        self.assertEqual(diagnostics["pattern_action_targets_existing_function"], 1)
        self.assertFalse(overflowed)

    def test_candidate_decision_identity_includes_causal_source_address(self) -> None:
        native = {
            "record_type": "function_candidate_decision",
            "producer": "Shared Return Calls",
            "entry": "0x140003A60",
            "outcome": "scheduled",
            "reason": "shared_return_contiguous_target_queued_for_function_creation",
            "source_address": "14000b504",
        }
        ghidra = {**native, "source_address": "14000b51e"}

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            ghidra_path = Path(temporary_directory) / "ghidra.jsonl"
            native_path.write_text(json.dumps(native) + "\n", encoding="utf-8")
            ghidra_path.write_text(json.dumps(ghidra) + "\n", encoding="utf-8")

            native_decisions = COMPARATOR.candidate_decision_summary(native_path)[0]
            ghidra_decisions = COMPARATOR.candidate_decision_summary(ghidra_path)[0]

        self.assertNotEqual(native_decisions, ghidra_decisions)

    def test_candidate_decision_identity_preserves_shared_source_address(self) -> None:
        row = {
            "record_type": "function_candidate_decision",
            "producer": "Shared Return Calls",
            "entry": "0x140003A60",
            "outcome": "scheduled",
            "reason": "shared_return_contiguous_target_queued_for_function_creation",
            "source_address": "14000b504",
            "reference_type": "UNCONDITIONAL_JUMP",
        }

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            ghidra_path = Path(temporary_directory) / "ghidra.jsonl"
            native_path.write_text(json.dumps(row) + "\n", encoding="utf-8")
            ghidra_path.write_text(json.dumps(row) + "\n", encoding="utf-8")

            native_decisions = COMPARATOR.candidate_decision_summary(native_path)[0]
            ghidra_decisions = COMPARATOR.candidate_decision_summary(ghidra_path)[0]

        self.assertEqual(native_decisions, ghidra_decisions)

    def test_candidate_decision_identity_includes_analyzer_phase(self) -> None:
        row = {
            "record_type": "function_candidate_decision",
            "producer": "Disassemble Entry Points",
            "entry": "0x140001000",
            "outcome": "rejected",
            "reason": "entry_already_owned_by_function",
            "phase": "code_map",
        }

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            ghidra_path = Path(temporary_directory) / "ghidra.jsonl"
            native_path.write_text(json.dumps(row) + "\n", encoding="utf-8")
            ghidra_path.write_text(json.dumps({**row, "phase": "placeholder"}) + "\n", encoding="utf-8")

            native_decisions = COMPARATOR.candidate_decision_summary(native_path)[0]
            ghidra_decisions = COMPARATOR.candidate_decision_summary(ghidra_path)[0]

        self.assertNotEqual(native_decisions, ghidra_decisions)

    def test_generic_function_creation_hooks_remain_visible_but_are_not_canonical_decisions(self) -> None:
        rows = [
            {
                "record_type": "function_candidate_decision",
                "producer": "Disassemble Entry Points",
                "entry": "0x140001000",
                "outcome": "observed",
                "reason": reason,
            }
            for reason in ("function_creation_requested", "function_body_committed")
        ]

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            native_path.write_text("\n".join(map(json.dumps, rows)) + "\n", encoding="utf-8")

            decisions, ordered, diagnostics, overflowed = COMPARATOR.candidate_decision_summary(native_path)

        self.assertEqual(dict(decisions), {})
        self.assertEqual(ordered, [])
        self.assertEqual(diagnostics["function_creation_requested"], 1)
        self.assertEqual(diagnostics["function_body_committed"], 1)
        self.assertFalse(overflowed)


class EntryPointSeedDecisionComparisonTests(unittest.TestCase):
    def test_seed_decisions_compare_address_stage_outcome_and_reason_in_order(self) -> None:
        discovery = {
            "record_type": "entry_point_seed_decision",
            "entry": "0x140001000",
            "stage": "discovery",
            "outcome": "added_to_do_now",
            "reason": "code_label_in_new_memory",
            "primary_symbol_source": "IMPORTED",
        }
        validation = {
            "record_type": "entry_point_seed_decision",
            "entry": "0x140001000",
            "stage": "validation",
            "outcome": "skipped",
            "reason": "entry_already_defined_before_seed_disassembly",
        }

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            ghidra_path = Path(temporary_directory) / "ghidra.jsonl"
            native_path.write_text("\n".join(map(json.dumps, (discovery, validation))) + "\n", encoding="utf-8")
            ghidra_path.write_text("\n".join(map(json.dumps, (discovery, validation))) + "\n", encoding="utf-8")

            native_summary = COMPARATOR.entry_point_seed_decision_summary(native_path)
            ghidra_summary = COMPARATOR.entry_point_seed_decision_summary(ghidra_path)

        self.assertEqual(native_summary[0], ghidra_summary[0])
        self.assertEqual(native_summary[1], ghidra_summary[1])
        self.assertFalse(native_summary[2])

    def test_seed_decision_identity_keeps_validation_reason(self) -> None:
        native = {
            "record_type": "entry_point_seed_decision",
            "entry": "0x140001000",
            "stage": "validation",
            "outcome": "skipped",
            "reason": "entry_already_defined_before_seed_disassembly",
        }

        with tempfile.TemporaryDirectory() as temporary_directory:
            native_path = Path(temporary_directory) / "native.jsonl"
            ghidra_path = Path(temporary_directory) / "ghidra.jsonl"
            native_path.write_text(json.dumps(native) + "\n", encoding="utf-8")
            ghidra_path.write_text(json.dumps({**native, "reason": "pseudo_subroutine_valid"}) + "\n",
                                   encoding="utf-8")

            native_summary = COMPARATOR.entry_point_seed_decision_summary(native_path)[0]
            ghidra_summary = COMPARATOR.entry_point_seed_decision_summary(ghidra_path)[0]

        self.assertNotEqual(native_summary, ghidra_summary)


class DeferredFunctionCommandComparisonTests(unittest.TestCase):
    def _compare(
        self,
        native_events: list[dict],
        ghidra_events: list[dict],
        native_decisions: list[dict] | None = None,
        native_mutations: list[dict] | None = None,
        ghidra_mutations: list[dict] | None = None,
    ) -> tuple[bool, str]:
        def records(
            command_id: int,
            output_events: list[dict],
            decisions: list[dict] | None = None,
            mutations: list[dict] | None = None,
        ) -> list[dict]:
            rows = [
                {
                    "record_type": "function_creation_command_started",
                    "command_id": command_id,
                    "parent_invocation_id": 7,
                    "priority": 201,
                    "producer": "Subroutine References",
                    "entries": ["0x1000"],
                    "repair_placeholders": True,
                    "find_entry_point": False,
                    "recreate_function": False,
                },
            ]
            rows.extend(
                {"record_type": "function_creation_command_decision", "command_id": command_id, **decision}
                for decision in decisions or []
            )
            rows.extend(
                {
                    "record_type": "function_creation_command_mutation",
                    "command_id": command_id,
                    **mutation,
                }
                for mutation in mutations or []
            )
            rows.extend([
                {
                    "record_type": "function_creation_command_target",
                    "command_id": command_id,
                    "entry": "0x1000",
                    "outcome": "created",
                },
                {
                    "record_type": "function_creation_command_finished",
                    "command_id": command_id,
                    "parent_invocation_id": 7,
                    "outcome": "created_or_repaired",
                    "target_outcome_counts": {"created": 1},
                    "output_events": output_events,
                },
            ])
            return rows

        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            native_run = root / "native"
            ghidra_run = root / "ghidra"
            native_run.mkdir()
            ghidra_run.mkdir()
            for path, command_id, events, decisions, mutations in (
                (native_run, 11, native_events, native_decisions, native_mutations),
                (ghidra_run, 1, ghidra_events, None, ghidra_mutations),
            ):
                rows = records(command_id, events, decisions, mutations)
                (path / "deferred-function-creations.jsonl").write_text(
                    "".join(json.dumps(row) + "\n" for row in rows), encoding="utf-8",
                )
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                matched = COMPARATOR.compare_deferred_function_creations(native_run, ghidra_run)
            return matched, output.getvalue()

    def test_command_output_address_difference_is_reported(self) -> None:
        native = [{"kind": "function_added", "removed": False, "addresses": ["0x1000"]}]
        ghidra = [
            {"kind": "function_added", "removed": False, "addresses": ["0x1000"]},
            {"kind": "function_name_changed", "removed": False, "addresses": ["0x1000"]},
        ]

        matched, output = self._compare(native, ghidra)

        self.assertFalse(matched)
        self.assertIn("deferred command output mutations", output)
        self.assertIn("function_name_changed", output)
        self.assertIn("0x1000", output)

    def test_command_output_event_order_is_ignored_when_mutations_match(self) -> None:
        native = [
            {"kind": "function_added", "removed": False, "addresses": ["0x1000"], "sequence": 1},
            {"kind": "symbol_added", "removed": False, "addresses": ["0x1000"], "sequence": 2},
        ]
        ghidra = [
            {"kind": "symbol_added", "removed": False, "addresses": ["0x1000"], "sequence": 20},
            {"kind": "function_added", "removed": False, "addresses": ["0x1000"], "sequence": 10},
        ]

        matched, output = self._compare(native, ghidra)

        self.assertTrue(matched)
        self.assertIn("NO DIVERGENCE FOUND across 1 deferred function-creation commands", output)

    def test_code_added_compares_byte_coverage_across_different_range_grouping(self) -> None:
        native = [{
            "kind": "code_added",
            "removed": False,
            "addresses": ["0x1000", "0x1002", "0x1003"],
            "memory_ranges": [
                {"start": "0x1000", "end": "0x1001"},
                {"start": "0x1002", "end": "0x1002"},
                {"start": "0x1003", "end": "0x1005"},
            ],
        }]
        ghidra = [{
            "kind": "code_added",
            "removed": False,
            "addresses": ["0x1000"],
            "memory_ranges": [{"start": "0x1000", "end": "0x1005"}],
        }]

        matched, output = self._compare(native, ghidra)

        self.assertTrue(matched)
        self.assertIn("NO DIVERGENCE FOUND across 1 deferred function-creation commands", output)

    def test_command_code_detail_uses_normalized_coverage_instead_of_row_segmentation(self) -> None:
        native = [{
            "kind": "code_added",
            "removed": False,
            "addresses": ["0x1000", "0x1002"],
            "memory_ranges": [
                {"start": "0x1000", "end": "0x1001"},
                {"start": "0x1002", "end": "0x1003"},
            ],
        }]
        ghidra = [{
            "kind": "code_added",
            "removed": False,
            "addresses": ["0x1000"],
            "memory_ranges": [{"start": "0x1000", "end": "0x1003"}],
        }]
        native_details = [
            {"event_kind": "code_added", "address": "0x1000", "address_end": "0x1001"},
            {"event_kind": "code_added", "address": "0x1002", "address_end": "0x1003"},
        ]
        ghidra_details = [{"event_kind": "code_added", "address": "0x1000", "address_end": "0x1003"}]

        matched, output = self._compare(
            native,
            ghidra,
            native_mutations=native_details,
            ghidra_mutations=ghidra_details,
        )

        self.assertTrue(matched)
        self.assertIn("NO DIVERGENCE FOUND across 1 deferred function-creation commands", output)

    def test_command_reference_detail_ignores_implicit_native_fallthrough_edges(self) -> None:
        native = [{
            "kind": "reference_added",
            "removed": False,
            "source_event_count": 2,
            "addresses": ["0x1000", "0x1000"],
        }]
        ghidra = [{
            "kind": "reference_added",
            "removed": False,
            "source_event_count": 1,
            "addresses": ["0x1000"],
        }]
        native_details = [
            {
                "event_kind": "reference_added",
                "address": "0x1000",
                "target": "0x2000",
                "reference_kind": "UNCONDITIONAL_CALL",
                "operand_index": None,
            },
            {
                "event_kind": "reference_added",
                "address": "0x1000",
                "target": "0x1005",
                "reference_kind": "FALL_THROUGH",
                "operand_index": None,
            },
        ]
        ghidra_details = [{
            "event_kind": "reference_added",
            "address": "0x1000",
            "target": "0x2000",
            "reference_kind": "UNCONDITIONAL_CALL",
            "operand_index": 0,
        }]

        matched, output = self._compare(
            native,
            ghidra,
            native_mutations=native_details,
            ghidra_mutations=ghidra_details,
        )

        self.assertTrue(matched)
        self.assertIn("NO DIVERGENCE FOUND across 1 deferred function-creation commands", output)

    def test_code_added_byte_coverage_difference_is_reported(self) -> None:
        native = [{
            "kind": "code_added",
            "removed": False,
            "memory_ranges": [{"start": "0x1000", "end": "0x1005"}],
        }]
        ghidra = [{
            "kind": "code_added",
            "removed": False,
            "memory_ranges": [{"start": "0x1000", "end": "0x1004"}],
        }]

        matched, output = self._compare(native, ghidra)

        self.assertFalse(matched)
        self.assertIn("deferred command output mutations", output)
        self.assertIn("0x1000-0x1005", output)
        self.assertIn("0x1000-0x1004", output)

    def test_supplemental_command_decision_rows_do_not_break_lifecycle_comparison(self) -> None:
        decisions = [
            {
                "parent_invocation_id": 7,
                "entry": "0x1000",
                "producer": "Subroutine References",
                "outcome": "accepted",
                "reason": "function_body_committed",
            },
        ]

        matched, output = self._compare([], [], native_decisions=decisions)

        self.assertTrue(matched)
        self.assertIn("supplemental command-decision rows", output)
        self.assertIn("native=1 Ghidra=0", output)

    def test_command_mutation_details_ignore_runtime_sequence_and_ghidra_only_fields(self) -> None:
        native = [{
            "mutation_sequence": 7,
            "event_kind": "reference_added",
            "address": "0x1000",
            "target": "0x2000",
            "reference_kind": "UNCONDITIONAL_CALL",
            "operand_index": None,
        }]
        ghidra = [{
            "mutation_sequence": 71,
            "event_kind": "reference_added",
            "address": "0x1000",
            "target": "0x2000",
            "reference_kind": "UNCONDITIONAL_CALL",
            "ghidra_reference_kind": "UNCONDITIONAL_CALL",
            "operand_index": -1,
            "reference_source": "ANALYSIS",
        }]

        matched, output = self._compare([], [], native_mutations=native, ghidra_mutations=ghidra)

        self.assertTrue(matched)
        self.assertIn("NO DIVERGENCE FOUND across 1 deferred function-creation commands", output)

    def test_command_mutation_target_difference_reports_first_detailed_edge(self) -> None:
        native = [{
            "mutation_sequence": 7,
            "event_kind": "reference_added",
            "address": "0x1000",
            "target": "0x2000",
            "reference_kind": "UNCONDITIONAL_CALL",
            "operand_index": None,
        }]
        ghidra = [{
            "mutation_sequence": 71,
            "event_kind": "reference_added",
            "address": "0x1000",
            "target": "0x2001",
            "reference_kind": "UNCONDITIONAL_CALL",
            "operand_index": -1,
        }]

        matched, output = self._compare([], [], native_mutations=native, ghidra_mutations=ghidra)

        self.assertFalse(matched)
        self.assertIn("deferred command mutation details", output)
        self.assertIn("0x2000", output)
        self.assertIn("0x2001", output)

    def test_missing_command_mutation_detail_coverage_is_reported(self) -> None:
        native = [{
            "mutation_sequence": 7,
            "event_kind": "function_added",
            "address": "0x1000",
            "removed": False,
        }]

        matched, output = self._compare([], [], native_mutations=native)

        self.assertFalse(matched)
        self.assertIn("mutation trace coverage", output)

    def test_command_context_function_names_are_reported_as_annotations(self) -> None:
        native = [{
            "event_kind": "function_body_changed",
            "address": "0x1000",
            "function_name": "FUN_1000",
        }]
        ghidra = [{
            "event_kind": "function_body_changed",
            "address": "0x1000",
            "function_name": "entry",
        }]

        matched, output = self._compare([], [], native_mutations=native, ghidra_mutations=ghidra)

        self.assertTrue(matched)
        self.assertIn("context-only function-name annotations differ", output)
        self.assertIn("FUN_1000", output)
        self.assertIn("entry", output)

    def test_selected_analyzer_comparison_filters_deferred_commands_by_parent_invocation(self) -> None:
        def command_rows(command_id: int, parent_invocation_id: int) -> list[dict]:
            return [
                {
                    "record_type": "function_creation_command_started",
                    "command_id": command_id,
                    "parent_invocation_id": parent_invocation_id,
                    "priority": 201,
                    "producer": "Disassemble Entry Points",
                    "entries": ["0x1000"],
                },
                {
                    "record_type": "function_creation_command_target",
                    "command_id": command_id,
                    "entry": "0x1000",
                    "outcome": "created",
                },
                {
                    "record_type": "function_creation_command_finished",
                    "command_id": command_id,
                    "parent_invocation_id": parent_invocation_id,
                    "outcome": "created_or_repaired",
                    "target_outcome_counts": {"created": 1},
                    "output_events": [],
                },
            ]

        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            native_run = root / "native"
            ghidra_run = root / "ghidra"
            native_run.mkdir()
            ghidra_run.mkdir()
            native_rows = command_rows(1, 7)
            ghidra_rows = command_rows(10, 7) + command_rows(11, 99)
            for run, rows in ((native_run, native_rows), (ghidra_run, ghidra_rows)):
                (run / "deferred-function-creations.jsonl").write_text(
                    "".join(json.dumps(row) + "\n" for row in rows), encoding="utf-8",
                )

            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                matched = COMPARATOR.compare_deferred_function_creations(
                    native_run, ghidra_run,
                    native_parent_invocation_ids={7}, ghidra_parent_invocation_ids={7},
                )

        self.assertTrue(matched)
        self.assertIn("DEFERRED FUNCTION-CREATION COMMANDS: native=1 Ghidra=1", output.getvalue())
        self.assertIn("NO DIVERGENCE FOUND across 1 deferred function-creation commands", output.getvalue())


if __name__ == "__main__":
    unittest.main()
