# Global DFG Graph Body Residency

## Task Statement

Continue the active Program Semantic Model implementation. Implement the Global DFG side of P2's open body-residency requirement so installed function metadata and cross-function indexes can remain available while local graph bodies are acquired through a bounded, revision-checked lease and released or reloaded without omitting functions. Preserve the existing compatibility query contract where required, keep PSM query environments coherent, add focused unit/integration and memory-residency tests, instrument acquisition, release, reload, and failure stages, and update service documentation and the PSM design checklist. Do not mark P2 or the complete PSM goal finished unless the body budget is actually enforced and the full affected validation passes.

## Execution Timeline

- 2026-10-21 08:50:16 UTC - Started after checkpoint commit `0bea5ae2`; previous investigation established that the Global DFG repository still owns every installed graph body.
- 2026-10-21 08:50-09:14 UTC - Inspected the Global DFG body ownership, metadata inventory, lease contract, portable snapshot path, and P2 gate; committed a separate metadata-cancellation checkpoint as `ba6a98cb` and returned to this open residency milestone.
- 2026-10-21 09:14 UTC - Counted direct Global DFG body-map dependencies to scope the migration: 74 `find`, 6 `contains`, 1 `at`, and 6 iteration sites in the service module.
- 2026-10-21 09:16-09:23 UTC - Added a bounded standalone codec for one revision-qualified function input, a round-trip/rebuild regression, and module/service documentation. The focused Global DFG wrapper rebuilt dependent C++ modules and passed the selected test.
- 2026-10-21 09:23-09:26 UTC - The first full Global DFG VERIFY found two stale traversal-report snapshots, not semantic assertion failures. Confirmed the generated diagrams show MUST memory-state edges for the exact reachable STORE/call routes, updated only those expected reports, reran the complete suite successfully, reviewed the focused diff, and passed `git diff --check`.

## Implementation Details

The current service has two independent all-functions owners: `functions_` stores a strong `shared_ptr<const GlobalDfgLocalGraph>` per key, and `source_inputs_` retains a full copy of every decoded Low P-code input. `lease_local_graph` limits only handles created through that one API; it reads from `functions_`, so the repository still pins all graphs. `get_function_inventory_snapshot` is another explicitly body-pinning surface, while the newer paged inventory already returns body-free counts and graph revisions.

The graph map is read directly by 74 keyed `find` sites, 6 `contains` checks, one `at` call, and 6 iteration sites. Those reads are normally protected by the service-wide shared mutex and often retain iterators into graph-owned vectors for the duration of a larger analysis. Therefore replacing the value type with a transparent lazy proxy would risk dangling references and lock inversion; body access needs explicit scoped ownership at query boundaries. Portable snapshot code can encode and rebuild source inputs, but only as a whole-program JSON snapshot, not as a per-function reload contract.

Implementation must separate a compact, revision-pinned function manifest from rehydratable body storage and keep query identities/call indexes available while a body is absent. The service must acquire a body before any query reads its vectors, retain that shared handle only for the query/stage, and evict only bodies with no active leases. Compatibility APIs that explicitly return graph handles need a defined pinning budget, and old whole-graph inventory snapshots must remain an intentional compatibility escape hatch or gain a metadata-only alternative. PSM also needs to stop retaining per-function graph handles across its multi-stage build; implementing only one side would not meet the P2 gate.

The codec now exports `encode_global_dfg_function_input` and `decode_global_dfg_function_input`, which persist one canonical schema-v6 function record with explicit instruction/successor count bounds and a 128 MiB record cap. Encoding validates source-body manifests, orders in-scope instructions canonically, and preserves digest-only byte evidence without raw instruction bytes. The focused regression re-encodes byte-identically, rebuilds the same graph revision/operation IDs, and rejects malformed input and invalid manifest digests. This is the per-function serialization primitive required by a repository, not a body cache or eviction implementation.

## Problems and Resolutions

The principal risk is the service-wide shared lock: graph rebuilding is expensive and must not be performed while holding a lock that blocks publication. A repository design must therefore capture the input revision under the index lock, build or reload outside that lock, then publish the body only if the manifest revision still matches. Concurrent requests for one body must coalesce or safely discard a duplicate rebuild. Existing `build_functions` and portable snapshot reload stage vectors of all built graph handles, so those high-water paths also need scrutiny when moving beyond ordinary query residency.

The first full VERIFY run generated `complete / none` traversal results where the checked-in snapshots still claimed `partial / unknown_memory_effect`. Both reports include exact MUST memory-content edges from the selected CALL or STORE into the LOAD; the corresponding integration assertions separately prove the reachable value/alias and reject dead or disjoint writes. This established that the snapshots were stale for the current query model, so only the two generated report files were refreshed; graph code and scenario assertions were not weakened.

## Validation

- Read-only inspection included targeted `rg` searches in the Global DFG service/contracts and the P2 plan, source review of the constructor/lease/inventory/snapshot paths, and PowerShell counting of direct graph-map lookup sites.
- `.\services\global_dfg\build.bat --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgSnapshot.EncodesIndependentFunctionBodyRecords` - passed CTest 1/1. Wrapper time was about 102 seconds including CMake reconfiguration and dependent C++ module rebuild; the selected GoogleTest case took 0.08 seconds and CTest took 0.49 seconds.
- `.\services\global_dfg\build.bat --test --snapshot-mode=VERIFY` - first run failed in 10.2 seconds: 210/212 GoogleTests passed and two report comparisons detected stale `unknown_memory_effect` frontier snapshots. No source assertion failed.
- After reviewing the generated graph edges and existing assertions, the two expected reports were updated from generated output. `.\services\global_dfg\build.bat --test --snapshot-mode=VERIFY` then passed CTest 1/1; all 212 GoogleTests passed in 7.76 seconds and CTest completed in 7.78 seconds (wrapper 9.88 seconds).
- `git diff --check` - passed after the implementation, documentation, report snapshots, and this execution-report update. Git emitted only working-copy LF-to-CRLF notices for the existing repository configuration. No formatting or static-analysis commands have been used.

## Performance and Process Reflection

Elapsed wall time so far is about 36 minutes (08:50:16-09:26:20 UTC). Estimated effort: 24 minutes initial ownership/lock investigation, about 5 minutes implementing the one-function codec/test/docs, about 2 minutes diagnosing and updating the two stale reports, and about 5 minutes waiting on wrapper builds/tests plus final review. The focused wrapper ran once and passed; dependency recompilation cost about 102 seconds while the selected test took 0.08 seconds. The full feature wrapper ran twice: the first exposed stale report snapshots in 10.2 seconds; the second passed all 212 GoogleTests in 7.76 seconds and finished in 9.88 seconds. The separate cancellation change incurred one ~112-second focused wrapper run and one ~30-second full Class Recovery VERIFY run before commit `ba6a98cb`, recorded in its own report. No agents, worktree conflicts, rebases, or duplicated edits occurred. A more efficient next iteration is to implement the per-function store and cache contract against this codec before migrating the service's 81 direct graph accesses.

## Final Outcome

The first reload primitive for the graph-body repository is implemented; its focused regression and all 212 Global DFG tests pass, and two stale traversal reports now match current complete MUST routes. The investigation still confirms that the existing explicit lease API does not enforce body residency; no body eviction/reload code has been implemented yet. P2 and the overall Program Semantic Model objective remain open.
