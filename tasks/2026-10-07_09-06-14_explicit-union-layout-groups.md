# Explicit Union Layout Groups

## Task Statement

Continue the active objective of completing the hypothesis-system integration plan, the required backend test plan, and the original intent recorded in `todo/hyp-system/IDEA.md`. Advance the still-open LAYOUT-04 requirement by investigating and implementing a conservative explicit representation for overlapping field alternatives as union-member groups. Preserve the rule that conflicting observations alone do not imply a C union. Add regression tests, keep the plan/progress/test ledger accurate, and validate the affected backend and frontend boundaries where they change.

The user requested completion of the entire hypothesis-system plan; this checkpoint is one bounded part of that larger active objective and does not complete the overall goal.

## Execution Timeline

- **2026-10-07 09:06:14 UTC** - Started after confirming the prior selected-field-alternative checkpoint. Read the LAYOUT-04 contract and traced aggregate payload identity and selected data-type representation.

Additional timeline milestones:

- **09:10-09:17 UTC** - Added a typed explicit union-member group to the core aggregate payload and canonical validation. Defined fail-closed overlap rules and regression coverage for valid and malformed groups.
- **09:17-09:21 UTC** - Carried the opt-in through project publication, aggregate RPC parsing/response, frontend contracts, the Hypothesis List control, and readable candidate summaries. Added bounded OTel group-count attributes at the write boundary.
- **09:21-09:25 UTC** - Ran focused C++ and frontend validation. Two RPC test attempts exposed request-diagnostic and nested-JSON fixture issues; corrected both, then the RPC filter passed.
- **09:25-09:28 UTC** - Fixed an unnecessary copied fingerprint parameter reported by clang-tidy, corrected the Webview test's summary-text matcher, reran focused frontend tests, refreshed the ledger/progress report, and completed diff checks.

## Implementation Details

### Core identity and validation

[`core/domain/type_aggregate.cppm`](../core/domain/type_aggregate.cppm) adds `TypeAggregateUnionMemberGroup` and an optional `explicit_union_member_groups` field to partial aggregate input/payload. Groups are sorted and canonicalized; the optional property is omitted for payloads without groups, preserving their existing canonical bytes and identity. New rule identifiers distinguish direct and SameType-routed explicit groups.

[`core/domain/type_aggregate_validation.cpp`](../core/domain/type_aggregate_validation.cpp) admits a group only for a partial candidate. Each group contains at least two unique members from the exact aggregate field set; a field cannot belong to multiple groups; grouped members share one starting offset; every actual overlapping pair must occur in the same explicit group. Ungrouped overlaps, cross-group overlaps, invalid offsets/widths, unknown IDs, duplicate groups, and groups on complete claims reject. These constraints prevent overlap from silently becoming a C union. The complete-aggregate fingerprint function now borrows its fingerprint by const reference, avoiding an unnecessary string copy.

[`core/tests/type_aggregate_tests.cppm`](../core/tests/type_aggregate_tests.cppm) verifies same-offset overlap succeeds only with an explicit group, group ordering and identity are deterministic, the support rule reflects the group, and malformed/incomplete groups reject.

### Project, RPC, and frontend integration

[`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) accepts selected groups only for partial publication, checks every group member is in the explicitly selected subset, forwards the typed group to core validation, and records only a bounded group count in telemetry. [`runtime/api/project_facade.cppm`](../runtime/api/project_facade.cppm) carries the request through the public runtime boundary. [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) verifies valid explicit publication and preservation of source-field eligibility.

[`runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm) parses bounded nested `unionMemberGroups`, rejects groups for complete claims and references outside selected field IDs, and returns `unionGroupCount`. [`runtime/rpc/API.md`](../runtime/rpc/API.md) documents the limits and caller-declared semantics. [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) covers invalid group shape/membership and complete-claim rejection. The native binary fixture has no positive valid same-offset pair, so positive RPC grouping is covered at the project publisher and Webview action boundaries instead.

The sibling VS Code checkout adds optional request and response fields in [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts), validates bounded responses in both RPC clients, and adds explicit user opt-in in [`webview/src/components/HypothesisListViewer.tsx`](../../re-vscode/webview/src/components/HypothesisListViewer.tsx). The UI sends one group only when the user enables grouping, reports the backend group count, and summarizes the candidate as a caller-declared union slot while retaining the partial-evidence label. Webview tests verify the exact group request and readable summary.

