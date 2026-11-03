# Source Materialization Report Review

## Task Statement

Carefully review the existing source-materialization service extraction report, verify its important claims against the current implementation, identify critical design or factual problems, and correct or expand the English report directly. Pay particular attention to incremental regeneration, the service boundary and core contracts, include dependencies, source mappings, compileability, and performance at large-project scale.

## Execution Timeline

- 2026-11-02 19:53:00 UTC - Started the review, read the existing report and repository rules, and located the paired backend/frontend checkouts.
- 19:53-19:59 UTC (approximate) - Rechecked renderer/repository code, grouped composition, native snapshots and fingerprints, generation fences, commit gates, source metadata/cache limits, VS Code resolution, and relevant test sources.
- 19:59-20:06 UTC (approximate) - Corrected factual claims and expanded the service/domain/contracts, invalidation, publication/recovery, mapping, memory, lifecycle, build metadata, and acceptance sections.
- 20:05 UTC - First focused document check passed all 34 links and found no whitespace errors. Rechecked remaining architectural claims and clarified graph/cardinality estimates.
- 20:08:04 UTC - Completed the final document/link/encoding/diff review and this execution record.

## Implementation Details

- Updated the [architecture report](../todo/source-materialization-service-extraction.md) directly. No product code or frontend files changed.
- Corrected the extraction inventory: 9,512 lines across 11 source modules plus 9,955 lines in backend_source_rpc.cppm at inspection time. The latter contains substantial business logic and cannot remain a nominal thin adapter after extraction.
- Corrected the 4,096 threshold to type files rather than type descriptors, and distinguished full header preparation from the bounded initial-tree path.
- Preserved existing task/run/lease fences and separated native validity, function fragments, physical-file generations, event/projection commit gates, runtime queue transactions, and filesystem publication.
- Added classification of presentation/layout/ABI/native changes, transitive layout effects, old/new ownership and tombstones, partial dependency coverage, concurrent fanout, grouped-file coalescing, and genuine high fanout.
- Kept native dependency extraction with its analysis owner while proposing neutral core queries and source-owned occurrence/include dependencies.
- Expanded mapping requirements for exact rendered bytes, composition transformations, native storage/statement provenance, coordinate encoding, stale documents, runtime patches, scoped IDs, and address spaces.
- Corrected memory accounting: the shared 256 MiB cache ledger does not include all source memory; the separate metadata snapshot and decode/JSON/worker buffers add significant costs. Proposed new budgets are clearly marked as design proposals.
- Added separate compiler/linker/behavior readiness, explicit global-definition/initialization requirements, incremental build metadata, lifecycle and overlay isolation, telemetry, and existing-test evidence with a focused implementation test plan.

## Problems and Resolutions

- The worktree contains pre-existing changes. Preserve them and limit edits to the report and this execution record.
- The report was already staged at review start. Its index content was preserved; corrections remain as an unstaged modification of that staged file.
- The original report contained mojibake from a previous PowerShell text-encoding round trip. Recovered the UTF-8 punctuation, normalized it to ASCII punctuation, and wrote UTF-8 explicitly through Python.
- Three exploratory search commands used guessed nonexistent paths or Windows literal wildcard paths. They failed before finding the requested sources; subsequent file inventories and exact paths resolved them. Estimated total command time lost was under two seconds. These were search/setup errors, not product failures.
- Unicode mapping, shared-file races, and broad-graph costs are documented as contract risks inferred from code, not falsely presented as reproduced runtime incidents.

## Validation

- Inspected current implementation and relevant test sources, including [native index tests](../runtime/tests/decompilation_index_runtime_tests.cppm), [source mapping tests](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm), and [source mutation tests](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm). Test-source inspection is explicitly distinguished from execution.
- Ran git diff --check -- todo/source-materialization-service-extraction.md twice: passed, with only the repository's normal LF-to-CRLF advisory.
- Ran a focused Python stdin document check twice for the architecture report: UTF-8 decode, local Markdown-link resolution, headings, counts, and non-ASCII/mojibake detection. The first pass resolved all 34 links and found zero non-ASCII characters; the final pass covers both report files.
- Reviewed git diff --stat -- todo/source-materialization-service-extraction.md and scoped git status --short. Only the existing architecture report and this new execution report were changed by this task. The original task report remained staged and unchanged.
- No product builds, tests, formatters, static-analysis tools, live RPC sessions, or scale benchmarks were run. This task changes documentation only; unsupported runtime/performance claims were qualified rather than inferred as test results.

## Performance and Process Reflection

- Total wall-clock duration: approximately 15 minutes 4 seconds, from 19:53:00 to 20:08:04 UTC.
- Estimated investigation/analysis: six minutes; drafting/editing: eight minutes; final verification/report updates: one minute. These are milestone-based estimates, not per-command timers.
- Builds/tests: zero runs. Focused link/encoding checks: two runs for the architecture report; final validation also includes this execution report. Whitespace/diff checking: two runs. The second checks were justified by substantial intervening edits.
- Tool wait/setup overhead: small synchronous reads/writes only, generally below one second each; no long-running process or polling loop. Search retries cost under two seconds in aggregate (estimate).
- No agents, new worktrees, rebases, blocked files, or parallel-edit conflicts. Existing staged changes were preserved.
- Improvement for similar work: validate transaction boundaries and physical-file composition before proposing service APIs, distinguish cache accounting from RSS, and read/write Markdown with explicit encoding. These checks prevented a misleadingly simple extraction design.

## Final Outcome

- Completed direct correction and expansion of the English architecture report, retaining the in-process service recommendation with stronger ownership, validity, publication, mapping, resource, lifecycle, and verification contracts.
- No unresolved critical documentation contradiction was intentionally left. Runtime risks and incomplete reconstruction capabilities are explicitly identified with implementation acceptance work.
- Implementation and empirical validation remain future work; no product behavior changed or performance improvement was claimed.
