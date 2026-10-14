# Provider-Independent Snapshot Recording Planning Report

## Task Statement

Prepare a detailed English Markdown implementation plan in the existing snapshot-analysis worktree. Do not implement code yet. Begin the plan with a faithful English rendering of the user's intent and requirements.

Design a second, simpler and faster snapshot recorder as a new service under services, with a new core contract analogous to core/contracts/trace_test_snapshot.cppm. It must depend on core/contracts/debugger.cppm instead of a particular debugger or TTD implementation; propose portable debugger contract extensions where current capabilities are insufficient.

The recorder receives complete, externally analyzed ENTER/LEAVE schemas and a supplied list of call instruction addresses. It performs no Sleigh, Low P-code, proof, or data-flow analysis. Schemas describe all memory read or written by the target, including globals and object fields, not just formal parameters. They support register roots, offset/dereference paths such as rcx -> +0x8 -> load:8 -> +0x10 -> load:4, register outputs such as RAX/XMM0, read/write annotations, and arrays with configurable fallback element counts such as 10 or 20.

At the first target instruction, capture a BASE state from the ENTER schema and remember its concrete memory addresses. At every configured CALL, reread those pinned addresses and save changed values as a pre-call delta; capture the callee ENTER schema before execution. After the call returns, capture the callee LEAVE schema and reread the target ENTER state as another delta. The post-call delta is the callee effect. Unspecified callees can be stepped over without capturing a mock. At the target return boundary, capture the LEAVE schema.

Design isolated test replay so an ordered mock verifies the target state at the pre-call boundary, checks its own callee inputs and identity, applies the recorded target post-call memory effect, and returns the captured callee result. The tested replacement function receives reconstructed entry state and its final state/result are checked.

Specify both the input schema format and the snapshot JSON format. Plan approximately 15 progressively more demanding fixture/test scenarios, including independently implemented strlen and qsort, class-object operations, arrays, and varied cases. Fixture functions must live in a cppm module compiled into an executable; tests locate functions by name, supply explicit schemas, record JSON snapshots, and compare the complete canonical JSON text with expected text. The same scenarios should exercise isolated replay and mocks. Investigate the existing recorder and docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md and incorporate relevant concerns omitted from the initial prompt.

## Execution Timeline

- 2026-10-14 15:36:11 UTC: Started this planning task, confirmed the current paired worktree, and inspected the debugger and existing snapshot contracts and lifecycle documentation.
- Created this execution report before further investigation. Implementation remains intentionally out of scope for this turn.
- Inspected the full live/replay execution surface, register and partial-memory-read values, TTD Step Over/Step Out implementation, existing snapshot mock dispatch, native fixture CMake patterns, and the shared full-text snapshot helper.
- Identified design requirements for pinned entry memory, relocation and aliases, caller-delta verification versus callee-effect application, final tracked-memory verification, selected-thread/frame ownership, pre-call stack conventions, and canonical golden output.
- 2026-10-14 16:05:44 UTC: Verified the existing patch, debugger, ttd_replay, and ttd_analysis wrapper modes; corrected the plan's prospective validation commands.
- 2026-10-14 16:19:15 UTC: First documentation check parsed four embedded JSON blocks, verified 97 local schema references and repository links, and confirmed the initial fifteen-case matrix.
- Reviewed target/callee overlapping views and added per-boundary writeCells to preserve scoped write permissions. Added complete callee ENTER/LEAVE examples, explicit object lifetime/ABI adapter notes, legacy session lease enforcement, and native test-process timeout requirements.
- 2026-10-14 16:27:58 UTC: Final design-content check parsed five JSON blocks, verified 98 schema references, all local links, and exactly fifteen fixture families. Git whitespace checks passed.
- 2026-10-14 16:31:27 UTC: Final worktree/index whitespace checks and report-section review passed; only the plan and execution-report Markdown files are changed.

## Implementation Details

The deliverable is [Provider-Independent Function Test Snapshots: Implementation Plan](2026-10-14_15-36-11_provider-independent-snapshot-plan.md). Its opening section preserves the user's complete intent in English.

The plan specifies a new services/test_snapshots service and core contract, a provider-neutral optional debugger execution-control facet, externally supplied capture paths and read/write schemas, bounded arrays, pinned invocation addresses, and BASE/callerDelta/effect/finalDelta/LEAVE semantics. It defines a separately versioned portable format, formal CaptureSchema and snapshot JSON Schemas, complete examples, fifteen native fixture families, negative/provider conformance tests, typed SDK mock replay, staged implementation gates, telemetry, performance measurements, and documentation requirements.