The integration/test plan, progress report, and test ledger were updated: [`todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [`todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [`todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), and [`runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

## Problems and Resolutions

- The first RPC test run expected the unselected-member diagnostic but the service returned the more general minimum-group-size diagnostic. The request validator had combined independent error cases; the checks were split so malformed group size and unselected membership now have actionable diagnostics.
- The second RPC test run showed that nested `JsonValue::Array` fixtures were represented as a non-array JSON value. Explicitly wrapping each nested array as `JsonValue` corrected the fixture. The third focused RPC run passed (3/3 selected CTest entries).
- The first Webview regression used an exact text query for a phrase embedded in a joined list-summary text node. A follow-up edit initially inserted the assertion into a neighboring nomination test; the next run caught this placement error. The assertion was moved to the explicit-union scenario and uses a substring matcher. The final run passed all 34 targeted tests.
- `.\tidy.bat core --check` could not parse two C++ module consumers because clang-tidy does not find the MSVC-produced `recode.core.struct_field` and `recode.core.type_aggregate` module imports. The first output also identified an unnecessary copied fingerprint parameter; it was changed to `const std::string&`. The final tidy run reports only the module-import errors. Runtime tidy succeeds while skipping module consumers.
- The first report-link audit resolved the sibling frontend path from the repository root instead of the report's `tasks/` directory and falsely reported the frontend targets missing. The audit base was corrected to the report directory; this was a validation-script path error, not a broken Markdown link.
- A separate PowerShell status-line check failed because its double-quoted search pattern interpreted Markdown backticks. Repeating the check with a literal pattern succeeded and confirmed the documented focused-test result.
- No implementation failures remained in focused core, project, RPC, or frontend tests. The native binary fixture still lacks a positive same-offset overlap pair, which remains a test-plan limitation.

## Validation

Commands were focused on changed contracts; no full project build, full CTest suite, live extension launch, RPC-agent session, or Grafana inspection was run during this checkpoint.

- `.\build.bat core --test --gtest_filter=TypeAggregate.*` - passed on two runs; the final wrapper took 26.10 seconds and CTest passed 1/1 registered entry in 0.31 seconds.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.PartialAggregateExplicitlySelectsConflictingAlternatives` - passed on two runs; the final focused CTest duration was about 0.52 seconds (wrapper about 27.5 seconds).
- `.\build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` - three runs: first two failed on test diagnostic/fixture construction; the third passed all 3 selected CTest entries in 16.51 seconds total (RPC integration case about 16.26 seconds; wrapper about 35 seconds including continuation).
- `.\format.bat core` - passed, 197 files formatted in 7.12 seconds. `.\format.bat runtime` - passed, about 9.8 seconds on the final runtime formatting pass.
- `pnpm --filter @recode/contracts build` - passed in about 2.15 seconds. Webview typecheck passed in 10.30 seconds; extension typecheck passed in 4.84 seconds.
- `pnpm --filter @recode/webview test -- hypothesisListViewer.test.tsx hypothesisGraphPresentation.test.ts rpcClient.test.ts` - four runs, two failures during test assertion matching/placement and two passes; final run passed 34/34 in 4.22 seconds Vitest time (5.07 seconds command time).
- `pnpm --filter recode-vscode test -- tests/backendClient.test.ts` - passed; the package script runs the full extension suite, 149/149 tests, 21.50 seconds test runtime (23.82 seconds command time).
- `pnpm exec prettier --check webview/tests/hypothesisListViewer.test.tsx` - passed in 0.65 seconds. `.\tidy.bat runtime --check` - passed in 13.42 seconds, analyzing two compatible translation units and skipping 204 MSVC module consumers.
- `.\tidy.bat core --check` - three attempts, all exit 1 due to the two unresolved MSVC module imports; final attempt took 8.42 seconds. The copy warning in the modified validator was resolved before the final attempt.
- `git diff --check` - passed in both backend and frontend worktrees, each under 0.4 seconds. Git emitted existing LF-to-CRLF normalization warnings for backend files; there were no whitespace errors. Prettier passed after the last test edit.

## Performance and Process Reflection

Elapsed wall-clock time was about 26 minutes 30 seconds (09:06:14-09:32:44 UTC). By estimate, about 5 minutes went to tracing aggregate/read-set boundaries, 8 minutes to core/project/RPC/Webview edits, 8 minutes to builds and test iterations, 2 minutes to plan/ledger/report updates, and 2 minutes to command startup, output inspection, and retry overhead. These rounded estimates overlap slightly because several independent checks ran concurrently.

The most expensive successful validations were the focused core wrapper (26.10 seconds) and the extension suite (23.82 seconds). The RPC filter needed three attempts because the first two failures were in the test's diagnostic expectation and JSON fixture; the Webview suite needed four attempts because the initial selector was too strict and one follow-up assertion landed in the neighboring test. Those retries were avoidable with a smaller request-shape test first and a precise patch context. Core tidy's repeated runs did not improve source validation because the MSVC `.ifc` incompatibility is toolchain-wide; after identifying the exact module-import errors, one final run confirmed the remaining limitation. Runtime tidy was run once successfully.

No agents, worktrees, rebases, blocked files, or duplicated implementation were involved. Full builds and live runtime checks were intentionally not run because the changes are bounded to aggregate validation, project/RPC serialization, and frontend DTO/UI behavior; focused tests exercise those boundaries. A positive real-binary same-offset RPC scenario still needs fixture evidence that does not currently exist.

## Final Outcome

This checkpoint implements caller-declared union-member groups for partial aggregate hypotheses through core validation, project publication, aggregate RPC, typed frontend contracts, and Hypothesis List presentation. It adds focused core, project, RPC, and Webview regression coverage and updates the test ledger/progress report. Focused tests and typechecks pass; runtime tidy and both diff checks pass. Core tidy remains limited by clang-tidy's inability to resolve the MSVC module imports. The current Hypothesis List action expresses one group containing the selected fields; adding a union group alongside unrelated fields or submitting multiple groups in one action remains a UI follow-up.

Still open for LAYOUT-04: a positive same-offset real-binary RPC fixture, complete-union freshness, selected `DataTypeDescriptor` materialization with consumer-capability checks, vector-span handling, and broader layout cases. LAYOUT-05 through LAYOUT-08, lifecycle/support-loss deltas, scheduler refresh, remaining F01-F28 requirements, and final full-plan validation are not complete. The overall integration goal remains active; this bounded checkpoint does not claim that the plan or original IDEA is fully implemented.
