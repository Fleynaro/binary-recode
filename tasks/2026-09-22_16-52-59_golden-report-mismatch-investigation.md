# Execution Report: Golden Report Mismatch Investigation

## Task Statement

Investigate why the final full backend test run reported one independent golden Markdown mismatch in `architecture_end_to_end_tests`, explain the root cause clearly, and do not modify the golden baseline unless the difference is proven to represent a logic regression.

## Execution Timeline

- **2026-09-22 16:52:59 UTC:** Started the investigation from the backend checkout after the user asked why the golden report differed.
- **2026-09-22 16:54 UTC (estimated):** Compared the generated report with the checked-in baseline and found six sampled `FunctionStateChanged` payload rows with changed field order and an added `has_signature` field.
- **2026-09-22 16:55 UTC (estimated):** Traced the change to commit `1b0c24f`, which added function-signature event serialization after the baseline's last refresh in commit `d625b4c`.

## Implementation Details

Investigation only; no implementation changes were made. The mismatch is caused by an intentionally newer event serialization contract whose golden baseline was not refreshed.

## Problems and Resolutions

- The test compares generated Markdown byte-for-byte in [`tests/integration/report_generator.cppm`](../tests/integration/report_generator.cppm:747), so a valid event-schema evolution fails until its golden report is deliberately regenerated.
- The generated report differs only in sampled `FunctionStateChanged` payloads: current output includes `end`, `entry`, `has_signature`, `id`, `name`, and `space` in canonical sorted order, while the baseline contains the older `id`, `space`, `entry`, `name`, `end`, and `status` representation.
- The source history confirms the baseline is stale: [`core/events/function_events.cppm`](../core/events/function_events.cppm) gained `has_signature` and signature serialization in commit `1b0c24f` after the report was refreshed by `d625b4c`.

## Validation

- `git log --oneline -- core/events/function_events.cppm tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md`: confirmed the serializer change and older baseline update dates.
- `git diff --no-index --unified=1 tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md <generated-report>`: confirmed six sampled rows differ and no typedef-related content differs.
- `Grep`/`Read` inspection of [`core/events/function_events.cppm`](../core/events/function_events.cppm), [`tests/integration/report_generator.cppm`](../tests/integration/report_generator.cppm), and [`tests/integration/README.md`](../tests/integration/README.md): confirmed map-based canonical encoding and byte-for-byte golden comparison.

## Performance and Process Reflection

- **Total wall-clock duration:** Approximately 4 minutes, from 16:52:59 UTC to 16:56 UTC (estimated).
- **Investigation and validation time:** Approximately 4 minutes; no build or test rerun was necessary because the prior generated-versus-baseline diff and source history directly identify the cause.
- **Process reflection:** The existing report instructions correctly required inspecting the generated diff before changing the baseline; history lookup was the fastest way to distinguish stale expected output from runtime behavior regression.

## Final Outcome

- Root cause: commit `1b0c24f` added `has_signature` and function-signature fields to `FunctionStateChanged` event payloads, and `encode_fields` emits the map in canonical key order. The checked-in Markdown baseline was last refreshed by `d625b4c` before that schema change.
- Impact: only the golden integration test fails; runtime behavior and the typedef workflow are unaffected.
- Resolution for this task: no baseline change was made because the user asked for an explanation and the mismatch is outside the typedef change. If desired separately, regenerate [`tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md`](../tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md) deliberately and rerun the integration test.
