# Snapshot Lifecycle Documentation

## Task Statement

Create a detailed English Markdown document under the repository's docs directory. Explain, in plain language, the full algorithm for creating function snapshots from TTD traces in services/debugger/win_ttd/analysis and then using those snapshots to test the compiled edited function through sdk/patch. Begin with the concept that observed executions of the researched application provide concrete test data for a reimplementation. Describe the two stages separately. Explain input injection, output comparison, mock calls, global variables, the snapshot JSON schema, and interesting and boundary cases. Before writing the guide, study the implementation and prior edge-case reports under tasks. This is a documentation-only task; no runtime change was requested.

## Execution Timeline

- 2026-10-05 10:44:38 UTC — Started the task and created this report before inspecting implementation.
- 2026-10-05 10:44-10:53 UTC — Found that the requested snapshot code is in an existing feature worktree rather than the initial checkout. Moved this report into that same worktree before continuing.
- 2026-10-05 10:53-11:02 UTC (approximate) — Reviewed the portable schema/contract, TTD extractor, proof, replay and JSON modules, SDK context/runtime, RPC API, module READMEs, tests, and prior edge-case task reports.
- 2026-10-05 11:02-11:07 UTC (approximate) — Wrote the guide, added call-return and register-save edge cases, and checked links, whitespace, line endings, and final worktree status.
- 2026-10-05 11:13:41 UTC — Fixed percent-escape artifacts at chunk boundaries in both new Markdown files, then reran content, link, whitespace, and worktree checks.

## Implementation Details

- Added [TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md](../docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md). It explains the conceptual goal, separates TTD extraction from isolated SDK replay, documents the schema-v1 fields and value/root/path vocabulary, and covers supported behavior, conservative rejection cases, and historical edge cases.
- The guide explains that the TTD pass supplies observed values while Sleigh Low-P-code is used as bounded static proof of ABI/address provenance. It describes recursion-aware return pairing, indirect tail-call entry, sparse object capture, read-before-write input classification, direct globals, ordered mock calls, caller-visible mock effects, hermeticity checks, and deterministic persistence.
- The SDK section explains how tests call the locally compiled edited function, validate metadata, allocate and initialize an isolated arena, reconstruct pointer edges, route globals, dispatch mocks, and compare return/output bytes without copying expected outputs into memory.
- Clarified the distinction between top-level tested-function arguments and mock-call callee arguments. A mock_argument root is selected by callOrdinal and callArgumentIndex; it may alias the same object as a tested-function argument. Included the observed byte example where [0, 16, 0, 0] is little-endian 0x1000.
- Reviewed [trace_test_snapshot_extractor.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_extractor.cppm), [trace_test_snapshot_model.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm), [trace_test_snapshot_proof.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm), [trace_test_snapshot_replay.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm), and [trace_test_snapshot_json.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_json.cppm).
- Also reviewed [function_test_snapshot.cppm](../core/domain/function_test_snapshot.cppm), [trace_test_snapshot.cppm](../core/contracts/trace_test_snapshot.cppm), [snapshot_test_context.cppm](../sdk/patch/snapshot_test_context.cppm), [snapshot_test_runtime.cppm](../sdk/patch/snapshot_test_runtime.cppm), their module READMEs and focused tests, and [runtime/rpc/API.md](../runtime/rpc/API.md).
- Read edge-case reports covering original extraction failures, callback tail jumps, opaque pointer roots, recursive return correlation, unrooted post-call memory, and omitted callee arguments: [initial failures](2026-10-04_17-52-49_function-snapshot-failures.md), [tail-jump fix](2026-10-04_19-23-24_callback-tailjump-snapshot-fix.md), [opaque pointer case](2026-10-04_20-13-57_fun-1400018b0-snapshot.md), [recursive return fix](2026-10-04_23-58-39_recursive-callee-return-correlation.md), [post-call memory case](2026-10-05_00-50-26_snapshot-unrooted-memory-after-callee.md), and [zero-argument edited call case](2026-10-05_08-33-01_fun-140001b00-snapshot-return.md).

## Problems and Resolutions

- The initial checkout did not contain the implementation under review. The source and task history were in the existing snapshot feature worktree. Moved this execution report there and performed both the review and documentation change in that worktree.
- Two initial document-write tool attempts failed before making filesystem changes: the first source string was terminated by Markdown backticks in a JavaScript template literal; the next attempt used btoa, which is unavailable in the isolated execution environment. Wrote the document successfully in short URL-encoded chunks instead. The successful write took 11.1 seconds.
- Chunked URL-encoded writes initially split a few percent escapes at chunk boundaries, leaving visible percent-encoded newline markers in the files. Decoded the assembled files as complete text, restored CRLF line endings, then verified that no percent escapes or replacement characters remain and that all headings render as Markdown headings.
- No implementation defect or unresolved documentation issue remains.

## Validation

- Manually cross-checked lifecycle, ABI, p-code, return-pairing, memory-root, mock-effect, JSON, SDK dispatch, and limitation statements against the implementation and task history listed above.
- Ran a relative-link check over both Markdown files: all 20 guide links and all 18 report links resolved; 0 unresolved.
- Ran a trailing-whitespace scan on both files: 0 offending lines.
- Ran git diff --no-index --check -- NUL against both new Markdown files. Each invocation returned code 1 because the new untracked file differs from an empty file; neither emitted whitespace diagnostics. An earlier guide check emitted Git's CRLF conversion warning; converted both files to the worktree's CRLF convention before the final checks.
- Inspected the final worktree status. It contains only the new guide and this required execution report; no source or test files changed.
- Builds and tests run: 0. Intentionally omitted because this is documentation-only and the user did not request executable verification.

## Performance and Process Reflection

- Total wall-clock duration: 29 minutes 3 seconds, from 10:44:38 UTC to 11:13:41 UTC.
- Time spent: approximately 15 minutes on source and edge-case report investigation, 9 minutes writing and refining the guide, and 4 minutes on link/whitespace/status review. These stage estimates are approximate; the total duration is based on recorded start and finish times.
- The successful file write took 11.1 seconds. Two failed write attempts occurred before any file mutation and consumed less than one minute combined. The initial worktree discovery and report move took part of the investigation period.
- No build or test commands were run, so there are no build/test durations or retry counts.
- No parallel agents, worktree conflicts, rebases, or duplicated implementation work occurred. One pre-existing feature worktree was used because it contains the source being documented.
- A similar documentation task would be faster if the target checkout were confirmed before creating the report and if the file-writing tool's supported encoding interface were checked before composing a long document. Parallel searches of independent source families reduced review time.

## Final Outcome

Completed the requested English lifecycle guide at [docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md](../docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md). It covers both TTD snapshot creation and isolated SDK test use, the JSON schema, input/output semantics, mocks, globals, recursion, tail calls, unknown pointer evidence, hermeticity, and current support limits. No runtime code was changed. No builds or tests were run by design. No known follow-up work is required for the documentation request.
