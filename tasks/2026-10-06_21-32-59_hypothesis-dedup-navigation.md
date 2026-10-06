# Hypothesis DFG Deduplication and Interactive Navigation

## Task Statement

Investigate and continue the hypothesis-system integration work for `FUN_140001B00`. Determine why the backend produces many apparently identical Function Data Flow Graph (DFG) hypotheses for one function when each card reports 13 values and 8 operations, and explain whether the duplicates represent different evidence, graph identity, or a frontend display issue. Explain why `+0x8` StructField candidates appear when the shown B00 function reads at `+0x10`.

Follow `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`, take the current state in `todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md` into account, and treat `todo/hyp-system/IDEA.md` as intent context rather than as a strict plan. Improve StructField and SameType descriptions. In the hypothesis inspector, add actions that open the DFG viewer and select the corresponding operation/value for StructField, SameType, Call Target, and ABI argument/return hypotheses. Make Call Target addresses clickable so the Listing navigates to the target function. Add strong regression tests and validate the implementation. The user's preferred real-extension entry point is `dev:extension:real:ready`; backend inspection may use `runtime/rpc/rpc-agent.bat`.

The user attached screenshots. One shows repeated DFG cards for the same B00 owner, each labeled “13 values · 8 operations”, and a StructField inspector row for `+0x10`; the listing shows `return iVar1 * *(int4 *)(param_1 + 0x10);`. Another shows repeated StructField rows at `+0x8`, width one byte, unknown type, while the listing still shows `+0x10`. A third shows repeated SameType rows described only as “Caller argument ↔ Callee argument”, level Pointer. Earlier screenshots in this task thread also showed a malformed function hypothesis-list response and many ABI call-return graph cards. The user wants to explore these relationships interactively rather than read hypothesis implementation code.

## Execution Timeline

- **2026-10-06 21:32:59 UTC** — Created this report before continuing repository investigation.
- **Before 2026-10-06 22:06 UTC** — Compared repeated live B00 graph rows and their payload summaries. Confirmed the repeated DFGs had identical owners and graph structure, but three native-address fields and the producer/export fingerprint differed. Traced the `+0x8` evidence to `FUN_140001AF0` and the `+0x10` evidence to B00 itself. Frontend navigation and descriptions were implemented and the focused frontend checks passed.
- **2026-10-06 22:06–22:10 UTC** — Completed native pointer normalization and added core regression coverage. First focused compilation found a duplicate local name in the test; after renaming it, the test exposed a fixture that had omitted the LOAD memory-space field. Fixed the fixture, inspected the generated-versus-checked-in Markdown report, and updated only the expected identity scenario and interpretation.
- **2026-10-06 22:10–22:15 UTC** — Built and tested the decompiler capture path and B00 RPC integration. The RPC test executable passed the selected B00 case, including the new `iop` target and one-owned-DFG assertions. Linking the main backend executable failed because an existing live backend process held `build/recode-backend.exe` open.
- **2026-10-06 22:15–22:18 UTC** — Formatted the changed C++ modules, ran read-only clang-tidy checks, checked Prettier and both worktree diffs, and updated the hypothesis progress report.
- **2026-10-06 22:18–22:22 UTC** — Reconciled the new findings with the integration plan, test plan, and active test ledger. Confirmed that legacy pointer-bearing IDs remain in append-only history and recorded migration/grouping as follow-up rather than implying the identity fix rewrites stored history. Final `git diff --check` passed in both worktrees; the decompiler clang-tidy wrapper exited successfully but skipped all 132 module consumers because this clang-tidy setup cannot parse MSVC `.ifc` imports.

## Implementation Details

### Backend graph identity

The DFG content digest previously included native object pointer bits carried as Varnode offsets. For the B00 export, these were a `const` value used as a LOAD memory-space selector, an `fspec` pointer to a native `FuncCallSpecs`, and an `iop` pointer to a native `PcodeOp`. The semantic graph was unchanged, but each native export could allocate those objects at different addresses; hashing the addresses minted a new DFG ID each time. Since hypothesis propositions are immutable and history is append-only, the new IDs accumulated as duplicate-looking list and graph rows.

