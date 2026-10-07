# Plan: Diagnose the Unrooted Memory Access in FUN_140001B60

## Scope

Find why the snapshot analyzer rejects `FUN_140001B60` with an unrooted load/store error when its recovered zero-argument call to `FUN_140001B40` disagrees with the callee's two-parameter prototype. Fix the narrow cause without making unsupported memory effects appear safe, and add production-path regression tests. Follow the user's plan-review-before-implementation requirement and do not run VS Code E2E tests.

## Work Plan

1. [x] Inspect the supplied operation context if available, then trace the exact diagnostic through snapshot validation, p-code pointer-origin analysis, direct-callee ABI inference, and mock effect/input handling.
2. [x] Read the existing focused snapshot/RPC tests and relevant feature documentation; determine whether the failure comes from caller root proof, callee parameter recovery, or propagation of callee memory effects.
3. [x] Review and finalize this plan against the actual validation/data-flow contracts before editing implementation code.
4. [x] Add a focused regression that reproduces the failure using the analyzer trace or the narrowest production-supported fixture available.
5. [x] Implement a conservative fix that preserves the caller's observed input/output semantics and the callee's captured return while refusing to invent pointer roots or silently model unobserved effects.
6. [x] Run the focused integration/RPC tests plus formatting and read-only static analysis for the modified module; do not add or run VS Code E2E tests.
7. [x] Review the final diff and update this plan and the execution report with validation results and limitations.

## Acceptance Criteria

- Snapshot creation for `FUN_140001B60` no longer fails solely because the direct callee's recovered call-site argument list is empty while its prototype has two parameters, if the caller's own pointer-backed accesses are provable.
- The generated mock result remains associated with the call's real return value, and any caller-visible memory effects are recorded only when their roots and effect boundaries are provable.
- Regression coverage reproduces the supplied failure and verifies the repaired behavior through the supported snapshot path.
- Unsupported/unrooted accesses remain fail-closed; VS Code E2E tests are not created or run.

## Plan Review

Reviewed 2026-10-05 00:59:48 UTC against Tempo trace `9fe6bd5e2de4fe7119f3bee8be45a623` for operation `op_87e42151-5c17-4cc2-9a2e-79e3e7a6fda9`, `trace_test_snapshot_proof.cppm`, the existing Windows x64 register map in `services/decompiler/src/decompiler.cppm`, and current production RPC snapshot tests.

- The Tempo trace confirms both `FUN_140001B60` and `FUN_140001B40` decompiled successfully; the one target invocation was rejected by snapshot proof with unsupported diagnostic code 3. The aggregate trace reports no snapshot created and no target execution failure, which is consistent with the user-provided unsupported diagnostic occurring before TTD replay.
- `analyze_pointer_memory_accesses` promotes a signed/unsigned eight-byte scalar parameter to an opaque object root when fixed-offset p-code uses it as an effective address. At each direct `CALL`, it then erases every origin whose storage space is `register`. A pointer held in a Windows x64 callee-saved GPR therefore loses its proof just as completely as one held in volatile RCX/RDX/RAX. The later field load in the supplied caller can consequently hit the exact “load or store is not rooted” rejection.
- The repository's x86-64 register map names RBX, RBP, RSI, RDI, and R12-R15 at stable offsets. Windows x64 preserves these integer registers across a compliant direct callee. The fix should retain only full-width pointer origins in those GPR slots across the validated direct-call boundary and continue invalidating volatile registers. Stack/unique-space facts continue to behave as before.
- The caller's post-call field read is still subject to the existing precise mock-effect rule: only a typed pointer argument proven to alias that same root can attribute observed changed bytes to the mock. The supplied callee's recovered `int8` parameter is a scalar for call-plan purposes, not a resolved pointer; its internal writes to `param_1 + 8` and `DAT_14000302c` must not be imported into the caller model unless the caller proof explicitly observes them. The scalar call return remains captured from its verified RAX ABI slot.
- The existing production RPC integration test pattern accepts the same local analyzer `.run` through `TTD_TEST_TRACE`, copies it under the suite-owned project, and invokes `traceTestSnapshot/create`. Add the B60 regression there, assert its caller-owned object input/output and captured mock result, and first run it against the unfixed proof to confirm the reported rejection.