The design explicitly keeps program analysis upstream. It also separates expected caller changes from applied mock effects, checks final tracked memory even for a return-only/empty LEAVE schema, preserves pointer/code relocation and aliases, and uses callee-scoped write permissions. Existing debugger capabilities and current SDK behavior were inspected before selecting extensions. Source and executable test files were not changed.

## Problems and Resolutions

The first batched read exceeded the output budget. Bounded follow-up sections recovered the relevant full execution interface and lifecycle behavior without relying on truncated output.

- A read-only rg command used a Windows wildcard in a path argument and returned error 123. Subsequent searches use a directory argument and rg's glob option; no files were changed by the failed search.
- One apply_patch append attempt used a non-matching anchor and was rejected before any modification. The corrected append succeeded. This was a tooling/context error, not a source or design failure; elapsed time was below one second.
- The lifecycle document has stale support/argument-check statements. The plan names those discrepancies and follows current contracts, source, and SDK README rather than reproducing stale restrictions.
- Review found that target and callee views can overlap with different access roles. Per-boundary writeCells now prevents an output observation from being treated as writable merely because the target's broader view is writable.
- Git emitted the checkout's LF-to-CRLF conversion notice. Both index and worktree whitespace checks still passed; repository line-ending configuration was not changed.

## Validation

Validation was limited to the requested documentation and the code evidence it references.

- Read the debugger/trace snapshot contracts and debugger/replay values, lifecycle documentation, TTD control/inspection implementation, SDK context/runtime documentation, fixture CMake, the shared text snapshot helper, and build wrapper mode definitions.
- Ran the documentation JSON check twice. It extracts all tilde-fenced JSON blocks and executes ConvertFrom-Json -InputObject $jsonText -ErrorAction Stop, then checks every local #/$defs reference against the parsed definitions. The first pass covered four blocks and 97 references; after design review, the final pass covered five blocks and 98 references. Both succeeded in about 1.1 seconds each.
- The same two passes resolved every local Markdown link using Test-Path, rejected trailing whitespace, and the final pass counted exactly fifteen fixture rows.
- Manually checked the complete illustrative snapshot against the structural model and its numeric state sequence: BASE 10/0, pre-call 11, helper effect 16/result 32, final audit 17, target return 33. Verified that expected caller deltas are not applied to actual replacement memory.
- Ran git diff --check and git diff --cached --check; both passed. Git status contains only the two new task Markdown artifacts for this turn.
- No C++ code, JSON Schema implementation files, fixtures, or executable tests were created. No build, native test, live debugger/RPC session, formatter, or clang-tidy command was run because the user requested a plan only.

The embedded JSON was checked for syntax and internal references, not evaluated by a general JSON Schema validation engine. Native boundary guarantees, the fifteen fixtures, and performance claims are explicit future implementation gates, not completed runtime validation.

## Performance and Process Reflection

Total wall-clock time from 15:36:11 UTC to the final review at 16:31:27 UTC was 55 minutes 16 seconds. Category estimates from the interaction timeline are 12 minutes of source investigation, 31 minutes of design/drafting, and 12 minutes of review/document validation/report work. These categories were not separately stopwatch-measured.

Source reads/searches took approximately 1–2 seconds per command; thirteen source-inspection command batches were used before document validation. The two JSON/link validation passes took about 1.1 seconds each. Build time, executable test time, and external-service waiting were zero. Output truncation caused several narrower follow-up reads; one wildcard search and one non-matching patch anchor required correction, together costing under a minute of process overhead. There were no subagents, concurrent worktree conflicts, rebases, or source implementation duplication.

The design was reviewed in two passes because scoped target/callee permissions and class/lifetime handling materially affect faithful mock replay. For a similar plan, start with a bounded capability table and a single concrete state-transition example before expanding the schemas; that reduces oversized reads and exposes these contract issues earlier.

## Final Outcome

Completed the detailed English Markdown plan in the existing worktree. The plan begins with the translated user intent, contains both formal JSON Schemas and concrete examples, and specifies fifteen varied fixture/test families plus implementation/validation gates. An execution report was maintained separately.

Implementation is intentionally pending per the user's instruction. The principal future gates are precise provider execution boundaries, explicit schema/lifetime completeness supplied upstream, typed class/ABI replay adapters, and native cross-provider/full-text fixture validation. No implementation or runtime success is claimed by this planning task.
