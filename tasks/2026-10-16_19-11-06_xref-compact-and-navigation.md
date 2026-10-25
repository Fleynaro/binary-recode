# Execution Report: Compact Listing XREFs and Navigation

## Task Statement

Continue the Ghidra-inspired reference system within ReCode's event/projection architecture, using the shared typed model and indexed queries in both source-to-target and target-to-source directions for Listing XREFs and flow edges. For the Listing correction, do not materialize ordinary sequential fallthrough references; preserve independently owned explicit fallthrough overrides if supplied. Keep instruction and data XREFs compact and reveal the full set on demand, remove the separate right-side jump/call destination labels, and make every XREF source click navigate through its exact source address.

The user attached two screenshots. The first shows Code/Data Listing with large bordered XREF cards containing verbose kinds and addresses, repetitive `FALLTHROUGH` references beside sequential instructions, and separate right-side `-> address` flow target labels; red arrows mark call destination labels that crowd the right side. The second shows more right-side `-> address` labels beside conditional branches and jumps. The user says these arrows should be removed for jump-like instructions and that XREF navigation currently lands at the wrong place or errors.

## Execution Timeline

- 2026-10-16 19:11:06 UTC: Task started and report created before investigation.
- About 19:12 UTC: Confirmed `SoftwareModelProjection` generated one default sequential fallthrough row per flow instruction. The projection already had indexed source and destination queries, and the right-side branch target was a separate frontend control.
- About 19:13 UTC: Traced XREF navigation to `positionHint`, which interpreted address-shaped row IDs such as `entry.0x140001320` as numeric positions. Switched XREF actions to exact `sourceAddress` resolution.
- About 19:16–19:23 UTC: Removed generated sequential fallthrough references and added a bounded, paginated `listing/xrefs` RPC for the popup. Replaced verbose per-reference labels with a compact count/disclosure, and removed the duplicate right-side branch target control.
- About 19:25–19:27 UTC: Aligned the mock backend: no synthetic sequential flow edges, eight-row XREF previews, total counts, and direct indexed pages capped at 64.
- About 19:28 UTC: Frontend package builds/typechecks and the mock backend build completed. The focused native RPC build stopped before compilation because an existing backend process held output files open.
- About 19:30 UTC: Reused the mock's bounded index-page serializer for both row previews and detail RPC pages, rebuilt the mock backend, and reviewed the final diffs/status in both checkouts.

## Implementation Details

The shared reference index remains owned by the event-backed software model, with source and destination indexes maintained together. Listing-derived flow materialization now records only explicit direct branch/call facts; sequential adjacency remains in instruction flow facts and row order. The listing-owned replacement removes only its generated-ID prefix, so independently owned rows keep their identities.

Native listing range responses retain at most eight incoming reference DTOs per row and expose the complete `xrefCount`. The new read-only `listing/xrefs` method pages the canonical destination bucket in batches capped at 64, returns typed kind/origin/location/access/operand metadata, and emits bounded telemetry attributes. RPC method registration, dispatch, validators, API references, projection docs, and the Ghidra port-status document were updated together.

The mock backend follows the same limits. Its range rows serialize only eight XREF DTOs, count the full indexed destination bucket, and fetch detail pages directly from the reverse index without first serializing the whole bucket.

The Code/Data Listing shows a small link icon and count on instruction, data, and function-header rows. Opening it requests typed XREF pages and displays each kind with its source address; clicking a source calls the normal address resolver. Address operands remain navigable. The duplicate right-side `-> target` branch/call label was removed so the right side is available to compact XREF controls.