Plan accepted for implementation. Keep the fix limited to Windows x64 nonvolatile integer-register origin survival at a direct call boundary; do not bypass pointer proof, reinterpret integer callee arguments as pointers, or inspect the callee body for caller effects.

## Corrected Plan Review — 2026-10-05 01:17:05 UTC

The first implementation hypothesis was disproved by the RPC regression and a focused dump from the production `instructions/get` method. The returned p-code for `FUN_140001B60` begins at `0x140001B60` with `PUSH RBX`; Sleigh emits `STORE ram[RSP], $U4f900:8` for that instruction before the target's first argument-backed field access. `normalize_snapshot_proof_instructions` currently elides the Windows x64 `CALL` return-address store and `RET` return-address load, but it leaves register-save `PUSH`/`POP` stack accesses in the memory proof. The initial “RBX provenance is erased at CALL” diagnosis was therefore wrong: the proof rejects the unrooted RSP store before it reaches that call.

The revised implementation will normalize only a matched LIFO pair of register-save instructions (`PUSH <register>` / `POP <same register>`) in a Windows x64 body. It will exclude the implicit stack `STORE` from the memory contract and rewrite the matching POP's implicit stack `LOAD` to a `COPY` from the PUSH's saved p-code temporary. This preserves the saved register's actual provenance across the pair and still invalidates the temporary callee-saved register value when the original value was not a proven root. Unmatched pushes, mismatched pops, immediate pushes, ordinary `[RSP+offset]` locals, and other stack memory accesses remain unchanged and fail closed. The pairing must be bounded to exact register operands and matching p-code shapes; it will not infer arbitrary stack aliasing.

The first attempted nonvolatile-register preservation change has no effect on this earlier rejection and will be removed. Keep the real-trace RPC regression as the primary reproduction, remove the temporary p-code failure hook once its evidence is recorded, then rerun the test to expose any later independent issue. Continue only with behaviors covered by the task's acceptance criteria; do not claim success until the real-trace regression passes. VS Code E2E remains excluded.

### Revised work items

- [x] Confirm actual target p-code and locate the first unsupported memory operation.
- [x] Normalize only paired register-save PUSH/POP stack plumbing while preserving saved-value provenance.
- [x] Rerun the production RPC regression and resolve any additional caller-visible mock/effect issue conservatively.
- [x] Run focused validation, formatting, tidy checks, diff review, and update the execution report.

Reviewed against the exact p-code emitted by the analyzer trace, the Windows x64 normalization already present in `trace_test_snapshot_proof.cppm`, and the failing production RPC test. This corrected plan replaces the earlier register-call-boundary hypothesis.

## Corrected Plan Review Addendum — 2026-10-05 01:23:44 UTC

The first attempted normalization compiled but the real-trace RPC regression still returned the same unrooted-access diagnostic. It therefore has not met the acceptance criteria, and the pending change must not be treated as a fix. The trace's exposed instruction listing contains assembly operand text, while the proof relies on analyzed p-code; pairing should use p-code storage identity directly rather than assume the recovered `InstructionOperand` classification is populated for every target instruction.

For the next implementation pass, pair `PUSH` and `POP` only when the p-code shows a full-width register copied into the exact RSP-based PUSH store and the matching RSP-based POP load copied back into the same full-width register storage, with the push/pop nesting balanced. Rewrite the matched store/load as proof-local copies through a dedicated synthetic storage space. This preserves value origin without depending on operand presentation and leaves all unmatched stack accesses untouched. Add the failing instruction address to the unsupported diagnostic while debugging if this exact structural match still does not remove the reported failure, so subsequent investigation does not guess which of the function's implicit stack accesses remains.

Reviewed after the failed real-trace regression and inspection of its production instruction/p-code representation. This replaces the operand-enum matching detail in the previous addendum; the goal remains the same bounded normalization of matched register-save plumbing only.

## p-code-Only Pair Recognition Review — 2026-10-05 01:26:20 UTC

The enhanced diagnostic pinpoints the unchanged failure at instruction `0x140001B60`, with its exact address varnode `register:0x20:8` (`RSP`) and width 8. This confirms the candidate register-save store was still not paired. The snapshot target's function-body instruction has p-code but does not carry the assembly `mnemonic` field used by the current normalization pre-pass, so checking `mnemonic == PUSH/POP` prevents the structural pair from being recognized.

