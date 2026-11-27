# Function Body and Thunk Parity Audit

## Scope

- Date: 2026-10-27. Task investigation began at 19:16:22 UTC; the requested review filename timestamp is retained verbatim.
- Reviewer: Kilo Code, function-body audit subagent.
- Reviewed checkout: `C:\RE\wt\analyzer-oracle-min\re`, HEAD `f9c6dbf4`.
- Original source: Ghidra 12.3 under `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra`.
- Scope is `services/analyzers/shared/src/analyzer_context.cppm` function-body following, creation, rebuild/fixup, overlap ownership, placeholder creation, thunk recognition/resolution, and AMD64 `.pdata` provider seeding. This is a read-only source audit.
- The checkout already contained unrelated untracked audit reports. They were not inspected or changed. No source files were changed.
- Assumption: the requested PE behavior is judged against the Ghidra source tree as checked out, and the native function model's `name_source` is the source-priority analogue of a Ghidra function symbol's `SourceType`.

## Inspected Sources and Tests

- Native: [analyzer_context.cppm](../src/analyzer_context.cppm), especially `follow_function_body` (L843-L1014), normalized ranges (L1016-L1045), thunk register tracking (L666-L762), `simple_thunk_target` (L2114-L2216), provider function seeding (L2415-L2500), `.pdata` Listing import (L2690-L2743), placeholder/create paths (L3803-L4523), overlap repair (L4525-L4607), and body rebuilding (L4609-L4755).
- Native types: `services/analyzers/shared/src/analyzer_types.cppm` (`Function`, source metadata, and body representation).
- Native tests inspected, not executed: [function_body_tests.cppm](../tests/function_body_tests.cppm), including thunk-chain repair and overlap ownership cases (L1221-L1554).
- Ghidra: `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java` (L147-L337, L354-L459, L462-L535, L590-L733); `CreateThunkFunctionCmd.java` (L148-L379, L535-L648, L651-L977); `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/FollowFlow.java` (L328-L393, L526-L578, L715-L763); `FunctionManagerDB.java` (L203-L313, L315-L363, L934-L966); `FunctionDB.java` (L106-L143, L299-L309); and `Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java` (L87-L116, L139-L160) plus `AbstractProgramLoader.java` (L450-L466).
- Boundary note from the separate disassembly/listing audit: normal disassembly rejects instruction offcuts/overlaps; direct listing insertion is more permissive; the separate audit owns delay-slot and decoding details. Those implementation details were not re-audited here.

## Findings

### Medium

#### FBP-001: Function-body repair can form cyclic thunk links