Changes in [`core/domain/high_pcode_graph.cppm`](../core/domain/high_pcode_graph.cppm), [`core/domain/decompilation.cppm`](../core/domain/decompilation.cppm), [`services/decompiler/src/decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm), [`services/decompiler/src/decompiler.cppm`](../services/decompiler/src/decompiler.cppm), and [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm):

- Resolve each native `iop` pointer to the referenced operation's graph-local sequence while the native graph is alive; persist that relation as nullable `referencedOperation`.
- Normalize `iop` offsets to zero while retaining the stable operation relation.
- Normalize `fspec` and LOAD/STORE memory-space selector offsets because the corresponding call/target or memory-space relation is already stored elsewhere in the payload.
- Keep true constants in the content hash. Validate that an `iop` relation points to an operation in the same DFG. Decode historical payloads that omit the additive field.
- Return `referencedOperation` in graph value pages and document the field in [`runtime/rpc/API.md`](../runtime/rpc/API.md).

This is semantic content identity: one exact same DFG proposition should have one ID, with independent evidence represented by support recipes. Different owners, scopes, callsites, candidate versions, or actual graph content remain distinct hypotheses.

### Field evidence

`+0x8`, width one, and `+0x10`, width four, describe different evidence. `FUN_140001AF0` reads a byte at `param_1 + 8`; B00 reads four bytes at `param_1 + 0x10`. The ABI endpoint relation makes the callee's field evidence discoverable in B00's function-scoped list. This does not mean B00's expression was mis-decoded.

### Frontend navigation and descriptions

In `C:\RE\re-vscode`:

- Added [`hypothesisListNavigation.ts`](../../re-vscode/webview/src/lib/hypothesisListNavigation.ts) to resolve exact DFG/value/operation targets from field-access rows, proof recipes, SameType endpoint references, CallTarget, and ABI argument/return payloads.
- StructField inspector rows show memory expressions such as `param_1 + 0x10`, access direction, and width, with an action to open the exact LOAD/STORE node.
- SameType rows show endpoint profile, argument ordinal, and whether the evidence relates to a value or pointee, with caller/callee DFG actions.
- CallTarget addresses are clickable and navigate through Listing; its caller CALL operation is also selectable in the DFG.
- ABI argument and return entries open the related caller/callee DFGs with the exact CALL, RETURN, or value node selected.
- The DFG viewer now distinguishes a selected node from a subgraph root. Navigation keeps the full graph available and marks the exact target selected.
- `iop` values display the stable referenced operation in the graph adapter and inspector.

The integration plan remains the governing source at [`todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md). This change records its new regression cases in [`todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md) and [`runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and updates the current findings and remaining priorities in [`todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md).

## Problems and Resolutions

1. **Repeated proposition IDs despite identical graph structure.** Native C++ object pointers were serialized as ordinary Varnode offsets and entered the canonical DFG digest. **Resolved** by persisting semantic references and normalizing process-local pointer values before hashing.
2. **Initial regression test did not compile.** A new `changed_indirect_export` local collided with an existing storage-change test variable. **Resolved** by giving the `iop` target case a distinct name.
3. **Initial identity test failed after compiling.** The synthetic test copied `HighPcodeOperation` fields into `DecompilationPcodeOperationProvenance` but dropped `memory_space`, so its LOAD selector could not be identified. **Resolved** by copying the selector in the fixture, matching the real service bridge.
4. **Golden report failed after the semantic assertions passed.** The generated report added the reviewed pointer-noise scenario and updated its interpretation. Inspected `git diff --no-index` first; the only differences represented the intended new PASS row and wording. **Resolved** by updating those two expected lines in [`core/tests/reports/graph-hypothesis-identity.md`](../core/tests/reports/graph-hypothesis-identity.md), then rerunning the test.
5. **Core clang-tidy cannot analyze this MSVC module setup.** It skips module consumers because it cannot read MSVC `.ifc` files; its one plain translation unit, `struct_field_validation.cpp`, then fails with `module 'recode.core.struct_field' not found`. **Unresolved tooling limitation**; no fixes were applied.
6. **RPC executable publication was blocked by the live extension.** The focused `rpc` build emitted `Access is denied` and `LNK1168: cannot open recode-backend.exe for writing`; the existing live process held the published executable. The RPC test binary still rebuilt and its selected B00 test passed. **No process was stopped or database changed.** A fresh real-extension launch with the rebuilt backend remains unverified until the existing extension releases the executable.
7. **Formatting the full decompiler directory changed only line endings in an unrelated test file.** Confirmed it had no code diff and restored it to the tracked version; no unrelated formatting change remains.
8. **Some early checks needed correction.** An attempted `NEW\\build.bat` path did not exist; the repo uses root wrappers. Initial frontend Prettier, TypeScript, and focused tests exposed formatting, narrowing, and stale mock-argument issues. Fixed each and reran the relevant checks successfully.

## Validation

### Frontend (`C:\RE\re-vscode`)

- `pnpm typecheck` — run twice: an initial type-narrowing failure was fixed; final run passed in 9.465 s.
- Focused Hypothesis List/viewer Vitest — run 3 times: a 3-file run exposed a stale expected RPC argument; a 5-file run exposed a shifted field-resolver argument; the final `pnpm --filter @recode/webview exec vitest run tests/hypothesisGraphPresentation.test.ts tests/hypothesisGraphViewerAdapters.test.ts tests/hypothesisGraphViewers.test.tsx tests/hypothesisListNavigation.test.ts tests/hypothesisListViewer.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1` passed, 23 tests in 5 files, 6.6 s wall time.
- `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts` — passed, 7/7; about 1.4 s wall time.
- Targeted `pnpm exec eslint` across all modified TypeScript files — passed, 23.3 s.
- Prettier check — initial check failed on 4 modified files; `pnpm exec prettier --write` corrected them; final `pnpm exec prettier --check` over every modified/new frontend file passed in 1.22 s.
- Targeted ESLint was run once and passed in 23.3 s. Final frontend `git diff --check` passed; intermediate diff-check count was not retained.

### Backend (`C:\RE\re`)

- `.\format.bat core` — passed 3 times (6.6 s, 6.8 s, and 6.3 s); formatted the owning core module.
- `.\format.bat decompiler` — passed, 132 files; 12.0 s. The only unrelated line-ending touch was restored.
- `.\format.bat rpc` — passed, 88 files; 5.2 s.
- `.\build.bat core --test --gtest_filter=HighPcodeGraph.CreatesDeterministicOwnedHypothesesForOneNativeExport` — 4 invocations total: the first took 46.4 s and failed to compile because of the duplicate local name; the second took 15.7 s and exposed the incomplete fixture; the third took 14.6 s and passed semantic assertions but found the expected golden diff; the final run passed after baseline review/update in 6.1 s.
- `.\build.bat core --test --gtest_filter=HighPcodeGraph.*` — passed; 6.7 s.
- `.\build.bat decompiler --test --gtest_filter=DecompilerLowPcode.DecompilesLoadAndStoreDirectly:DecompilerFrontend.MaterializesProviderPcodeAndFlow` — passed; 6 CTest entries, 19.6 s. The build emitted three existing `C4834` ignored-`nodiscard` warnings in `decompiler_integration_tests.cppm`.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.RuntimePatchEntryFieldAppearsInFunctionHypothesisList` — the CMake build reached linking but could not replace the live `build/recode-backend.exe` (`LNK1168`). CTest nevertheless ran the rebuilt `recode_runtime_rpc_tests`; the selected B00 test passed in 21.448 s and asserted one owned DFG after repeat export plus a resolvable `iop` operation link. Two selected patch test executables ran zero matching cases. Total command wall time was about 67.7 s. The wrapper returned exit code 0 even though the backend link step reported failure; this is recorded as a failed backend link, not as a successful executable build.
- `.\build.bat core --test --gtest_filter=...` and `.\build.bat decompiler ...` are focused suites; a full-project CTest pass was intentionally not repeated. The previous checkpoint's full run took about 30 minutes and had unrelated remaining failures.
- `.\tidy.bat core --check` — failed twice (5.45 s and 5.14 s); exact MSVC `.ifc`/`struct_field` failure is recorded above. Second run retrieved the untruncated diagnostic.
- `.\tidy.bat decompiler --check` — exited 0 in 4.64 s, but processed 0 files and skipped all 132 module consumers because clang-tidy cannot parse the MSVC `.ifc` imports. This is a tooling limitation, not evidence that the modified decompiler modules passed static analysis.
- `.\tidy.bat rpc --check` — exit 0, 4.19 s; processed 2 files and skipped 86 module consumers, including the modified RPC modules. This does not claim static-analysis coverage of those skipped module consumers.
- Final backend `git diff --check` passed; intermediate diff-check count was not retained.
- The final stale-date scan used `rg` in a compound documentation check and returned its normal no-match exit code 1; the preceding diff check and report-existence check in that command passed, and there were no stale `2026-10-07 UTC`, `22:22 UTC`, or `47 minutes` strings in the audited files.

## Performance and Process Reflection

- Total elapsed task time was approximately **49 minutes**, measured from the report start at 21:32:59 UTC to the final update near 22:22 UTC. The total includes prior investigation and frontend work carried forward into this continuation.
- Estimated task-time allocation: about 17 minutes investigation, 15 minutes implementation and review, 8 minutes build/test execution, 3 minutes waiting/tool orchestration, and 6 minutes documentation/final audit. The category split is an estimate from the activity timeline; individual command timings above are measured by the command runner.
- Five focused core build/test invocations were used in total: four runs of the new identity case (compile failure, pointer-normalization fixture failure, reviewed golden mismatch, then pass) and one passing `HighPcodeGraph.*` group. The extra run after the golden mismatch was deliberate because the generated/fixed diff had to be reviewed before baseline update.
- The full `rpc` mode unexpectedly traversed 567 Ninja actions because the changed serializer sits in the backend's dependency closure. The live executable lock blocked final publication after the test binary rebuilt; a dedicated temporary build/publication root would have avoided the lock, but was not used because a fresh build would repeat the broad dependency closure and the service-level integration case already passed.
- No parallel agents or worktrees were used. No rebase or merge conflict occurred. The existing live extension remained running and was not disturbed.
- For a similar task, inspect the live process lock before requesting a publication-mode RPC build, and add the pointer-noise test next to the semantic DFG identity tests before wiring a full backend rebuild.

## Final Outcome

Completed the requested current slice: equivalent native DFG exports now reuse semantic IDs despite changing process pointer addresses; `iop` references remain navigable; the `+0x8` versus `+0x10` evidence is explained; StructField and SameType descriptions are more informative; CallTarget/ABI/field/SameType graph actions and clickable Listing navigation are implemented; focused core, decompiler, RPC, and frontend regressions pass.

The durable project may still display records written under the old pointer-bearing IDs. No destructive migration or broad history grouping was added. A migration or carefully scoped UI grouping remains an explicit higher-priority follow-up; it must retain owner, scope, callsite, and evidence distinctions. The full integration plan remains in progress beyond this slice, particularly broader SameType linking, call/return context, aggregate layout resolution, history migration, and scale measurement. A newly linked `recode-backend.exe` and manual real-extension UI session remain unverified because the current live backend owns the published executable. Core clang-tidy coverage remains limited by the module toolchain behavior described above.