The revised pre-pass will identify the pair exclusively from p-code shape: an eight-byte `STORE ram[RSP]` whose value is an immediately defined copy from a full-width register, followed in LIFO order by an eight-byte `LOAD ram[RSP]` copied back into that same register storage. Both sides must match exactly and the pair must be balanced; otherwise the original memory operations remain untouched. This is stronger than relying on decoded display operands because the actual dataflow identities come from the p-code being proved. Ordinary stack locals use computed effective addresses rather than the exact direct RSP access pattern and remain unsupported; unmatched direct RSP accesses also remain unsupported.

Reviewed against the new diagnostic from the real-trace RPC test and the target's observed storage varnodes. The implementation change is limited to removing the unavailable presentation-mnemonic gate while retaining exact storage, width, address-space, copy-shape, and LIFO checks.

## Root-Cause Confirmation — 2026-10-05 01:40:19 UTC

The p-code-only pre-pass still recognized zero stack accesses; a temporary probe written by the TTD worker confirmed this. Comparing its phase ordering with `normalize_snapshot_proof_instructions` established the cause: raw Sleigh LOAD/STORE inputs can include a leading `const` address-space selector. The main normalization loop removes that selector later, but the new PUSH/POP matcher and stack-access detector run before that removal. Consequently, the proof matcher saw `[const-selector, RSP, value]`, while the actual memory proof later saw `[RSP, value]` and rejected the store.

The correction is to interpret the optional leading constant selector in the pre-pass using the same rule as the existing normalization loop, without mutating raw operations. The matcher will then inspect the exact RSP and value varnodes, retain the existing LIFO/register-identity proof, and leave malformed or unmatched operations untouched. This is now a directly evidenced normalization-order bug, not a call-boundary or callee-argument issue.

Reviewed against the worker probe (zero normalized pairs), the earlier raw `instructions/get` p-code showing a constant space-selector pattern, and the existing later selector-removal code. This correction should be implemented before another trace replay.

## Caller-Saved Versus Callee-Saved Root Review — 2026-10-05 01:42:36 UTC

After selector-aware stack normalization, the RPC regression progressed past the `PUSH RBX` store and its matching `POP RBX` load. The next rejection moved to instruction `0x140001B79`, whose effective address is the unique varnode `$U8f00:8` produced from `RBX + 0x18` after the direct call. The probe confirms one PUSH/POP pair was normalized. This establishes a second, independent root cause: the call-boundary transfer correctly preserved the pointer in the Windows x64 nonvolatile `RBX` register at runtime, but the proof currently erases all register origins at CALL.

Now preserve an origin only when the direct call is validated for this Windows x64 snapshot target, the origin occupies a full-width Windows x64 nonvolatile GPR slot (RBX, RBP, RSI, RDI, R12-R15), and it is an already-proven pointer root. Continue erasing volatile and partial-register facts; do not infer any callee memory effects from register preservation. Keep the stack-pair normalization independently constrained to exact LIFO register storage identity. The real-trace test must then be rerun to determine whether caller observation after a scalar-typed/misrecovered callee requires another safe proof rule.

Reviewed against the new diagnostic at `0x140001B79`, the production p-code `RBX = COPY RCX` before CALL and `INT_ADD RBX, 0x18` after CALL, the probe's one matched PUSH/POP pair, and the Windows x64 register layout already used by the decompiler. This is the first evidence that justifies callee-saved pointer-origin preservation; the earlier pre-stack-fix attempt remains discarded.

## Call-Argument and Caller-Owned Output Review - 2026-10-05 01:53 UTC

The real-trace RPC regression now passes the original address-root proof, including the matched `PUSH RBX`/`POP RBX` pair and the post-call load through preserved RBX. It currently stops at a second, precise contract boundary: the caller reads the same `param_1 + 0x18` bytes it wrote before the call, but the callee prototype exposes no pointer-typed argument for associating that read with mock effects. The bytes are already classified as caller outputs, so the observed caller return and final output can validate them at replay; treating the read itself as an unrooted callee effect is too strict. Any mismatch caused by a real callee mutation remains detectable because the generated mock applies no guessed effect and the target output/return comparisons use the actual trace oracle.