- [ ] **Confirmed mismatch.** `rebuild_function_body` may recursively create a missing thunk target at [analyzer_context.cppm L4633-L4639](../src/analyzer_context.cppm#L4633), then later classifies the repaired function by assigning `thunk_target` directly whenever the target now exists at [L4704-L4712](../src/analyzer_context.cppm#L4704). The insertion path similarly sets a thunk at [L4490-L4493](../src/analyzer_context.cppm#L4490). Neither link assignment checks the target's existing thunk chain.
- Expected: Ghidra rejects a link that closes a thunk cycle. `FunctionManagerDB.setThunkedFunction` follows the referenced function's thunk chain and throws when it reaches the function being updated (`FunctionManagerDB.java` L337-L344).
- Reproduction scenario: two decoded functions A and B each have a terminal direct jump to the other, with B already represented as a provider placeholder. Repairing B can create A as a thunk to the existing B; after that recursion returns, B's rebuild sees A and marks B as a thunk to A. The native graph becomes A -> B -> A.
- Impact: native function metadata violates Ghidra's acyclic thunk-link invariant and answers thunk-target/fixup queries differently. `effective_call_fixup_name` currently has its own visited set, so this finding does not claim that this helper hangs.
- Root cause: native recognition treats target existence as sufficient proof of a valid thunk relationship; Ghidra validates the relationship in the function manager when setting the thunk link.
- Concrete fix: route every thunk assignment through a cycle-checking operation that follows existing `thunk_target` links and refuses a link reaching the source entry. On rejection, preserve the ordinary-function/body-repair result rather than publishing a cyclic thunk.
- Regression risk: rejecting a cycle must not reject valid multi-hop acyclic thunk chains or IAT-backed thunks. Existing chain coverage includes [function_body_tests.cppm L1439-L1496](../tests/function_body_tests.cppm#L1439).
- Validation: source comparison only; no runtime or test execution was authorized.

#### FBP-002: Terminal call thunks are rejected before Ghidra's terminal-flow handling

- [ ] **Confirmed mismatch.** Native `has_thunk_side_effects` rejects every `CALL`, `CALLIND`, and `CALLOTHER` p-code op at [analyzer_context.cppm L701-L719](../src/analyzer_context.cppm#L701), and `simple_thunk_target` invokes this rejection before examining the instruction flow at [L2148-L2151](../src/analyzer_context.cppm#L2148). Ghidra first accepts an initial simple unconditional jump or terminal call without checking p-code side effects (`CreateThunkFunctionCmd.java` L565-L583, L836-L845); its final-flow handler also distinguishes terminal calls from nonterminal calls (`L763-L827`).
- Expected: a direct or computed terminal call that Ghidra recognizes as a thunk should not be rejected solely because the terminal transfer is represented by a p-code CALL/CALLIND op.
- Impact: terminal-call thunk encodings are retained as ordinary functions, losing thunk identity and target linkage. This concerns processor encodings that expose `CALL_TERMINATOR`/`COMPUTED_CALL_TERMINATOR`; the common x86 tail-jump path is not affected.
- Root cause: the native side-effect filter treats the terminal transfer operator as an interior side effect before classifying flow termination.
- Concrete fix: distinguish p-code call operators that encode the final terminal transfer from interior calls, and preserve Ghidra's initial single-instruction shortcut and final terminal-call acceptance while continuing to reject nonterminal calls and unrelated side effects.
- Regression risk: do not turn an ordinary call with fall-through or a multi-call wrapper into a thunk. Cover both direct and indirect terminal-call forms and a nonterminal negative case.
- Validation: source comparison only; no runtime or test execution was authorized.

#### FBP-003: `.pdata` placeholders lose their imported name-source priority

- [ ] **Confirmed metadata mismatch.** Ghidra's `ImageRuntimeFunctionEntries_X86.ImageRuntimeFunctionEntry_X86.markup` calls `AbstractProgramLoader.markAsFunction` for each nonzero, non-chained row (`ImageRuntimeFunctionEntries_X86.java` L139-L150). `markAsFunction` creates a one-byte function with `SourceType.IMPORTED` (`AbstractProgramLoader.java` L450-L459), passed to `FunctionManagerDB.createFunction` and memory-function symbol creation (`FunctionManagerDB.java` L225-L303). Native `seed_provider_functions` directly constructs the equivalent one-byte placeholder without setting `name_source`, leaving the `SymbolSource::default_source` member initializer in effect ([analyzer_context.cppm L2471-L2496](../src/analyzer_context.cppm#L2471); [analyzer_types.cppm L348-L389](../src/analyzer_types.cppm#L348)).
- Expected: the provider-created function retains imported source priority, even when its visible spelling is an automatically generated address name.
- Impact: source-priority-aware native consumers can treat a loader-owned `.pdata` function as weak/default. For example, `services/analyzers/shared/src/non_returning_support.cppm` skips functions whose name source is at least imported (L601-L604); that protection is not activated for these provider seeds. The separate non-returning analyzer audit may report that downstream behavior independently; this finding is the shared provider-state cause.
- Root cause: provider seeding bypasses the placeholder creation path and does not carry the loader's imported source into `Function` metadata.
- Concrete fix: initialize provider-seeded function name provenance to `SymbolSource::imported`, while preserving `signature_source` as default because the loader supplies no function prototype.
- Regression risk: generated names should remain eligible for explicit demangling/name replacement rules that allow replacing an imported mangled name; setting source must not accidentally mark the signature as imported.
- Validation: source comparison only; no runtime or test execution was authorized.

#### FBP-004: Shrinking a body does not remove function-owned variable references

- [ ] **Confirmed side-effect mismatch.** Ghidra `FunctionManagerDB.setFunctionBody` computes the removed address set and removes variable references and function-owned symbols in it before publishing `FUNCTION_BODY_CHANGED` (`FunctionManagerDB.java` L934-L966, especially L957-L965). Native overlap commits rebuild body ranges/starts and CFG/index state through `assign_body_from_starts` and index updates ([analyzer_context.cppm L2080-L2088](../src/analyzer_context.cppm#L2080), [L4455-L4468](../src/analyzer_context.cppm#L4455), [L4671-L4684](../src/analyzer_context.cppm#L4671)); they do not remove stack/register references whose source instruction was carved out. Native stack variables also lack instruction-source provenance (`analyzer_types.cppm` L327-L333), so they cannot currently be selectively retracted.
- Expected: shrinking an owner body removes function-owned variable references and labels associated with removed addresses; downstream reanalysis sees only annotations still belonging to the function.
- Impact: carved-out instruction addresses can retain stale `ReferenceKind::stack`/register annotations and aggregate stack-variable state on the old owner. This makes the native analysis/reference projection diverge from Ghidra even though body ranges and CFG are updated.
- Root cause: overlap edits carry body starts and index pages, but not the address-scoped function annotations that Ghidra invalidates when setting a body.
- Concrete fix: record provenance for function-local variables and references, and invalidate only those whose source addresses leave the body during a committed body edit; retain unrelated memory/data references. Publish the body and annotation changes as one mutation.
- Regression risk: do not erase global references that remain valid for other functions, or stack variables that still have surviving references in the retained body. Existing stack behavior is covered in `services/analyzers/stack/tests/stack_tests.cppm`, but not re-run here.
- Validation: source comparison only; no runtime or test execution was authorized.

### Low

#### FBP-005: Duplicate creation reports failure instead of Ghidra's successful no-op

- [ ] **Confirmed return-contract difference.** After preserving candidate evidence, native `create_function` rejects an occupied entry and returns false (`analyzer_context.cppm` L4167-L4172). Ghidra `CreateFunctionCmd.handleExistingFunction` returns true for an existing non-placeholder function when `recreateFunction` is false (`CreateFunctionCmd.java` L462-L479).
- Expected: an already-satisfied create request is a successful no-op; only a missing/invalid/rejected function should report failure.
- Impact: callers that treat false as command failure can retry or report an error even though the desired function already exists. The native selected function remains unchanged, so this does not itself corrupt body state.
- Root cause: native uses false for duplicate/no-op while the Ghidra command's boolean means success-or-already-exists.
- Concrete fix: distinguish “already exists” from rejected creation in the result contract, or return successful no-op while preserving candidate-proposal evidence and the selected function.
- Regression risk: candidate-selection code must still retain duplicate proposal evidence without overwriting the first selected function. `function_body_tests.cppm` L2651-L2653 currently documents first-snapshot retention; it was inspected but not executed.
- Validation: source comparison only; no runtime or test execution was authorized.

### Critical and High

- Critical: no findings.
- High: no findings.

## Verified Strengths

- Default body following excludes call references, data/scalar/stack references, and `INDIRECTION`, follows jump references and eligible fall-through, and stops at exact function entries. This matches the `CreateFunctionCmd.getFunctionBody(..., includeOtherFunctions=false)`/`FollowFlow` contract for ordinary AMD64 PE bodies (`CreateFunctionCmd.java` L613-L626; `FollowFlow.java` L534-L578, L743-L763; native `analyzer_context.cppm` L891-L974).
- The native directional overlap interval is consistent with `subtractBodyFromExisting`: an earlier owner gives the candidate interval through candidate end; a later owner gives the interval up to `existing_entry - 1`; a one-byte placeholder whose temporary flow body contains the candidate entry is preserved (`CreateFunctionCmd.java` L407-L459; native `analyzer_context.cppm` L4246-L4354).
- AMD64 `.pdata` handling creates 12-byte row data and default begin/unwind references only when the row data is accepted (native `analyzer_context.cppm` L2690-L2743), and seeds only non-chained entries as one-byte provisional bodies. Ghidra also marks only non-chained rows as functions and gives them a one-byte body (`ImageRuntimeFunctionEntries_X86.java` L139-L150; `AbstractProgramLoader.java` L442-L459). Native provider unwind ends are metadata rather than hard flow stops, consistent with function body discovery being flow-driven.
- Native has focused source-level regression coverage for provider boundaries, directional overlap, late thunk repair, imported indirect jumps, and thunk cycles' neighboring acyclic cases; these tests were inspected but not executed.

## Areas Without Findings

- Critical: none identified.
- High: none identified.
- Medium: all identified issues are listed above; no additional confirmed medium findings.
- Low: all identified issues are listed above; no additional confirmed low findings.

## Validation and Residual Risk

- Validation performed: read-only source comparison with line-level checks in the named native and Ghidra 12.3 files; inspected related native function-body tests and the disassembly auditor's interface note.
- Build, tests, static analysis, formatting, and CLI were not run because the user explicitly prohibited them. This is a validation-scope constraint, not infrastructure unavailability or evidence that the algorithm passed runtime tests.
- Not inspected in depth: disassembler/listing implementation, delay-slot construction, full symbol-table import ordering, all analyzer consumers of function metadata, non-AMD64 PE providers, and a live Ghidra/native behavioral differential. These findings therefore do not establish full parity.
- Residual thunk limitations visible in source: native code does not retain Ghidra's program-context initial register values and conservatively rejects some hidden-register-output cases (`analyzer_context.cppm` L725-L728, L748-L755). These were not promoted to independent findings because exact impact on the audited Windows PE cases was not established.
- Remaining risk: all reported impacts are based on source paths and representative scenarios; no runtime fixture or Ghidra command execution verified them in this read-only task.
