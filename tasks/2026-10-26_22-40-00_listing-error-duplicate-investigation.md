# Listing Error and Duplicate Instruction Investigation

## Task Statement

Investigate the user's screenshot showing a red Listing error banner and repeated instruction rows. Use Grafana to identify the operation error and inspect why each function instruction appears twice. Before making any code fix, explain whether `refresh_model()` was substantially optimized to use SQLite without heavy project-wide RAM indexes, and clarify whether any prior Listing functionality was removed. Do not begin implementation until that explanation is given.

The screenshot shows a Listing error banner with operation ID `op_a75b30ba-f63b-4de3-9f60-b377d4add71c`. It also shows duplicate rows at addresses `0x140001000`, `0x140001006`, `0x140001009`, and `0x14000100F`, with identical bytes and disassembly for each repeated pair.

## Execution Timeline

- Approximately 22:40 UTC, 2026-10-26 - Started the read-only investigation; no source changes or fixes were made.
- 22:42 UTC - Queried Tempo for the screenshot operation ID. Confirmed the failed method was `instructions/get` and the client received RPC `-32001`.
- 22:43 UTC - Queried Loki using the operation ID as structured metadata. Found the backend cache-admission warning and the 12-retry/307 ms wait.
- 22:43-22:44 UTC - Read the current `refresh_model()` implementation and used bounded RPC reads (`listing/range`, `listing/candidateRange`) to identify the duplicate instruction candidates.
- 2026-10-27 - Traced the two publication identities back to their producers. Confirmed one binary artifact is emitted through both the initial Sleigh loader and the enabled legacy-analysis promotion path; no code was changed.

## Implementation Details

- No implementation changes were made, as requested.
- Current `refresh_model()` is in [`runtime/rpc/backend_service_refresh.cppm`](../runtime/rpc/backend_service_refresh.cppm). It pins an SQLite snapshot, reads at most the first 256 functions into a bounded working set, retains the total function count separately, and loads only PE memory-region metadata. It no longer loads the complete instruction or symbol catalogs or constructs the former project-wide instruction-to-function and Listing-row indexes. The Listing RPC path queries SQLite and bounded immutable instruction-chunk scopes on demand.
- The bounded function working set and PE region catalog still occupy RAM. Therefore the implementation is not “zero RAM”; it avoids unbounded project-wide entity snapshots during `refresh_model()`.
- A bounded `listing/candidateRange` request showed two active candidates at each repeated address. For `0x140001000`, `legacy-analyzer` publishes candidate `legacy-profile` and `sleigh` publishes candidate `primary-binary`; both have identical bytes `8B 05 AE 6A 01 00` and mnemonic `MOV`. The same duplicate pattern appears at subsequent addresses. This indicates duplicate active candidate records from two producers, rather than the frontend drawing one response row twice.
- The archive/image is a single source. The extra candidate is generated inside our app: [`PrimaryBinaryLoader`](../runtime/project/loading/primary_binary_loader.cppm) publishes entry/export seed instructions as `sleigh` / `primary-binary`; when `promote_legacy_analysis` is enabled, [`LegacyAnalysisAdapter`](../runtime/project/analysis/legacy_analysis_adapter.cppm) separately publishes its temporary profile's instructions as `legacy-analyzer` / `legacy-profile`. The production RPC setup enables that flag in [`backend_service.cppm`](../runtime/rpc/backend_service.cppm). The listing candidate model retains active publications by producer/candidate identity so it can expose genuine alternative decodes and overrides; it therefore returns both here, even though this fixture's overlapping bytes and decode are identical. This is duplicated publication from two internal pipelines for one artifact, not a second imported source.
- The prior Listing path was replaced by a unified SQLite/chunk-backed path intended to preserve function headers, instructions, P-Code, symbols/data, XREFs/edges, PE headers, unknown bytes, absolute positions, and source selection. Earlier focused tests exercised several of these behaviors. However, this screenshot and the present cache failure show correctness and resource behavior are not fully validated; complete feature parity cannot yet be claimed.

## Problems and Resolutions

- Grafana trace `975ca9ebf8bee6da064a0349c5014eb0` confirms the banner came from `instructions/get`, not `listing/edges`. Loki associated it with a Listing-scope cache admission failure: requested `31,362,608` resident bytes, 12 admission retries, and 307 ms waiting. The client then received `-32001`. The `instructions_get()` implementation calls `listing_range_page()` with interactive cache access, so the failure occurs while materializing the selected instruction range from the shared Listing-scope cache.
- No fix was attempted. The next implementation step should address bounded scope materialization/cache admission for `instructions/get`, then remove or reconcile redundant publication from the two producers for the same primary artifact while retaining genuinely distinct alternatives.
- The first TraceQL documentation call omitted its required topic and returned an invalid-topic error; the retry with topic `basic` succeeded. Two initial Loki queries used the wrong time interval and returned no matching records; the corrected interval produced the relevant logs.

## Validation

- Read-only Grafana evidence: Tempo trace `975ca9ebf8bee6da064a0349c5014eb0`, operation `op_a75b30ba-f63b-4de3-9f60-b377d4add71c`; Loki structured metadata reports cache category `listing_chunks`, requested bytes `31,362,608`, 12 retries, and 307 ms wait.
- Read-only runtime RPC: `workspace/load` reported the fixture's 356-function catalog; `listing/range` returned the screenshot's duplicated rows; `listing/candidateRange` identified the two producer/candidate pairs for the same address and bytes.
- Source inspection: `refresh_model()` sets a 256-function page limit and records zero loaded instruction and symbol snapshots.
- Source inspection: `PrimaryBinaryLoader` uses `sleigh` / `primary-binary`; the promoted legacy path uses `legacy-analyzer` / `legacy-profile`; runtime RPC project configuration sets `promote_legacy_analysis = true`.
- No tests, builds, or E2E runs were performed. No source changes were made.

## Performance and Process Reflection

- Investigation elapsed about 5 minutes, approximately 22:40-22:45 UTC; the initial time is approximate because the clock was not sampled at task start.
- Time was spent on Grafana queries, source inspection, and two bounded read-only RPC requests. No build or test time was incurred.
- Two Grafana lookups needed correction: one missing TraceQL topic and one incorrect log time range. A subsequent exact structured-metadata query returned the relevant cache-pressure warning. No parallel agents or worktree conflicts occurred.
- A direct query of the candidate-range endpoint and inspecting only the bounded result established that duplicate rows originate from distinct backend candidates without needing an E2E run.

## Final Outcome

- Answer prepared: `refresh_model()` is substantially bounded and no longer hydrates all instructions/symbols or creates project-wide Listing RAM indexes, but it retains a 256-function working set and PE region metadata.
- The old Listing access path was replaced rather than feature families intentionally removed; however, current parity is not complete because `instructions/get` can fail under shared-cache pressure and identical candidates from two producers are shown as duplicate rows.
- No fixes have started. The report records the evidence needed to choose and implement the fixes next.