The edited source call has zero arguments, while the direct callee's recovered ABI has two. `FunctionReference::operator()` intentionally accepts the edited call site's actual argument pack independent of the stale declared parameter list, but `SnapshotTestRuntime::verify_call_arguments` currently rejects an empty actual pack when the trace records prototype-derived ABI values. For this explicit zero-argument boundary, allow the mock to be dispatched by callee identity/order and validated by its recorded return plus caller outputs/return; retain argument comparison for every non-empty edited call. Keep captured ABI values in the schema as trace observations, but do not require impossible values from the edited zero-argument expression.

The reviewed implementation will therefore: (1) permit a post-call read only when that exact byte already has a caller-owned target write, relying on the existing expected-output/return boundary check rather than inventing a callee effect; uninitialized caller bytes and unresolved roots remain unsupported; and (2) let SDK mock dispatch skip prototype-argument comparison only when the edited call supplies zero arguments, while preserving callee identity/order, return decoding, effect handling, and output comparison. Add a production RPC regression on the supplied analyzer trace and a Patch SDK runtime test with a stale two-argument mock record but a zero-argument edited call. This preserves the user's return-focused callsite contract without making unknown memory writes appear safe.

Reviewed against the latest regression diagnostic, `SnapshotMemoryRangePlan`/`ByteState` output tracking, `finish_mock_call`'s mock-effect recording, the SDK's intentionally callsite-adapted `FunctionReference`, and `verify_call_arguments`. The prior stack-root and Windows x64 nonvolatile-root changes remain necessary and unchanged. Do not import callee body effects or suppress mismatches in bytes never written by the caller.

## Stack-Pair Scope Review - 2026-10-05 02:00 UTC

Final source review found that the current matched stack-save normalization recognized a full-width register stored at `[RSP]` and later restored from `[RSP]`, but did not yet require the p-code to decrement/increment RSP by exactly the slot width. Although the supplied trace's PUSH/POP pair has those adjustments, the implementation should encode that ABI shape rather than rely on register identity alone; otherwise an unusual stack-local read/write pair could be mistaken for compiler-generated save/restore traffic.

Before completion, tighten the recognizer to require the PUSH-shaped sequence `COPY full-width GPR -> unique`, `RSP = INT_SUB RSP, 8`, `STORE ram[RSP], unique` and the POP-shaped sequence `LOAD ram[RSP] -> unique`, `RSP = INT_ADD RSP, 8`, `COPY unique -> same full-width GPR`, all in the same instruction and in the demonstrated p-code order. The exact CALL fallthrough STORE remains separately elided, while unmatched RSP memory accesses, ordinary stack locals, immediate saves, mismatches, and all non-RSP memory remain untouched and fail closed. Re-run the actual B60 RPC regression after tightening to confirm the proven pair still matches.

Reviewed against the recorded B60 p-code sequence, the current p-code matcher, and the existing restriction that only matched Windows x64 register-save traffic is rewritten. This narrows the already-reviewed implementation without broadening the supported stack-memory surface.

## Final Plan Review — 2026-10-05 02:07 UTC

The exact production regression passes after all reviewed constraints are in place. The normalized save/restore recognizer now requires the complete same-instruction p-code sequence (register copy, exact RSP subtraction/addition by eight, RSP-based STORE/LOAD, and restoration to the same non-RSP register); the supplied `PUSH RBX`/`POP RBX` pair still matches. The caller's full-width RBX root survives the validated Windows x64 call, while volatile/partial roots do not. The caller's previously written field remains a final output oracle, and no unproven callee effect is serialized. The generated caller can dispatch the two-parameter trace mock from its zero-argument source expression by identity/order and captured return; SDK execution also compares the caller output and return.

Final focused RPC and SDK tests passed twice, including once after tightening stack-pair recognition. `git diff --check` passed. Formatting passed for debugger, patch, and RPC. Tidy wrappers exited successfully, but MSVC module interfaces were skipped because clang-tidy cannot consume the project IFCs (zero relevant debugger/patch files were analyzed). No VS Code E2E test was created or run. See the final execution report for per-attempt outcomes and measured/estimated durations.

All reviewed acceptance criteria are complete; no follow-up implementation remains in this task.