Key implementation references: [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), [`runtime/projections/reference_index.cppm`](../runtime/projections/reference_index.cppm), [`runtime/rpc/service/listing.cppm`](../runtime/rpc/service/listing.cppm), [`runtime/rpc/API.md`](../runtime/rpc/API.md), [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts), [`webview/src/components/CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx), and [`backend-mock/src/model.cpp`](../../re-vscode/backend-mock/src/model.cpp).

## Problems and Resolutions

The XREF path had used an address-shaped stable row ID as a numeric position hint. This produced a large out-of-range offset and made Go To fail. XREF source buttons now pass the exact address through the existing `listing/resolvePosition` route.

The first native RPC build attempt failed in 0.403 seconds because `build.bat rpc` could not delete the already-present `build/recode-backend.exe` and `abseil_dll.dll`; the wrapper reported that a running process holds them. This is an environment/process lock, not a compiler diagnostic. The process was left alone and the native RPC changes remain uncompiled.

Several read-only discovery commands initially used paths from the wrong checkout, and one search expression had invalid quoting. They failed quickly with path/regex errors and were rerun against the correct files; no source was changed by those attempts. One context-sensitive patch also failed to match and was reapplied after re-reading the exact source.

The supplied frontend `AGENTS.md` diff includes a ready-mode launch rule conditioned on relevant tests passing. Tests were not run under the higher-priority execution constraint for this task, so that conditional launch was not performed.

## Validation

- `pnpm --filter @recode/contracts build` — passed once in 16.86 s.
- `pnpm --filter @recode/webview typecheck` — passed twice, in 14.03 s and 15.09 s.
- `pnpm --filter recode-vscode typecheck` — passed twice, in 7.30 s and 6.08 s.
- `pnpm --filter @recode/webview build` — passed once in 14.49 s (Vite reported 5.27 s build time). It emitted the existing warning that the main minified chunk exceeds 500 kB.
- `pnpm build:backend` — passed three times, in 15.98 s, 24.47 s, and 14.35 s. All runs compiled the mock executable and self-test executable targets; none executed tests. The compiler emitted 22 existing missing-field initializer warnings outside the edited lines.
- `git diff --check` in each checkout — passed five times per checkout with only line-ending normalization warnings.
- `C:\RE\re\build.bat rpc` — failed once in 0.403 s before native compilation because the current process locked the existing backend executable and DLL.
- No test suite was run, and no test case was added. Existing assertions for removed generated fallthroughs and removed branch summary controls were adjusted to match the new behavior. The native RPC compile remains unverified because of the locked build outputs.

## Performance and Process Reflection

At the final report update, elapsed wall-clock time was approximately 20 minutes from 2026-10-16 19:11:06 UTC. Time categories are estimates from command timestamps and turn milestones: roughly 9 minutes inspecting the reference/projection and navigation paths, 8 minutes editing and reviewing the native/frontend/mock changes, and about 2 minutes running focused builds, typechecks, and diff checks. Build/typecheck commands were synchronous; the largest validation group ran in parallel and completed in 24.7 seconds of wall time. No background polling, sleeps, agents, worktrees, rebases, or merge conflict resolution were used.

Validation command counts: contracts build 1; webview typecheck 2; extension typecheck 2; webview production build 1; mock backend build 3; `git diff --check` 5 per checkout; native RPC build 1 failed before compilation. The later mock builds followed changes to cap range previews, page the reverse index directly, and reuse the same page serializer. No full-project build or test suite was run. Tests were intentionally skipped under the higher-priority no-tests instruction; the frontend ready-mode launch was therefore also skipped because its repository rule requires passing tests first.

Tooling overhead included one failed patch-context match, three wrong-checkout path lookups, one malformed search expression, and the native build-output lock. Each discovery/patch error took under a second to return; the native build failure took 0.403 seconds. None required waiting or caused duplicate source edits. A similar task would be faster with checkout-specific command batches and a quick preflight check for a live process holding the native output files before invoking the RPC build.

## Final Outcome

The requested Listing behavior is implemented: generated sequential fallthrough rows are absent from the projection and mock edge index; independently owned reference rows remain intact; native and mock Listing ranges carry compact previews and total counts; the popup retrieves all incoming XREFs in bounded pages; jump/call summary labels no longer compete with the XREF column; and source clicks resolve exact addresses. The shared source/target indexes and typed reference representation are documented and reused by XREF and flow queries.

The general user-facing reference mutation workflow remains outside this correction; `GHIDRA_PORT.md` records that user/import/AI producers and conflict resolution are still pending. The native RPC implementation has not been compiled because the active backend process holds its output files. Focused tests were not run, and the frontend ready-mode launch that depends on passing tests was consequently not performed.
