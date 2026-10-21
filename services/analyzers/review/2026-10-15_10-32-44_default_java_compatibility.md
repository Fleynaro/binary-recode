# Default Analyzer Compatibility with Original Ghidra Java

- Date/start: 2026-10-15 10:32:44 UTC.
- Reviewer: Codex.
- Reviewed revision: `060d73c8f25317443564c96e6cc07449ea083e64` (`perf(analyzers): optimize large analyses and report bounded progress`). Analyzer source was clean at audit start; unrelated domain/runtime working-tree edits are outside this review.
- Original Ghidra source revision: `d0e188a292887b7a2da58178b43e48cf3feed080`. The inspected Base analysis/function/command and x86 analyzer directories are unmodified in that checkout. Java paths below are relative to `GHIDRA_SOURCE_DIR`; the local source snapshot, rather than a guessed release version, is authoritative for this comparison.
- Scope: every enabled analyzer in [the explicit default profile](../tests/cli/default.json), its README/GHIDRA_PORT, its C++ source and relevant tests, and original Java implementation/helpers under `GHIDRA_SOURCE_DIR/Ghidra`.
- Purpose: identify concrete port differences that can explain missing functions, extra entries, and incorrect bodies in the GTA5 oracle comparison, then propose evidence-based repairs.
- Assumptions: a difference from Java is not automatically a defect; independent architecture and intentional omissions must be distinguished from violations of required behavior. A static-source match is not evidence of GTA5 output equality.
- Validation: source inspection and reference/coverage checks; no analyzer behavior is changed by this review.
- Areas not inspected: disabled analyzer internals except where needed to understand enabled behavior; UI, persistence, and unrelated domain/runtime edits.

## Review Status

- [x] Record exact revision and profile/runtime scope.
- [x] Compare every enabled analyzer with original Java and relevant helpers.
- [x] Inspect cross-cutting body construction, seed selection, and scheduling semantics.
- [x] Rank findings by severity and explain expected oracle effects without claiming unmeasured improvement.
- [x] Verify references, analyzer coverage, and final documentation diff.

## Findings

No critical finding has been established. The following source differences are confirmed; their exact causal contribution requires controlled repair experiments.

### High: DFA-001 — Provider placeholders lack Java's entry-stage body repair

- [ ] Repair and validate.
- C++ evidence: [provider seeding](../shared/src/analyzer_context.cppm) lines 1719–1803 inserts a one-address body and emits `function_added`. [Disassemble Entry Points](../disassemble_entry_points/src/disassemble_entry_points.cppm) lines 56–133 only decodes seeds. [Subroutine References](../subroutine_references/src/subroutine_references.cppm) lines 106–127 repairs an existing placeholder only when it is the target of a processed call reference.
- Java evidence: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java` lines 98–107, 131–133, 195–259 identifies dummy functions, disassembles them, and calls `CreateFunctionCmd.fixupFunctionBody()` on the resulting repair set. Its `doDisassembly()` lines 486–500 also promotes decoded external entry points to functions. Native entry analysis has neither step.
- Expected/actual scenario: a non-chained `.pdata` entry that is reached through data/vtable metadata or a jump but is not a direct call target can retain `{entry}` after its instructions have been decoded. Java's dummy-function repair is not conditional on a processed direct-call target.
- Recorded GTA5 symptom: **32,068 of the 73,849 final body-mismatch rows contain exactly the one-byte native body `{entry}`**. Examples include `0x140001000`, `0x140001374`, `0x140001444`, and `0x140001498`. This is a measured output signature, not proof that all 32,068 share the same cause.
- Independent PE correlation: **32,067** of those one-byte rows are at non-chained `.pdata` entries. The inspected target has 85,231 such entries and 74 chained rows. `AbstractProgramLoader.java` lines 441–458 explicitly describes its one-byte function as a placeholder whose body must later be fixed. This substantially strengthens the placeholder explanation, while one non-provider one-byte mismatch still needs separate attribution.
- Root cause: provisional provider state is admitted into the final function map without an equivalent guaranteed body-materialization stage.
- Recommended repair: track provider placeholders explicitly and run Java-compatible repair after their code is available; preserve entry order, no-return/thunk state, overlap policy, cancellation, and synchronous oracle mutation callbacks. Include PE entry/TLS/external promotion coverage rather than relying solely on PE exports.
- Regression risks/validation: body repair may change owner selection, Shared Return candidates, and inferred no-return evidence. Add a decoded, uncalled `.pdata` function case and a data-referenced entry case; compare their exact ranges with Java before a full GTA5 pass. Do not simply fill every provider interval with bytes.

### High: DFA-002 — Shared body reconstruction has additional native constraints and weaker repair

- [ ] Reconcile body semantics with the original commands.
- C++ evidence: [follow_function_body](../shared/src/analyzer_context.cppm) lines 535–568 imposes `Function::provider_end` as an absolute upper bound. [provider seeding](../shared/src/analyzer_context.cppm) lines 1728–1783 widens that bound to the maximum linked-fragment end. [rebuild_function_body](../shared/src/analyzer_context.cppm) lines 2914–2960 directly replaces ranges/CFG after following flow.
- Java evidence: `CreateFunctionCmd.java` lines 613–626 delegates body discovery to `FollowFlow` with calls/indirection excluded and `includeOtherFunctions=false`; it supplies no `.pdata` end limit. `fixupFunctionBody()` lines 658–704 re-evaluates thunk conversion and, on overlap, invokes `subtractBodyFromExisting()` with restoration on failure. `ImageRuntimeFunctionEntries_X86.java` lines 139–145 marks non-chained starts as functions without imposing an end bound on FollowFlow.
- Impact/scenario: an explicitly reachable block beyond a provider record's bound is excluded natively. A chained fragment numerically below the root is not recovered merely by widening an upper bound. Later body rebuilding can also diverge from Java overlap/thunk repair even when initial creation followed the carving rules.
- Recommended repair: separate provider evidence from flow-discovery constraints, characterize exception-fragment ownership, and reuse the overlap/thunk transaction semantics when repairing a body. Respect the project's independent architecture; reproduce the required listing invariant rather than adding an arbitrary span over unrelated code.
- Regression risks/validation: removing the cap without correct entry/overlap rules can absorb neighboring functions. Test out-of-record reachable blocks, a lower-address cold block, overlapping repair, and flow changes that expose a thunk. The recorded **16,831** mismatch rows with equal native/oracle outer bounds but different internal holes also require checking missing edges; they cannot be explained by an end cap alone.
- Measured applicability: independently reconstructed native upper bounds for provider-backed mismatch entries. Only **11** of their oracle bodies extend above the corresponding bound. For example, `0x140386d64` has bound `0x140386da0` versus oracle maximum `0x140386de3`. The bound is a real compatibility difference but the measured signature does **not** justify presenting it as the cause of tens of thousands of truncated bodies.

### High: DFA-003 — Function Start Search does not preserve corpus/phase/action semantics

- [ ] Correct and validate the pattern pipeline.
- C++ evidence: [load_patterns](../function_start_search/src/function_start_search.cppm) lines 286–305 scans files by filename and loads every `_prepatterns.xml`; it does not evaluate language/compiler constraint XML. Lines 599–602 retain only the first match at one mark; [candidate insertion](../shared/src/analyzer_context.cppm) lines 3891–3900 rejects later properties at that address. Pre Search lines 929–943 only collects candidates. Ordinary Search lines 967–970 scans ordinary patterns only when the shared candidate map is empty. `satisfies_properties()` lines 809–854 commits real disassembly during validation and uses a bounded simplified walk. `satisfies_after()` lines 688–727 tests immediate previous-byte ownership and only `ReferenceKind::data` for pointer constraints.
- Java evidence: `FunctionStartPreFuncAnalyzer.java` uses `prepatternconstraints.xml` through the full parent `added()` implementation at priority 199. The x86 pre-constraints select **no Windows x86-64 pre-corpus**; x86-64 GCC selects the GCC pre-corpus. `FunctionStartAnalyzer.java` lines 223–348 applies all selected actions, uses `PseudoDisassembler.checkValidSubroutine()`, and separates context, disassembly, function results, and possible delayed starts. Lines 379–473 implement predecessor/function-above checks and exclude read/write references from pure-pointer evidence. Lines 794–859 search the selected address set and schedule definite and possible functions separately.
- Impact/scenarios: an irrelevant pre-match can prevent the entire ordinary corpus from being scanned; required pre-stage no-return/thunk actions are delayed past disassembly; first-match retention loses alternative valid actions; validation can define code for a subsequently rejected candidate. The native default's disabled After Code/Data phases do not replace Java's one-time `PossibleDelayedFunctionCreator`.
- Recommended repair: select corpora from actual language/compiler constraints, execute pre-actions at their intended priority, keep ordinary search independent of delayed candidates, preserve per-match action alternatives/context, and use non-mutating pseudo-validation before committing accepted code. Reproduce function-above/fallthrough and pure-data-reference guards.
- Regression risks/validation: broad pattern acceptance can create spurious entries or decode data. Use the original x86-64 Windows corpus and Java vectors for pre/ordinary coexistence, possible starts, multiple actions at one address, read/write pointer rejection, and failed validation with zero listing mutations. In the saved GTA5 run this pipeline created only **23 functions**; the number of missing functions it could recover remains unmeasured.

### High: DFA-004 — Constant propagation omits computed control-flow recovery

- [ ] Implement the missing flow/evaluator contract and validate.
- C++ evidence: [Constant Propagation](../constant_propagation/src/constant_propagation.cppm) lines 406–499 traverses existing `Function::blocks`, evaluates only operations with outputs, clears register facts at `CALL`/`CALLIND`, and publishes constants. It has no `BRANCHIND` reference path, computed-call destination publication, or executable-destination disassembly hook. [x86 Constant Reference](../x86_constant_reference/src/x86_constant_reference.cppm) lines 273–316 implements a separate LEA DATA-reference scan.
- Java evidence: `Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java` lines 970–1088 resolves `BRANCHIND`/`CALLIND`, makes computed flow references, follows recovered jump destinations, and applies call-fixup injections. `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationContextEvaluator.java` lines 186–243 creates pointed-to data and disassembles eligible executable flow targets. `Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java` invokes this full symbolic engine with its x86 LEA specialization; native LEA processing is only a subset of that analyzer.
- Impact/scenario: `mov rax, target; call rax`, or a constant/table-resolved indirect jump, can remain without a native flow edge even though the value itself is known. Subroutine References cannot create a function without the call relation, and FollowFlow cannot include a switch/indirect successor without the jump relation. A `.pdata` placeholder with no CFG is skipped entirely by the native propagator, compounding DFA-001.
- Recommended repair: materialize validated computed calls/jumps and typed data through the shared context, invalidate dependent bodies/CFGs, and run the resulting event fallout to stability. Keep the default decompiler analyzers disabled; these Java symbolic behaviors are part of the enabled x86 reference analyzer and do not require enabling `all`.
- Regression risks/validation: distinguishing an address from an arbitrary integer is essential. Add a resolved indirect call, a non-address register value, a bounded indirect jump/table, a no-return computed target, and late recovered edges that rebuild exact bodies. Measure missing entries and interior body gaps separately on GTA5.

### High: DFA-005 — Reference and Data Reference omit Java's pointer/table/code discovery

- [ ] Port the enabled inherited reference-analysis paths.
- C++ evidence: [Reference](../reference/src/reference.cppm) lines 249–443 emits concrete memory relations. [Data Reference](../data_reference/src/data_reference.cppm) lines 161–183 and 264–338 reads pointer-sized cells from generic explicit data and records DATA relations; its relocation path adds selected pointer-to-pointer objects. Neither performs Java's full target classification, pointer chain creation, subroutine validation, delayed code definition, or `OperandReferenceAnalyzer` address-table processing.
- Java evidence: `OperandReferenceAnalyzer.java` lines 100–108 defaults string/pointer/subroutine/address-table handling on; lines 347–443 examines defined data, pointer/table candidates, already decoded code, and pseudo-validated subroutines; lines 477–508 schedules new code. `DataOperandReferenceAnalyzer.java` extends that entire implementation, overriding only `createFunctions()`.
- Important non-finding: Java `OperandReferenceAnalyzer.createFunctions()` lines 614–622 is itself a no-op in this source revision. Automatically creating every function pointer would **not** be a faithful repair. The missing effect is validated code/table/data discovery and subsequent analysis, including direct calls revealed in newly decoded code.
- Impact/scenario: vtable/callback/data-origin pointers can reveal code not reached from initial entry disassembly. Their bodies and callees remain missing when only a DATA relation is emitted. Java's Reference-internal address-table behavior is independent of the separately disabled `Create Address Tables` analyzer; its absence cannot be explained away by that disabled switch.
- Recommended repair: transfer the inherited target workflow with listing guards, relocation policy, pseudo-validation, pointer/access distinction, and delayed scheduling. Do not treat every defined blob as a pointer array merely because its size is a multiple of pointer width.
- Regression risks/validation: tables and strings can look like code. Pair legitimate callback/vtable targets with arithmetic/scalar and read/write data negatives; verify that data-pointer handling does not blindly create functions. Test both instruction-origin and data-origin paths and their later call-discovery fallout.

### High: DFA-006 — Discovered no-return evidence and fallout repair differ materially

- [ ] Reconcile heuristic scope and damaged-listing recovery.
- C++ evidence: the [Discovered implementation](../non_returning_functions_discovered/src/non_returning_functions_discovered.cppm) walks while `flow.has_fallthrough`, accepts `INT3`, `UD2`, or `debugbreak`, treats a different containing-function owner as a boundary, and performs target-only propagation over candidate functions. Shared lookup and reference indexing live in [non-returning support](../shared/src/non_returning_support.cppm). The shared listing remains append-only after inferred no-return repair.
- Java evidence: `FindNoReturnFunctionsAnalyzer.java` lines 545–620 follows the post-call chain only when `instr.getFlowType().isFallthrough()`; `RefType.java` lines 578–579 defines this as exactly `FALL_THROUGH`, **not** every flow type having fallthrough. The Java predicate tests x86 `INT3`, the next function entry/code-unit crossing, and listing/reference indicators. Lines 335–425 apply target-only fallback to suspicious, below-threshold candidates and rerun detection once when necessary. Lines 138–145 and 169–189 perform enabled-by-default damaged-flow repair using `ClearFlowAndRepairCmd` and protected locations.
- Concrete scenario: a candidate call followed by an ordinary returning call or conditional branch, then an `INT3`, can receive native evidence from beyond that control-flow boundary; Java stops there. This is broader than the already tested special case that stops at an explicitly no-return intermediate call. Separately, stale decoded fallout can continue supplying references, bodies, and false candidates even after the caller body is shortened.
- Recommended repair: implement the exact flow-type distinction, architecture-specific indicator policy, next-entry/code-unit boundary semantics, and provenance-aware clearing/reanalysis of unprotected fallout. Review the native witness retraction mechanism as an intentional incremental adaptation rather than assuming its global fixed point matches Java's candidate selection.
- Regression risks/validation: clearing valid shared/cold code is dangerous. Add returning-call and conditional-branch barriers, `UD2` comparisons, code-unit boundary crossing, legitimate protected code after a no-return call, and invalid speculative fallout. Verify body restoration and no-return classification together before reusing the 900-second full-run guard.

### High: DFA-007 — The enabled Call-Fixup Installer receives no production rules

- [ ] Connect compiler-spec rules and actual existing no-return handling.
- C++ evidence: [builtin registration](../analyzer_builtin.cpp) line 56 default-constructs `CallFixupInstallerAnalyzer`; [its constructor/early exit](../call_fixup_installer/src/call_fixup_installer.cppm) lines 107 and 129–133 leave the rules empty and return immediately. The CLI supplies options but no rule injection. Supplied-rule tests exercise an adapter unavailable through this default construction path.
- Java evidence: `CallFixupAnalyzer.java` lines 436–458 derives targets from the active compiler specification's `PcodeInjectLibrary`. Lines 88–124 process both newly assigned and pre-existing fixups, existing no-return flags, and calls through thunks. Lines 136–139 also repair fallout using protected locations.
- Impact/scenario: a recognized helper whose compiler-spec fixup changes fallthrough or symbolic call behavior receives no corresponding native behavior, even though the config says the analyzer is enabled. The recorded GTA5 callback time of approximately 2.5 ms is consistent with the source's immediate no-rule return; it is not evidence of completed compiler-spec analysis.
- Recommended repair: supply the chosen compiler-spec target/payload metadata through the real registry/context boundary, preserve already applied fixups, repair thunk callers, and connect injections to symbolic evaluation where required. Do not fabricate helper rules from oracle names.
- Regression risks/validation: fallthrough metadata controls both false no-return suppression and real no-return marking. Add an aggregate-default registration test with a real compiler-spec rule, an existing no-return function without a name match, and a thunk caller; retain the supplied-adapter unit cases.

### High: DFA-008 — Shared Return's scan approximation and flow gates are not Java-equivalent

- [ ] Correct the source-selection semantics and retain deterministic mutation order.
- C++ evidence: [discover_contiguous_targets](../shared_return_calls/src/shared_return_calls.cppm) lines 463–466 always rejects sources inside a single-range body. Candidate references are copied in reference-vector insertion order, lines 599–623. [process_jump_to_function](../shared_return_calls/src/shared_return_calls.cppm) lines 325–351 requires decoded `FlowKind::branch`, rejecting computed jumps and opted-in conditional branches even when their reference guards pass. Lines 425–428 consider conditional-jump targets only.
- Java evidence: `SharedReturnAnalysisCmd.java` lines 82–98 constructs a scan set around the event-selected functions; `checkAboveFunction()` lines 340–352 adds the complete interval from the previous entry through the current entry **without removing that previous function's contiguous body**. `checkBelowFunction()` removes the current contiguous body from its own added interval; it is not a universal source-owner exclusion. Sources are visited in address order. Lines 419–489 accepts eligible jump references with one flow and no existing override, including computed jumps; lines 139–149 rejects any conditional incoming flow when the option is off.
- Concrete scenario: for a newly selected function F2, Java may examine a jump inside preceding contiguous F1 that crosses F2 to an uncreated target. Native's unconditional source-owner guard rejects that source. Full-context scanning and reference-insertion order also expose candidates to different earlier ownership mutations from Java's selected scan set.
- Recommended repair: construct the equivalent selected interval union, iterate sources/destinations in the original relevant order, test effective instruction/reference flow rather than direct-branch-only decode, honor all conditional incoming flows and pre-existing overrides, and model cold-entry exclusions. Retain index optimizations after the selection semantics are proven.
- Regression risks/validation: this pass created 37,066 functions in the saved GTA5 run, so small selection differences have wide downstream effects. Test the F1/F2 scenario, late target creation, computed jump to a known entry, opted-in conditional jump, and reference insertion order permutations. Shared Return's existing single-flow and exact-owner tests remain useful but do not cover these Java cases.

### Medium: DFA-009 — Retained constant facts can outlive their control-flow validity

- [ ] Give facts validity/invalidation semantics rather than treating history as current state.
- Evidence: [Constant Propagation](../constant_propagation/src/constant_propagation.cppm) lines 435–529 publishes `path_stable` facts during worklist iteration, before every predecessor is necessarily joined, and appends no invalidation for an unknown or later incompatible write. Its descriptor listens to code/function additions, not `function_changed` or `flow_changed`. [Reference resolution](../reference/src/reference.cppm) lines 86–113 selects the newest **usable mapped** preceding fact, so it can fall back past a later non-address value. [x86 fact indexing](../x86_constant_reference/src/x86_constant_reference.cppm) lines 99–189 groups only by varnode/address and append order, with no `function_entry` key or kill records.
- Expected/actual scenario: a register holding a pointer is overwritten with an unknown or integer value; an older mapped fact can still be chosen by a later memory/LEA lookup. A conflicting join can leave an earlier emitted stable fact in history, and an earlier function can supply a fact to a later one through the x86 global lookup. Java evaluates references in the symbolic context of the current instruction/function (`X86Analyzer.java` lines 55–74), rather than selecting arbitrary preceding history.
- Impact: spurious data/access relations can change no-return evidence and future pointer/code discovery. Missing edges/body repair can leave constants stale. Current GTA5 impact is unmeasured.
- Repair/risks/validation: key results to a function/CFG generation and instruction context, publish final joined facts or explicit kills, invalidate on body/flow changes, and choose the latest value before deciding whether it is an address. Test two functions sharing a register, overwritten values, divergent diamond joins, and late body changes; preserve valid exact-path references.

### Medium: DFA-018 — Thunk recognition and thunk bodies lose original semantics

- [ ] Reconcile recognition, body coverage, and imported targets.
- Evidence: [native thunk recognition](../shared/src/analyzer_context.cppm) lines 411–425 rejects any register output, while `simple_thunk_target()` lines 1619–1648 can still accept multiple side-effect-free instructions leading to a jump. [create_function](../shared/src/analyzer_context.cppm) lines 2427–2430 then reduces a recognized thunk body to the entry instruction alone. `CreateThunkFunctionCmd.java` lines 594–645 tracks register definitions/uses rather than rejecting all register writes; lines 764–827 ignores consumed/hidden outputs, and `CreateFunctionCmd.java` lines 332–368 passes the discovered flow body to thunk creation. Its `handleExistingFunction()` lines 462–479 also repairs/reclassifies placeholders; the native occupied-entry path lines 2579–2583 returns without selecting its newly computed proposal.
- Concrete scenarios: `NOP; JMP target` is accepted by the native recognizer but its selected body can omit the JMP. `MOV register,target; JMP register` requires the original register-use and symbolic target semantics and is rejected by the blanket native side-effect rule. Existing placeholders repaired through `rebuild_function_body()` do not receive Java's equivalent thunk re-evaluation.
- Impact: too-short thunk bodies, missing thunk targets, incorrect ordinary-versus-thunk classification, and missed inherited no-return/fixup behavior. The missing oracle inventory includes 2,676 thunks, but their individual causes have not been reproduced.
- Repair/risks/validation: preserve all proven thunk instructions, apply register-use/hidden-register rules and actual external-function identity, and reclassify eligible existing functions. Test NOP+jump, temporary-register indirect jump, true memory side effects, circular thunk chains, and imported IAT thunks; avoid assuming every tail jump is a thunk.

### Medium: DFA-010 — Known-name no-return does not consume the current symbol model

- [ ] Reconcile primary-symbol, namespace, and COFF address behavior.
- Evidence: [Known marking](../non_returning_functions_known/src/non_returning_functions_known.cppm) scans exports, COFF rows, and external symbols, not the full current `context.symbols()`/function-name state. It converts `CoffSymbol::value` directly as an image RVA, ignoring the owning section base. Java `NoReturnFunctionAnalyzer.java` lines 73–105 iterates primary symbols in its selection, and lines 123–132 excludes arbitrary class namespaces. Java's name catalog is selected by `NonReturningFunctionNames` constraint files; native uses a PE-only file/fallback set.
- Impact/scenario: a non-exported helper recognized later by FID/demangling can miss catalog marking. A class method named `exit` must not be marked just because the leaf matches. A COFF symbol value is section-relative and can currently point native no-return state at the wrong VA. The fallback PE names match the inspected PE name file; the fallback's existence alone is not a GTA5 defect.
- Repair/risks/validation: resolve section-relative symbol values correctly, distinguish primary aliases and namespace eligibility, and process relevant new names at the appropriate analysis stage. Test a late internal helper, a same-leaf class method, two sections with equal offsets, and existing imported/user name precedence.

### Medium: DFA-011 — Function ID drops relation evidence and changes name selection

- [ ] Preserve matching context and applicable label policy.
- Evidence: [native FID query](../function_id/src/function_id.cppm) line 393 constructs `FunctionContext{hash, {}, {}}`, although [the database](../../function_id/src/database.cppm) lines 389–429 can score parent/child hashes and reject `force_relation` records with no child match. Lines 343–345 impose a separate 10-instruction minimum. Lines 397–426 concatenate names across matching databases, then sort them lexicographically while keeping scores from the best database. `apply_match()` lines 154–162 uses the first sorted name and a fixed maximum of three aliases. Java `FidService`/`FidProgramSeeker` and `ApplyFidEntriesCommand` preserve relation-based search and highest-score/name-resolution policy; `FidAnalyzer` exposes score/multiple-match thresholds, always-apply, and database-filter options.
- Impact: missing/ambiguous helper labels, name/score association errors, and later no-return/fixup opportunities. FID does not directly discover ordinary local functions or repair bodies, so it is secondary to DFA-001/004/005. Event-cache correctness must be reconsidered if relation evidence is added; unchanged instruction starts will no longer be the complete dependency key.
- Repair/risks/validation: supply parent/child context, retain name-to-score provenance across databases, preserve Java ambiguity/source rules, and make cache invalidation cover those dependencies. Use conflicting databases, a relation-required record, short-but-strong contextual matches, and metadata-only cache reuse with imported/user aliases.

### Medium: DFA-012 — Stack analysis is a textual linear walk instead of symbolic CFG analysis

- [ ] Replace the simplified stack state with the required semantic model.
- Evidence: [Stack](../stack/src/stack.cppm) lines 153–253 visits sorted instruction addresses with one SP/frame delta, recognizes only selected textual allocation/frame operations, and creates slots from printed displacements. It tracks only `push/pop rbp` for push/pop adjustment, not general saved registers or call/purge effects. Java `NewFunctionStackAnalysisCmd.java` lines 261–362 uses `SymbolicPropogator` and stack-register-aware evaluator callbacks, and protects existing variables through `isProtectedVariable()`/merge logic.
- Impact: incorrect offsets/widths and stale variables after branch joins, repeated allocations, or body changes; mainly stack/signature/report artifacts rather than the current entry/range oracle. The one-fixture native test does not establish semantic equivalence for arbitrary GTA5 functions.
- Repair/risks/validation: use stack-depth facts per instruction and CFG path, calling-convention purge effects, register aliases, and source-aware variable merging. Test non-RBP pushes, diamond branches with equal/unequal SP depth, dynamic frame pointers, LEAVE, and preservation of imported/user variables.

### Medium: DFA-013 — ASCII recognition replaces the Java model with unrelated heuristics

- [ ] Restore model scoring and the declared option contracts.
- Evidence: [ASCII helpers](../ascii_strings/src/ascii_strings.cppm) lines 58–76 require an alphanumeric character and reject dot/@ prefixes or underscore words without whitespace. Those are local heuristics, not Java's model. Java `StringsAnalyzer.java` lines 390–401 uses `StringAndScores`, `NGramUtils.scoreString()` and the model threshold; lines 409–418 allows a compatible common-end substring to be replaced. Native `add_string` is add-only, so `ascii_allow_existing_substrings=true` cannot provide that replacement. `ascii_model_file`, force reload, and one-time lifecycle fields are not equivalent to Java's behavior. The completed-scan cache assumes unchanged listing eligibility, which must be revisited if DFA-006 introduces clearing.
- Width evidence: Java `StringSearcher.java` selects UTF-16 or UTF-32 according to the program's `wchar_t` width even when `allCharSizes=false`. `StringsAnalyzer.java` lines 326–327 and 647–648 uses this searcher. Native string records here always have `character_width=1`; the original analyzer's displayed ASCII name does not imply a one-byte-only implementation.
- Impact: differing strings/data ownership and later code/data boundaries. This is unlikely to account for the bulk of the current provider placeholders; an erroneous accepted string in executable memory can still suppress valid future decode.
- Repair/risks/validation: port/package the model and score contract, implement substring replacement/properties or reject unsupported settings explicitly, and invalidate scan eligibility on clearing/configuration/context changes. Use original positive/negative strings, underscored real strings, dot-prefixed strings, and a compatible suffix case. A model flag must not silently mean an unrelated heuristic.

### Medium: DFA-014 — External-parameter propagation loses ordering and boundaries

- [ ] Correct PUSH association and external signature lookup.
- Evidence: [process_reference](../windows_pe_x86_propagate_external_parameters/src/params.cppm) lines 61–89 gathers preceding PUSH instructions in ascending order and pairs the last N with parameter index 0..N-1. With no owner it scans unrelated preceding code, capped at 64 pushes. Java `PropagateExternalParametersAnalyzer.java` lines 131–150 walks **backward** within the caller body, lines 157–220 skips intervening calls' parameter pushes and stops at labels, and lines 79–99 follows calls through import thunks. Native looks for a local function at the IAT address as its signature provider; production externals do not automatically have such a decoded function. Its test synthesizes an IAT NOP/function and reversed-looking parameter rows, so it does not establish the production ABI association.
- Impact: incorrect parameter evidence/comments and inability to propagate through real imports/thunks. This module is not a primary function-body oracle repair; on x64 the PUSH-only algorithm also does not implement register arguments. Java's own analyzer is legacy x86 PUSH logic, so x64 register support should be a deliberate extension.
- Repair/risks/validation: use the external-function signature model, backward association with nested-call/label guards, and thunk relations; remove cross-function fallback. Compare a two-argument stdcall case and nested calls against Java, then explicitly define x64 behavior. Preserve the distinction between missing signatures and no parameters.

### Medium: DFA-015 — Scalar candidates and pointer value interpretation differ

- [ ] Preserve scalar semantics and offcut-table recovery.
- Evidence: [Scalar Operand References](../scalar_operand_references/src/scalar_operand_references.cppm) lines 182–205 inspects only immediate/address operands and freely converts unmapped values to truncated 32-bit PE RVAs. Java `ScalarOperandAnalyzer.java` lines 105–110 scans scalar objects inside each operand, including memory expressions; lines 200–240 resolves an address in the actual address space and derives the reference type from the instruction. Lines 243–331 salvages selected computed-jump offcuts with `AddressTable`; native rejects them. Native records `ReferenceKind::scalar`, so other modules that accept only `data` can miss Java DATA/read/write meaning.
- Impact: missing table/base relations and speculative addresses for integer values that happen to be valid RVAs. Fixing scalar metadata can expose indirect edges and also change no-return access evidence; it does not itself justify creating functions for all immediate values.
- Repair/risks/validation: retain typed scalar components and relocation width, distinguish explicit image-relative operands from generic integers, preserve effective access/reference type, and port the supported offcut salvage. Test a scaled memory operand, a small/high numeric value that truncates to a mapped RVA, an existing stronger relation, and a real computed-table offcut.

### Medium: DFA-019 — Demangled signatures do not use the target ABI

- [ ] Apply semantic signatures through an architecture-aware storage model.
- Evidence: [native demangler application](../demangler_microsoft/src/demangler_microsoft.cppm) lines 1249–1252 returns after updating an external's name, without applying its parsed signature. Lines 1298–1305 assigns every local parameter `storage="register"`, offset `index * 8`, and size 8, irrespective of its type, target bitness, or calling convention. Java `DemangledFunction.java` lines 444–520 resolves a real function, calling convention, parameter/return types, and applies `ApplyFunctionSignatureCmd`; external functions are supported by that same signature path. Its class/thunk handling also changes relationships that native namespace strings alone cannot represent.
- Expected/actual scenario: a PE32 `__stdcall` function with two integer parameters must not acquire two synthetic 8-byte register parameters. A decorated imported function should expose more than its short name when signature application is enabled. The parsed name can be correct while the resulting function model is wrong.
- Root cause/impact: the parser adapter bypasses compiler-spec signature allocation and the external-function model. This primarily affects lifting, stack/argument propagation, and generated reports; no current GTA5 body mismatch has been attributed to it.
- Repair/risks/validation: retain unknown storage until an ABI allocator can assign it, apply supported external signatures, preserve source precedence and thunk relationships, and explicitly mark unsupported grammar/layout cases. Compare PE32 stdcall/thiscall, x64 integer/floating arguments, decorated external imports, varargs, and user/imported signatures with Java. Do not label a parser-only success as correct ABI application.

### Medium: DFA-020 — Resource argument recovery can cross unsupported flow boundaries

- [ ] Bound recovery to a proven instruction path and document unsupported original paths.
- Evidence: [x64_register_value_before](../windows_resource_reference/src/windows_resource_reference.cppm) lines 234–267 walks backward through the global ordered instruction map. Its stop list covers direct/conditional branches, calls, and returns, but omits `indirect_branch`; it does not require neighboring instructions to be contiguous or belong to the caller. The original `WindowsResourceReference.java` resolves values through a `HighFunction` and follows COPY/CAST/MULTIEQUAL/parameter definitions (including lines 647–727), rather than borrowing any numerically preceding definition. Native also lacks the script's wrapper/parameter recursion and full thunk/call lookup.
- Expected/actual scenario: an IAT resource call after an undecoded gap, function boundary, or indirect jump can inherit an unrelated earlier register constant. A resource ID flowing through a wrapper or a merge can conversely be missed. The bounded 256-instruction/eight-definition search controls cost but does not establish reachability.
- Root cause/impact: textual backward search substitutes for semantic def-use and has incomplete fail-closed boundaries. Consequences are wrong/missing resource references and data annotations; this is not a demonstrated primary cause of missing GTA5 function bodies.
- Repair/risks/validation: reject crossings of owner/gap/unsupported-flow boundaries now, then introduce the required def-use path if full original coverage is wanted. Keep a limited fast path explicitly documented. Test indirect-jump and gap negatives, two adjacent functions with equal register names, wrapper propagation, and conflicting merge values; retain the existing full-width LEA/copy positives.

### Medium: DFA-021 — Constant memory state and the fixed iteration bound are incomplete contracts

- [ ] Correct memory invalidation and make incomplete propagation explicit.
- Evidence: [constant evaluation](../constant_propagation/src/constant_propagation.cppm) lines 52–55 formats invalidation keys as `space:offset:size`, while LOAD/STORE keys omit size (lines 124–130 and 318–340). Lines 462–475 preserve known memory across calls and leave an old value intact when a STORE has an unresolved value/address. A known narrow STORE also replaces a whole-address value without a byte-range/width model. The worklist stops after 4,096 dequeues per function (lines 435, 529–531), independently of the CLI's instruction/event limits. Telemetry counts limit hits, but published results remain partial. Java's symbolic engine uses `VarnodeContext`/memory state and instruction-sensitive call/evaluator behavior; the native model is not an equivalent substitute.
- Concrete scenario: `STORE [p]=known; STORE [p]=unknown; LOAD [p]` can reuse the first value. Similarly, a callee that writes `[p]` does not invalidate it. A large/revisited CFG can leave reachable blocks unprocessed even in an otherwise unlimited CLI run. These source scenarios are established; their frequency in the saved GTA5 run has not been measured.
- Impact: stale constants can produce false references, and silent partial propagation can miss flow/data evidence after DFA-004 is implemented. Register-only unknown-write tests do not exercise this memory contract.
- Repair/risks/validation: define byte-width/address-space aliasing and conservative kills for uncertain writes/calls; separate analysis convergence, cancellation, and an explicit resource budget. Surface incomplete-function counts in progress/summary and avoid presenting their facts as complete. Test same-address unknown writes, overlapping widths, call clobbers, and a CFG exceeding the work bound. Java's default writable-memory access is enabled in the inspected source; merely reading writable image bytes is not the incompatibility asserted here.

### Low: DFA-016 — Embedded JPEG validation is weaker than its documentation states

- [ ] Correct the parser contract or narrow the stated guarantee.
- Evidence: [jpeg_length](../embedded_media/src/embedded_media.cppm) lines 180–196 checks JFIF bytes, then accepts a `FF DA` marker followed eventually by `FF D9`; it does not parse segment lengths, scan entropy escaping, or decode an image. Java `JPEGDataType.java` lines 50–66 uses `ImageIO.read()` and consumed input length. The current GHIDRA_PORT claims structural segment validation stronger than the actual implementation.
- Impact: malformed signature-like bytes can be claimed as media data and block later decode. Four media objects were reported in the saved GTA5 run; no evidence attributes a current function mismatch to them.
- Repair/risks/validation: implement bounded structural validation and accurately document the remaining decoder difference, or use an appropriate existing vcpkg-integrated decoder. Add malformed segment/embedded-marker negatives and compare actual consumed lengths. Avoid adding a dependency solely for unrelated valid media families.

### Low: DFA-017 — Port evidence and option documentation are stale/incomplete

- [ ] Synchronize after behavior decisions.
- Missing `GHIDRA_PORT.md`: Function Start Search, Constant Propagation, Data Reference, and Stack. Both no-return phase fixture directories lack independent top-level README files; the implementation and actual module documentation are in the shared `non_returning_functions` module.
- Shared Return GHIDRA_PORT says the two contiguous/conditional options are not exposed, but [default.json](../tests/cli/default.json) and source use both fields. Function Start README says an empty pattern option disables analysis, whereas `resolve_pattern_root()` loads the bundled corpus. Several original-source relative links target a `Ghidra/` directory absent from this checkout instead of explaining `GHIDRA_SOURCE_DIR`.
- Impact: previous claims of compatibility can hide inactive adapters, pending helpers, and incorrect expected defaults. Documentation does not fix output by itself; use this audit's source evidence when prioritizing repairs.
- Validation: check configuration-to-option consumers and all source links when each owning module is repaired. Keep the independent binary-lifting architecture goal, and explicitly record intentional deviations rather than describing partial coverage as equivalent.

### Oracle provenance and measured symptom inventory

The GTA5 oracle [SUMMARY.md](../../../tests/ghidra_analysis_oracle/data/report/gta5/SUMMARY.md) explicitly says it was exported from an **already analyzed open program** and that export did not run analysis. Its recorded compiler specification is `windows`, and `functions.json` records `x86:LE:64:default`. The export does not establish which analyzer settings, manual edits, additional extensions, or prior analysis phases produced that program. Default-port parity can improve the native analysis, but equality with this inventory must not be assumed solely from matching a nominal preset.

The [saved mismatch report](../tests/cli/reports/gta5_default_oracle_mismatches.md) contains 73,849 body mismatches, 37,315 missing entries, and 68 unexpected entries.

The [saved summary](../../../build/analyzer_cli_results/gta5_owner_page_hash_index_summary.json) records 169,485 expected functions, 132,238 native functions, 58,321 exact matches, and 6,185,347 decoded instructions. Analysis took 745.038 seconds; the complete CLI run took 770.232 seconds. This is the existing completed baseline, not a new audit-time benchmark. Its configuration is the default selection with instruction/event/error budgets lifted and a 900-second analysis deadline; the ordinary checked-in preset still has finite instruction/event limits and zero allowed oracle errors.

A read-only parse of the complete saved body table found:

| Output signature | Rows | Interpretation limit |
| --- | ---: | --- |
| Native body is exactly `{entry}` | 32,068 | Strong placeholder symptom; ownership/origin still needs tracing |
| Same outer bounds, different interior ranges | 16,831 | Missing/extra internal flow, listing, or manually adjusted body evidence |
| Native maximum is below oracle maximum | 53,263 | Includes placeholders; not an independent set |
| Native maximum is above oracle maximum | 3,012 | Possible over-expansion, missing boundaries, or oracle history |

These categories overlap. No sum of these rows is used as an attribution count.

The independent PE check found **zero** missing entries at non-chained `.pdata` starts and 26 of the 68 unexpected entries at such starts. Among missing oracle functions, **23,227** have at most three original instructions, **2,676** are thunks, **16,189** have no local callers, and **21,126** have at least one local caller; only one is marked no-return. These categories overlap and call counts do not reveal whether calls are direct or computed. They support testing leaf/thunk/callback discovery in addition to repairing provider bodies.

The target binary SHA-256 exactly matches `functions.json`'s input SHA-256 (`9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`), excluding a different executable as the explanation for this comparison. The read-only correlation artifact is [build/default_analyzer_java_audit_evidence.json](../../../build/default_analyzer_java_audit_evidence.json). Body mismatches are final-body messages from [OracleIndex::finalize](../tests/cli/analyzer_cli_oracle.cppm) lines 76–100; they are not snapshots of temporary growing bodies. Unexpected-entry messages are also charged online, so a future run that removes transient functions must report that distinction explicitly.

## Per-Analyzer Comparison

### Scope and original source notation

The default configuration enables **23 registered runtime analyzers/phases in 20 implementation directories**. There are 22 true JSON selection fields: the no-return umbrella field is not a separate analyzer, while one Function Start field enables three phases. The table below counts enabled runtime rows, not selection aliases. The saved summary also contains 11 `disabled` rows: the manager still invokes those wrappers, which immediately return without running their disabled algorithms. Therefore presence in `executed_analyzers` or a nonzero invocation count is not by itself proof of enablement. Priority numbers are native values; a lower number runs earlier when work is available.

| # | Runtime name | Priority | Port status for this audit | Findings |
| --- | --- | ---: | --- | --- |
| 01 | Disassemble Entry Points | 200 | Partial: decode retained, function/placeholder stage missing | DFA-001/002/018 |
| 02 | Embedded Media | 200 | Partial: supported families, different validators | DFA-016 |
| 03 | Function Start Pre Search | 199 | Partial: corpus selection and action timing differ | DFA-003 |
| 04 | External Entry References | 398 | Core eligibility preserved; provider/event model limited | Shared DFA-002/018 |
| 05 | Non-Returning Functions - Discovered | 302 | Partial: heuristic scope and damage recovery differ | DFA-006 |
| 06 | Shared Return Calls | 398 | Partial: source scan and eligible flows differ | DFA-008 |
| 07 | Call-Fixup Installer | 301 | Production default has no injected rules | DFA-007 |
| 08 | Subroutine References | 399 | Call filtering largely retained; shared creation differs | DFA-001/002/018 |
| 09 | Non-Returning Functions - Known | 97 | Partial: symbol/namespace/catalog mapping differs | DFA-010 |
| 10 | Function Start Search | 402 | Partial: ordinary search can be skipped | DFA-003 |
| 11 | Function Start Search In Functions | 498 | Partial: delayed search/scope differs | DFA-003 |
| 12 | Constant Propagation | 596 | Partial: fact engine lacks flow/evaluator semantics | DFA-004/009/021 |
| 13 | Scalar Operand References | 598 | Partial: candidate/address/type semantics differ | DFA-015 |
| 14 | Reference | 600 | Partial: relation extraction, missing target workflow | DFA-005/009 |
| 15 | Data Reference | 602 | Partial: pointer extraction, missing inherited workflow | DFA-005 |
| 16 | Stack | 903 | Partial: textual rather than semantic stack analysis | DFA-012 |
| 17 | ASCII Strings | 905 | Partial: model, width, and substring behavior differ | DFA-013 |
| 18 | Condense Filler Bytes | 905 | Core simple-byte path preserved; representation limits | No separate high/medium finding |
| 19 | Demangler Microsoft | 897 | Partial: grammar and ABI application differ | DFA-019 |
| 20 | WindowsResourceReference | 900 | Partial: bounded local recovery rather than full def-use | DFA-020 |
| 21 | WindowsPE x86 Propagate External Parameters | 905 | Partial: association, signatures, and thunk paths differ | DFA-014 |
| 22 | x86 Constant Reference Analyzer | 596 | Partial: LEA subset of registered Java analyzer | DFA-004/009 |
| 23 | Function ID | 799 | Partial: real hashes/database, missing relation policy | DFA-011 |

The eleven excluded registrations are Aggressive Instruction Finder, Apply Data Archives, Create Address Tables, Function Start Search After Code, Function Start Search After Data, Decompiler Switch Analysis, Decompiler Parameter ID, Call Convention ID, Variadic Function Signature Override, PDB Universal, and PDB MSDIA. Their implementations were not audited as default features. A Java helper used by an enabled analyzer remains in scope even if a similarly named standalone analyzer is disabled.

To make original source locations readable without committing local installation paths, these prefixes are relative to `GHIDRA_SOURCE_DIR`:

| Prefix | Original directory |
| --- | --- |
| BaseAnalysis | `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/` |
| BaseDisassembler | `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/` |
| BaseFunction | `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/` |
| BaseFunctionCmd | `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/` |
| BaseUtil | `Ghidra/Features/Base/src/main/java/ghidra/program/util/` |
| BaseString | `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/` |
| BaseDemangler | `Ghidra/Features/Base/src/main/java/ghidra/app/util/demangler/` |
| BytePatterns | `Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/` |
| Model | `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/` |
| FID | `Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/` |

`Prefix/File.java` below means that exact prefix plus that file. Other originals are given with their full source-relative path. Native links resolve in this checkout; original source paths resolve through the environment variable, not a nonexistent native `Ghidra/` directory.

### 01. Disassemble Entry Points

**Inspected:** [README](../disassemble_entry_points/README.md), [GHIDRA_PORT](../disassemble_entry_points/GHIDRA_PORT.md), [implementation](../disassemble_entry_points/src/disassemble_entry_points.cppm), [tests](../disassemble_entry_points/tests/disassemble_entry_points_tests.cppm); original `BaseDisassembler/EntryPointAnalyzer.java`, especially `added()`, `findDummyFunctions()`, `repairDummyFunctions()`, deferred validation, and `doDisassembly()`.

**Transferred:** priority 200, instruction decoding through the shared Sleigh context, executable-memory filtering, entry/provider seed consumption, cancellation, cached completed flow traversal, and aggregate telemetry/progress. The default `respect_execute_flag=true` and manager seeds make PE entry/TLS/provider code reachable without a raw whole-image linear sweep.

**Missing/different:** Java lines 80–135 collects labels and external entries, distinguishes unvalidated/deferred starts, disassembles, and repairs dummy functions. Native lines 56–69 handles memory events as seed work and never performs the final function/body stage. Java lines 467–500 creates functions for decoded external entry points; the separate native External Entry analyzer is narrower and does not repair occupied provider entries. Shared decoding also uses a simpler flow queue/listing model and must obey no-return/fixup state when reanalysis is introduced.

**Oracle consequence and repair:** DFA-001 is the strongest measured first repair: materialize bodies for all eligible decoded provider placeholders, including uncalled ones. Keep explicit provisional state and preserve exact flow ranges rather than converting `.pdata` intervals into bodies. Then address shared overlap/thunk rules (DFA-002/018).

**Coverage gap:** the existing `DisassemblesEntryPointsWithoutCreatingFunctions` case deliberately protects the narrower native contract. Its success cannot establish Java stage parity. Update that contract deliberately and add uncalled provider placeholders, external/TLS promotion, rejected pseudo-starts, cancellation, and repeated disassembly without duplicate mutations.

### 02. Embedded Media

**Inspected:** [README](../embedded_media/README.md), [GHIDRA_PORT](../embedded_media/GHIDRA_PORT.md), [implementation](../embedded_media/src/embedded_media.cppm), [tests](../embedded_media/tests/embedded_media_tests.cppm); original `BaseAnalysis/EmbeddedMediaAnalyzer.java` and relevant `Model/data/{GifDataType,PngDataType,PngResource,JPEGDataType,WAVEDataType,MIDIDataType,AUDataType,AIFFDataType}.java` validation/length paths.

**Transferred:** the GIF, PNG, JFIF/JPEG, WAV, MIDI, AU, and AIFF families; bounded length/header checks; supported RIFF/FORM handling; non-overwriting data creation. PNG CRC validation and its size guard are useful native protections. The fixture checks the supported media types, and negative cases cover malformed PNG and pre-existing listing ownership.

**Missing/different:** native scans initialized mappings globally rather than Java's intersected analysis address set. Validation is implemented separately per family rather than delegated to Java data types/decoders. In particular, the JFIF marker scan is weaker than Java ImageIO validation and weaker than the current port document's description (DFA-016). Consumed object size and accepted malformed cases therefore need independent comparison.

**Oracle consequence and repair:** false data ownership can block later instruction discovery; four objects were produced in the saved run, with no established function-level attribution. Correct/document JPEG validation and add malformed JPEG/length vectors before treating it as an explanation for GTA5's bulk discrepancy. Preserve useful bounded parsers for the other families; a full-image scan alone is not proof of a wrong result.

### 03. Function Start Pre Search

**Inspected:** [README](../function_start_search/README.md), [implementation](../function_start_search/src/function_start_search.cppm), [bundled corpus overview](../function_start_search/data/patterns/README.md), [tests](../function_start_search/tests/function_start_search_tests.cppm); original `BytePatterns/FunctionStartPreFuncAnalyzer.java`, parent `FunctionStartAnalyzer.java`, and the x86 `prepatternconstraints.xml`/pattern files under `Ghidra/Processors/x86/data/patterns/`. This module has no `GHIDRA_PORT.md` (DFA-017).

**Transferred:** distinct priority-199 phase, XML-derived byte/mask alternatives, selected action fields such as no-return/thunk, candidate storage, cancellation, and later reuse.

**Missing/different:** native `load_patterns()` lines 286–305 treats filename suffixes as selection and loads every pre-pattern file. The inspected Java constraints do not select a Windows x86-64 pre-corpus; GCC x64 and 32-bit Windows have their own constraints. More importantly, native `analyze_pre()` lines 929–943 only collects candidates. Java invokes the full parent `added()` pipeline at this early priority, including accepted action/disassembly/function scheduling. Early no-return/context effects can therefore arrive too late natively.

**Oracle consequence and repair:** irrelevant pre-candidates can affect the ordinary-stage gate (section 10); delayed early effects can alter disassembly and body boundaries. Evaluate actual language/compiler constraints and execute accepted pre-actions at their proper stage. A filename-only test corpus cannot validate production corpus selection. Add a Windows x64 selection negative and separate GCC/Windows32 positives, including an early no-return action whose fallthrough would otherwise be decoded.

### 04. External Entry References

**Inspected:** [README](../external_entry_references/README.md), [GHIDRA_PORT](../external_entry_references/GHIDRA_PORT.md), [implementation](../external_entry_references/src/external_entry_references.cppm), [tests](../external_entry_references/tests/external_entry_references_tests.cppm); original `BaseFunction/ExternalEntryFunctionAnalyzer.java` in full, including `added()` and `isGoodFunctionStart()`.

**Preserved core:** requires an existing instruction start; does not disassemble; rejects a predecessor falling through into that address; excludes existing entries; creates functions through the common creator. Priority 398 and the basic default-enabled contract agree. Current tests cover undecoded negatives, scoped decoded exports, generic caller-added entry seeds, non-executable data, fallthrough, and existing user-named functions.

**Limits/differences:** Java receives arbitrary address sets and all symbol-table external entries. The native manager automatically populates exports and accepts generic manually supplied entries; event scope is exact addresses plus a memory-block expansion. Its extra executable/forwarded-export filtering is a PE-oriented adaptation. The fallthrough check uses decoded length/flow flags rather than a full listing fallthrough override API. All created functions inherit the common body/thunk differences.

**Oracle relevance:** no additional high/medium local eligibility defect was established for the supported decoded PE-export path. This analyzer must not be blamed for not decoding code: Java also does not. It does not substitute for EntryPointAnalyzer's broader entry and placeholder work. Retain its guards while testing a no-return fallthrough override, forwarded export, and non-export provider integration when the shared model changes.

### 05. Non-Returning Functions - Discovered

**Inspected:** the [Discovered README](../non_returning_functions_discovered/README.md), [port notes](../non_returning_functions_discovered/GHIDRA_PORT.md), [implementation](../non_returning_functions_discovered/src/non_returning_functions_discovered.cppm), and [tests](../non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm); shared mechanics are documented in [`non_returning_support.cppm`](../shared/src/non_returning_support.cppm). Original sources include `BaseAnalysis/FindNoReturnFunctionsAnalyzer.java`, `BaseFunctionCmd/CreateFunctionCmd.java`, `Model/block/FollowFlow.java`, `Model/symbol/RefType.java`, and protected damage-repair calls.

**Transferred:** threshold 3, existing no-return/call-fixup guards, call-site evidence, no-fallthrough/body rebuilding, target-only inference, and detailed bounded progress. Witness tracking/retraction is a useful native incremental adaptation, not direct evidence of matching Java's candidate selection.

**Missing/different:** `has_fallthrough` permits walking through ordinary calls and conditional branches where Java's exact `isFallthrough()` stops. Native `INT3/UD2/debugbreak` matching is broader than Java's x86 INT3 indicator. Different containing-function ownership is treated as a boundary, while Java uses next entry/code-unit/reference rules. Native scans target-only candidates globally to a fixed point; Java limits this fallback to suspicious candidates and a bounded re-detection pass. Java's enabled `repairDamage` clears unprotected fallout; native only changes selected function/flow state in an append-only listing (DFA-006).

**Oracle consequence and repair:** both premature body truncation and stale extra code/references are possible. Restore exact boundary predicates before expanding the heuristic. Add returning-call/conditional barriers and protected-versus-speculative fallout tests. Existing long-walk, call-fixup, data-gap, and witness-restoration cases are valuable but do not cover those boundaries. This was a slow saved callback family (~132.6 seconds); correctness repairs must preserve bounded feedback and the full-run deadline.

### 06. Shared Return Calls

**Inspected:** [README](../shared_return_calls/README.md), [GHIDRA_PORT](../shared_return_calls/GHIDRA_PORT.md), [implementation](../shared_return_calls/src/shared_return_calls.cppm), [tests](../shared_return_calls/tests/shared_return_calls_tests.cppm); original `BaseFunction/SharedReturnAnalyzer.java`, `BaseFunction/SharedReturnJumpAnalyzer.java`, and `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java`, including both neighboring-function scans.

**Transferred:** tail-jump conversion via `CALL_RETURN`, default contiguous-functions option true and conditional option false, cold/multiple-body discrimination, body/CFG fallout, indexed jump access, and progress. The options are exposed despite stale documentation saying otherwise.

**Missing/different:** the native universal single-range source skip (lines 463–466) is stronger than Java's `checkAboveFunction()` interval scan. Java's `checkBelowFunction()` removes the current contiguous body in a specific scan; that does not justify dropping every single-range owner from both directions. Native `process_jump()` line 350 additionally requires direct `FlowKind::branch`, making eligible computed jumps and the conditional option unreachable there. Candidate iteration/scheduling is not Java's sorted address-set command order. The possible-fallthrough predicate also rejects all decoded terminals where Java checks an exact terminator type (DFA-008).

**Oracle consequence and repair:** the saved run created 37,066 functions through this family, so selection/order changes deserve especially careful comparison. Preserve the indexed implementation but implement Java's actual source intervals, per-direction exclusions, and accepted flow types. Do not delete the contiguous-function guard globally: it protects against splitting legitimate internal branches. Tests already cover holes, cold/multiple ranges, cancellation, and index/page behavior; add the above-neighbor single-range case, resolved computed jump, opted-in conditional jump, and deterministic competing candidates.

### 07. Call-Fixup Installer

**Inspected:** [README](../call_fixup_installer/README.md), [GHIDRA_PORT](../call_fixup_installer/GHIDRA_PORT.md), [implementation](../call_fixup_installer/src/call_fixup_installer.cppm), [tests](../call_fixup_installer/tests/call_fixup_installer_tests.cppm), [production registration](../analyzer_builtin.cpp); original `BaseDisassembler/CallFixupAnalyzer.java`, including compiler-spec target loading and caller/thunk repair.

**Transferred:** a rule adapter can match supplied function names, attach fixup/no-return metadata, and repair callers. Tests verify supplied rules and the empty-rule no-op.

**Missing/different:** the registry actually constructs that adapter without rules. Java obtains real targets/payload behavior from `PcodeInjectLibrary`; native has no equivalent production wiring. The early empty-rule return also prevents Java's processing of already fixed-up or already no-return functions without a new name match. The native metadata path does not itself execute injection payloads during symbolic propagation or perform Java's protected damage clearing (DFA-007).

**Oracle consequence and repair:** an enabled selection is currently not proof of active analysis. Its ~2.5 ms total saved time reflects near-empty work. Wire the actual compiler-spec integration, existing-state processing, and symbolic effects; then test through the real built-in factory instead of only a manually configured constructor. This may alter body ranges through callee fallthrough and recovered symbolic flow. Do not introduce GTA5-specific name guesses as substitute compiler metadata.

### 08. Subroutine References

**Inspected:** [README](../subroutine_references/README.md), [GHIDRA_PORT](../subroutine_references/GHIDRA_PORT.md), [implementation](../subroutine_references/src/subroutine_references.cppm), [tests](../subroutine_references/tests/subroutine_references_tests.cppm); original `BaseFunction/FunctionAnalyzer.java` in full, plus shared function/thunk commands.

**Transferred:** code/reference/flow-triggered call-target analysis, direct/computed/conditional call categories, call-to-fallthrough rejection, existing placeholder repair when a processed call reaches it, executable/decoded target eligibility, and create-only-thunks support. It appropriately does not scan arbitrary raw bytes for function-shaped patterns.

**Missing/different:** native creation is synchronous and only for already decoded targets; Java schedules CreateFunctionCmd work over a collected address set. The actual body/overlap/thunk implementation differs (DFA-002/018). Most importantly, this is the only native entry-placeholder repair path found, and it is conditional on call evidence. Java's EntryPointAnalyzer repairs dummy entries independently (DFA-001). A missing computed call from DFA-004 prevents this otherwise valid downstream creation.

**Oracle consequence and repair:** retain accepted call types and reference guards; fix upstream edge production and shared body repair rather than inventing call relations from every address-like scalar. Existing tests cover fixture targets, computed/conditional calls, fallthrough, thunk-only filtering, and undefined gaps. Add an uncalled provider entry and NOP+jump thunk across the real manager pipeline; a local analyzer test alone cannot prove the missing entry-stage behavior is present.

### 09. Non-Returning Functions - Known

**Inspected:** the [Known README](../non_returning_functions_known/README.md), [port notes](../non_returning_functions_known/GHIDRA_PORT.md), [implementation](../non_returning_functions_known/src/non_returning_functions_known.cppm), and [tests](../non_returning_functions_known/tests/non_returning_functions_known_tests.cppm); shared mechanics are documented in [`non_returning_support.cppm`](../shared/src/non_returning_support.cppm). Original sources include `BaseAnalysis/NoReturnFunctionAnalyzer.java`, `BaseAnalysis/NonReturningFunctionNames.java`, and PE name/constraint files.

**Transferred:** early priority 97, PE known-name loading/fallback, external/import and decorated-name normalization, no-return marking, caller fallout, and preservation of explicit provider state. The inspected fallback PE names agree with the selected upstream PE list; the mere presence of a fallback is not an identified mismatch.

**Missing/different:** Java examines eligible primary symbols with global/library/std namespace rules. Native scans loader export/COFF/external lists, not the evolving current symbol model; its leaf normalization can lose namespace distinctions. COFF values are incorrectly treated as image RVAs without their owning section base (DFA-010). Generic Java constraint selection can choose applicable name files beyond this PE-only mapping.

**Oracle consequence and repair:** missed late/internal names can leave extra fallthrough, while incorrect symbol addressing/namespace matching can shorten the wrong function. Properly translate COFF section offsets, select primary names with namespace eligibility, and decide when later name events re-run classification. Test a non-exported current symbol, a same-leaf class method, two sections sharing a COFF offset, and import-decorated aliases. The implementations and focused tests now live in separate Known and Discovered modules; the shared support module contains only common mechanics.

### 10. Function Start Search

**Inspected:** [implementation](../function_start_search/src/function_start_search.cppm), [README](../function_start_search/README.md), and [tests](../function_start_search/tests/function_start_search_tests.cppm); original `BytePatterns/FunctionStartAnalyzer.java`, particularly pattern selection, action application, property checks, possible starts, and delayed creation. Port evidence is missing as noted in section 03.

**Transferred:** priority 402, byte/mask pattern searching, alignment/selected after-constraints, potential function metadata, ordinary materialization, and checks intended to avoid creating a function inside existing bodies.

**Missing/different:** lines 967–970 load ordinary patterns only when the shared candidate map is empty. A pre-candidate therefore disables an independent required search. The filename-based Windows x64 corpus selection happens to name the expected Windows corpus, but bypasses language/compiler decisions. First-match-per-address retention loses alternative actions/properties. `satisfies_after()` substitutes immediately previous-byte ownership for Java's function-above/fallthrough logic and treats only native DATA as pure pointer evidence. `satisfies_properties()` commits real disassembly while Java validates using PseudoDisassembler. Context-register actions, complete pseudo-validation, label behavior, and thunk resolution are not equivalent (DFA-003).

**Oracle consequence and repair:** this family created only 23 saved-run functions, while 23,227 missing oracle entries have at most three instructions. The latter statistic does not prove that patterns can recover them. Run ordinary search independently, select exact corpora, preserve match alternatives, and validate without side effects. The custom-pattern fixture is useful for basic decoding but cannot establish the production Windows pattern/action contract.

### 11. Function Start Search In Functions

**Inspected:** [implementation](../function_start_search/src/function_start_search.cppm) lines 977–993, its shared [README](../function_start_search/README.md) and [tests](../function_start_search/tests/function_start_search_tests.cppm); original `BytePatterns/FunctionStartFuncAnalyzer.java` and parent `FunctionStartAnalyzer.java` delayed candidate implementation.

**Transferred:** separate priority 498, delayed candidate reuse, a function-added trigger, and rechecking candidates after more function knowledge is available.

**Missing/different:** Java intersects incoming function address sets with its potential-start set and reruns the relevant full search. Native loops stored candidates and rechecks its simplified constraints; address-set scope, alternative matches, and context/action effects have already been lost by earlier phases. It reacts to function additions rather than a complete function-body/listing invalidation contract. Java's `PossibleDelayedFunctionCreator` is another scheduled one-time task; the two disabled native After Code/Data registrations are not substitutes for it.

**Oracle consequence and repair:** starts that become valid only after neighboring body creation, or were recorded with the wrong first-match properties, can remain missing. Preserve exact delayed-candidate conditions and rescan affected scope after stable body changes. Add staged neighbor/body and possible-start cases, with no acceptance on read/write pointers. Avoid rescanning the entire image on every function event; correct address-set/index semantics can retain scalability.

### 12. Constant Propagation

**Inspected:** [README](../constant_propagation/README.md), [implementation](../constant_propagation/src/constant_propagation.cppm), [tests](../constant_propagation/tests/constant_propagation_tests.cppm); original `BaseAnalysis/ConstantPropagationAnalyzer.java`, `BaseAnalysis/ConstantPropagationContextEvaluator.java`, `BaseUtil/SymbolicPropogator.java`, and the corresponding symbolic context contracts. `GHIDRA_PORT.md` is absent.

**Transferred:** a real CFG worklist with joins, width-normalized arithmetic/comparisons, selected LOAD/STORE facts, unknown register-write invalidation, conservative call register clobbers, published facts, and function/block/instruction progress. It is more than a linear immediate scan.

**Missing/different:** Java's engine produces and follows computed flow, invokes evaluator callbacks for pointed-to code/data, uses call prototypes/fixup injection, and can analyze selected non-function code. Native only processes functions with blocks, so one-byte providers are often skipped. Facts are published before all joins settle, not withdrawn by unknown writes, and not versioned by body/CFG changes (DFA-009). Memory alias/kill semantics and the hard-coded 4,096-dequeue cutoff remain incomplete (DFA-021). The two basic tests do not cover these contracts.

**Mapping caveat:** Java's generic analyzer claims a processor-specific role only when appropriate; the registered x86 specialization inherits this engine. Native splits a generic fact pass and an x86 LEA adapter into two default rows. That architectural split is acceptable only if the combined observable behavior covers the required engine semantics; the current split omits them (DFA-004).

**Oracle consequence and repair:** missing computed successors can account for missing callees and interior body holes, but their exact GTA5 contribution is unmeasured. Fix fact lifetime/memory soundness before making it a stronger flow producer. Then add computed call/jump publication with listing/cancellation guards and dependent body invalidation. Keep incomplete-budget outcomes visible and compare exact bodies/edges, not just aggregate function count.

### 13. Scalar Operand References

**Inspected:** [README](../scalar_operand_references/README.md), [GHIDRA_PORT](../scalar_operand_references/GHIDRA_PORT.md), [implementation](../scalar_operand_references/src/scalar_operand_references.cppm), [tests](../scalar_operand_references/tests/scalar_operand_references_tests.cppm); original `BaseAnalysis/ScalarOperandAnalyzer.java`, including scalar object traversal and AddressTable offcut handling.

**Transferred:** a late operand pass, relocation-assisted candidates, mapped-address checks, avoiding duplicate/stronger operand references, and rejecting ordinary instruction/data offcuts. These guards are valuable against classifying every integer as a pointer.

**Missing/different:** native only considers immediate/address operand kinds, not every scalar component inside memory expressions. It uses a generic truncated 32-bit PE RVA fallback for unmapped integers. Java uses actual address-space scalar semantics, relocation width, instruction-derived reference types, and selected computed-jump table recovery instead of unconditional offcut rejection. Native `ReferenceKind::scalar` is not accepted by every consumer that expects Java DATA/read/write semantics. Sentinel filtering also runs under different relocation conditions (DFA-015).

**Oracle consequence and repair:** correct reference provenance/type can expose later pointer/table processing; incorrect RVA guesses can create false evidence. Extend typed operand components and preserve actual access meaning before enabling offcut-table recovery. The current large/small scalar, precedence, and overlap tests do not cover scaled memory scalars, high-value RVA truncation, or a Java-supported computed table.

### 14. Reference

**Inspected:** [README](../reference/README.md), [GHIDRA_PORT](../reference/GHIDRA_PORT.md), [implementation](../reference/src/reference.cppm), [tests](../reference/tests/reference_tests.cppm); original `BaseAnalysis/OperandReferenceAnalyzer.java`, especially flow handling, target classification, pointer/string/table checks, and delayed disassembly.

**Transferred:** typed concrete memory operands, p-code LOAD/STORE access relations, constant-fact-assisted register-relative addresses, suppression of speculative register-only values, reference provenance/precedence, and exact event-scoped instruction scanning. Function-plus-varnode indexing improves lookup isolation over a pure global history.

**Missing/different:** Java processes target meaning after a relation exists: strings, defined/undefined pointers, address tables, eligible subroutines, existing flow/thunk adjustments, and delayed code scheduling. Native stops at relation extraction. The lookup can also choose an older mapped fact after a newer nonmapped/unknown value rather than deciding from the latest current value (DFA-009). There is no general missing-operand COPY-to-RAM target workflow equivalent to the full Java path.

**Oracle consequence and repair:** data-referenced code and calls within it can remain undiscovered. Port the guarded target workflow (DFA-005), including pure-pointer versus read/write distinctions. Java `createFunctions()` is empty in this revision; do not "repair" this by promoting all pointers. Existing tests cover access type, exact scope, idempotence, fact lookup, and negative register relatives; add callback code discovery and table/string negatives through the manager.

### 15. Data Reference

**Inspected:** [README](../data_reference/README.md), [implementation](../data_reference/src/data_reference.cppm), [tests](../data_reference/tests/data_reference_tests.cppm); original `BaseAnalysis/DataOperandReferenceAnalyzer.java` in full and its entire inherited `OperandReferenceAnalyzer` target pipeline. No module `GHIDRA_PORT.md` exists.

**Transferred:** relocation-cell indexing, pointer-sized reads from scoped explicit/new data, mapped target validation, deduplicated DATA relations, and selected pointer-to-pointer object materialization. Cached immutable relocation work avoids rebuilding it on every DATA event.

**Missing/different:** native scans generic blob contents as pointer-width cells rather than preserving Java data-type/component/pointer meaning. It does not run inherited string/table/subroutine validation or delayed disassembly. Java's very short subclass is not evidence of a small feature: it inherits the whole reference workflow and only changes analyzer kind/priority and its no-op function-creation override. Native also requires mapped VA values here rather than the broader set of native RVA heuristics used by other passes; address interpretation should be deliberate and consistent with type/provenance.

**Oracle consequence and repair:** likely relevant to vtables/callbacks and data-origin code discovery, but no individual missing entry has yet been attributed to it. Reuse the corrected reference target engine with data-component traversal; do not duplicate a second weaker classifier. Tests currently cover a pointer fixture and relocation/cache behavior. Add a typed pointer chain into valid code, a same-shaped integer blob negative, a pointer to a string, and later direct-call discovery from newly defined code (DFA-005).

### 16. Stack

**Inspected:** [README](../stack/README.md), [implementation](../stack/src/stack.cppm), [tests](../stack/tests/stack_tests.cppm); original `BaseFunction/StackVariableAnalyzer.java` and `BaseFunctionCmd/NewFunctionStackAnalysisCmd.java`, especially symbolic evaluator and protected variable merging. `GHIDRA_PORT.md` is absent.

**Transferred:** priority 903, stack-parameter option, common printed stack/frame operands, selected SP/frame adjustments, and stack variable records. It handles a useful simple frame fixture.

**Missing/different:** one linear state over sorted function instructions is not a CFG stack-depth solution. Only selected pushes/pops/frame mnemonics adjust the delta; arbitrary saved registers, path joins, call purge effects, aliases, dynamic frames, and semantic variable merging differ. Java uses SymbolicPropogator callbacks and explicit protected-variable checks instead of trusting printed offsets (DFA-012).

**Oracle consequence and repair:** mainly wrong variable/signature/lifting output, not a direct explanation of current entry/range differences. This still matters for the project's behavior-preserving lifting goal and the full function-report test. Add semantic per-instruction stack facts and source-aware merge/invalidation; test non-RBP pushes, balanced/unbalanced diamonds, LEAVE, frame-pointer changes, and imported/user variables. Do not force parameter creation in default merely to increase entity counts.

### 17. ASCII Strings

**Inspected:** [README](../ascii_strings/README.md), [GHIDRA_PORT](../ascii_strings/GHIDRA_PORT.md), [implementation](../ascii_strings/src/ascii_strings.cppm), [tests](../ascii_strings/tests/ascii_strings_tests.cppm); original `BaseString/StringsAnalyzer.java`, `BaseUtil/string/StringSearcher.java`, and `Ghidra/Features/Base/src/main/java/ghidra/util/ascii/AsciiCharSetRecognizer.java`, with the model/scoring call sites.

**Transferred:** printable ASCII plus tab/LF/CR recognition, minimum length/alignment/null-termination options, accessible-memory filtering, avoidance of owned code/data, middle-reference handling, a completed-scan optimization, and progress. Minimum length 5 is the configured native default; recognition and boundary policy are separate contracts.

**Missing/different:** a hand-written alphanumeric/metadata heuristic replaces the NGram model and its threshold; a configured model filename does not cause equivalent model loading. Native only creates width-one strings while Java's searcher also uses the program's native wide character width. Existing-substring replacement cannot work through the add-only data API, despite its enabled option. Reload/one-time fields lack Java-equivalent lifecycle semantics (DFA-013).

**Oracle consequence and repair:** accepting executable bytes as strings can prevent later code; rejecting real strings changes listing/data ownership and downstream reference behavior. Correct the model/options/width contract and define substring replacement transactions. If no-return repair introduces clearing, invalidate scan eligibility against listing changes. Existing fixture/options/cache tests do not prove score/model or common-end replacement equivalence.

### 18. Condense Filler Bytes

**Inspected:** [README](../condense_filler_bytes/README.md), [GHIDRA_PORT](../condense_filler_bytes/GHIDRA_PORT.md), [implementation](../condense_filler_bytes/src/condense_filler_bytes.cppm), [tests](../condense_filler_bytes/tests/condense_filler_bytes_tests.cppm); original `Ghidra/Features/Base/src/main/java/ghidra/app/analyzers/CondenseFillerBytesAnalyzer.java` and `Model/data/AlignmentDataType.java`.

**Preserved core:** considers padding after function bodies, honors undefined/unowned eligibility, supports auto-detected or explicit fill byte, requires the configured run length (default 1), and emits alignment-like data without overwriting instructions/functions/data. Native tests cover majority sampling, a three-byte run, explicit/minimum options, ownership, and repeated execution.

**Differences/limits:** native byte ownership is not Java's full undefined CodeUnit/type model. Auto-detection resolves equal counts deterministically by low byte; Java's inspected map iteration does not establish that same tie policy. Analysis event scope is broader, and sampled/listing boundaries depend on already computed function bodies. The native data object representation need not serialize exactly like Java AlignmentDataType. These are compatibility limits; no additional high/medium algorithm defect was established for normal contiguous undefined-byte padding in the inspected PE fixture path.

**Oracle consequence and repair:** upstream one-byte/truncated bodies can make this otherwise reasonable pass see the wrong padding boundary. Fix those bodies first, then compare ambiguous tie and boundary cases. Its ~44.4 seconds across 252 saved invocations suggests scope/work caching merits a separate measured performance investigation; callback time alone does not prove a result-changing bug or justify changing the filler policy.

### 19. Demangler Microsoft

**Inspected:** [README](../demangler_microsoft/README.md), [GHIDRA_PORT](../demangler_microsoft/GHIDRA_PORT.md), [implementation](../demangler_microsoft/src/demangler_microsoft.cppm), [tests](../demangler_microsoft/tests/demangler_microsoft_tests.cppm); original `Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/plugin/core/analysis/MicrosoftDemanglerAnalyzer.java`, its `MDMangGhidra` integration, `BaseAnalysis/AbstractDemanglerAnalyzer.java`, and `BaseDemangler/DemangledFunction.java`.

**Transferred:** a substantial native parser for supported decorated functions/data, constructors/destructors/scopes/templates and selected operators; strict remaining-character and anonymous-namespace options; primary/alternate current symbols, exports, and imports; source/namespace guards; selected scalar data widths; and missing-function disassembly/creation. Existing tests exercise many supported grammar vectors and source guards.

**Missing/different:** this is a partial grammar/type-system port, not the full MDMang object hierarchy. Unsupported aggregate layouts are appropriately not guessed. Namespace strings are not class/data-type creation. Applied local parameter storage is fabricated as 8-byte registers, while external parsed signatures are discarded after the name update (DFA-019). Thunk relationship handling and complete signature option/event behavior also differ; native has no general symbol-added reanalysis contract.

**Oracle consequence and repair:** decorated local symbols can seed functions, but no measured GTA5 mismatch has been attributed to parsing. ABI/signature errors primarily affect later lifting/reports and argument analysis. Keep supported parsing while moving signature application to the real ABI/external model, and add upstream negative/advanced grammar plus PE32, x64 floating argument, external signature, and thunk preservation cases. Count supported parse success separately from fully applied signatures.

### 20. WindowsResourceReference

**Inspected:** [README](../windows_resource_reference/README.md), [GHIDRA_PORT](../windows_resource_reference/GHIDRA_PORT.md), [implementation](../windows_resource_reference/src/windows_resource_reference.cppm), [tests](../windows_resource_reference/tests/windows_resource_reference_tests.cppm); original `Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/WindowsResourceReferenceAnalyzer.java` and the invoked `Ghidra/Features/Decompiler/ghidra_scripts/WindowsResourceReference.java`.

**Transferred:** Windows API/resource-family recognition, numeric resource/string-table lookup, direct import-call relation handling, bounded x64 immediate/copy/arithmetic/LEA value recovery, full-width and 32-bit-zero-extension guards, and resource reference creation. Tests exercise direct resource targets, copies, branch stops, full-width LEA, and disablement.

**Missing/different:** Java's helper decompiles the containing function and follows high-p-code definitions, merges, wrapper parameters, and multiple levels of call context. Native is a deliberately limited local fast path with only four argument registers, numeric resources, first matching locale, and no comparable import-thunk/wrapper search. Its current backward map walk is not fully fail-closed at gaps, ownership changes, or indirect jumps (DFA-020).

**Oracle consequence and repair:** correct resource references improve semantic annotations but are not the likely bulk function-body repair. First correct path boundaries and mark unsupported cases honestly. Full wrapper/def-use coverage can use shared semantic services without enabling unrelated decompiler analyzer registrations. Compare an import thunk, wrapper parameter, merge, named resource, multiple locales, and indirect-jump/gap negatives before claiming full original coverage.

### 21. WindowsPE x86 Propagate External Parameters

**Inspected:** [README](../windows_pe_x86_propagate_external_parameters/README.md), [GHIDRA_PORT](../windows_pe_x86_propagate_external_parameters/GHIDRA_PORT.md), [implementation](../windows_pe_x86_propagate_external_parameters/src/params.cppm), [tests](../windows_pe_x86_propagate_external_parameters/tests/params_tests.cppm); original `Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/PropagateExternalParametersAnalyzer.java`, especially backward PUSH traversal, nested calls, labels, external signatures, and thunk handling.

**Transferred:** legacy PUSH-derived parameter evidence, imported call identification, parameter comments/evidence records, and default enablement. It can demonstrate a simple result with a synthetic signature provider.

**Missing/different:** ascending PUSH collection reverses the original closest-PUSH-to-parameter-zero association. The global fallback can cross functions; nested-call argument skipping and label boundaries are missing. Native asks for a local function at the IAT address rather than the actual external signature and does not follow all original thunk routes (DFA-014). The test fabricates a NOP/function at an IAT slot and parameter ordering compatible with the implementation, so it does not establish a real import ABI contract.

**Oracle consequence and repair:** this pass primarily affects parameter/type/comments rather than entry/body ranges. Use the external signature model, backwards caller-scoped association, nested-call/label guards, and thunk identity. Java's own implementation is legacy x86 PUSH logic; adding x64 register arguments is an independent extension, not evidence that the Java port already supports them. Add an actual two-argument import and nested call before relying on this analyzer in a full function report.

### 22. x86 Constant Reference Analyzer

**Inspected:** [README](../x86_constant_reference/README.md), [GHIDRA_PORT](../x86_constant_reference/GHIDRA_PORT.md), [implementation](../x86_constant_reference/src/x86_constant_reference.cppm), [tests](../x86_constant_reference/tests/x86_constant_reference_tests.cppm); original **registered analyzer** `Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java` in full, its `BaseAnalysis/ConstantPropagationAnalyzer.java` parent, and symbolic/evaluator helpers. The standalone `PropagateX86ConstantReferences.java` script cited by native documentation is not the registered analyzer's complete counterpart.

**Transferred:** LEA-specific pointer reference creation, selected typed/printed address recovery, constant-fact reuse, mapped-address checks and a small-address filter, and indexed fact lookup. Tests cover simple LEA pointers, non-pointers, and out-of-order appended facts.

**Missing/different:** Java's short specialization runs inside the full symbolic path and reads the destination register's current value; it also checks existing operand references. Native scans LEA only, has a printed-value fallback and RVA reinterpretation, and uses a globally preceding register fact without function/CFG generation or kill tracking. It cannot inherit Java computed-flow/call-fixup/data evaluator behavior because the native generic pass never implemented it (DFA-004/009).

**Oracle consequence and repair:** stale cross-function/history facts can create false data relations; omitted inherited behavior loses indirect edges and bodies. Preserve the fast lookup only with correct function/instruction/path/version keys. Implement the combined generic+x86 semantic contract and add killed-register, conflicting join, adjacent-function, existing-reference, and resolved indirect-call/jump cases. Merely adding more LEA patterns cannot restore the missing parent engine.

### 23. Function ID

**Inspected:** [README](../function_id/README.md), [GHIDRA_PORT](../function_id/GHIDRA_PORT.md), [implementation](../function_id/src/function_id.cppm), [tests](../function_id/tests/function_id_analyzer_tests.cppm), and the [native database matcher](../../function_id/src/database.cppm); original `FID/analyzer/FidAnalyzer.java`, `FID/cmd/ApplyFidEntriesCommand.java`, `FID/service/FidService.java`, and `FID/service/FidProgramSeeker.java`.

**Transferred:** real function hashing/database lookup, Sleigh/relocation-assisted hash construction, thunk exclusion, imported/user name precedence for the primary function name, supported database selection, bookmarks/aliases, and unchanged-instruction cache reuse. Tests include a real database and cover disablement, thunk/source priority, and cache behavior.

**Missing/different:** every native query supplies empty parent/child arrays even though the native database already understands relation constraints. The 10-instruction gate is a different policy from Java's hash minimum/score threshold. Names from different databases are combined and sorted lexically while score provenance comes from the best result, so the chosen name need not belong to the strongest match. Fixed alias truncation and ambiguity handling differ from Java NameVersions/conflict policy; Java skips markup when imported/user symbols already provide authoritative identity, while native can still add secondary annotations (DFA-011).

**Oracle consequence and repair:** chiefly names/identity and later known-helper opportunities, not ordinary function discovery. Provide parent/child evidence, score/name association, and explicit ambiguity/source rules. Revisit the cache key when relation/name dependencies become real. Add relation-required records, multi-database conflicting scores/names, short strong contextual matches, and imported/user alias negatives; a genuine database happy-path match is insufficient to establish full matching policy.

## Verified Strengths and Residual Risks

### Verified strengths

- The default pipeline contains useful real implementations: Sleigh decoding, CFG-based arithmetic propagation, typed memory access extraction, genuine FID databases, supported Microsoft grammar, and ownership-aware data creation. It is not uniformly stubbed; the inactive production Call-Fixup adapter is a specific exception identified above.
- Shared indexed instruction/reference/owner access and aggregate progress preserve a practical route to large-binary performance. Repairs should retain these structures while correcting the semantics they implement.
- Call-target filtering, call-to-fallthrough rejection, decoded external-entry guards, source-priority protections, PNG checks, and normal filler-run guards have focused native tests. Those are invariants to preserve.
- Source inspection did **not** establish a separate high/medium local defect in External Entry's supported PE core or Condense Filler's simple undefined-byte path. Their dependencies and scope/representation limits are documented instead of presenting every difference as a confirmed bug.
- The saved oracle body diagnostics compare final ranges, and an independent input hash/PE correlation rules out a different binary and strongly localizes the provider-placeholder symptom.

### Recommended repair sequence and acceptance gates

| Order | Work | Why now | Required acceptance evidence |
| --- | --- | --- | --- |
| 1 | DFA-001 plus the affected DFA-002/018 body/thunk invariants | Directly correlated with 32,067 provider-entry one-byte mismatch rows | Focused uncalled-provider/body/thunk tests; exact before/after mismatch categories; no new ownership overlaps |
| 2 | DFA-009/021, then DFA-004 | Flow production must not consume stale/unsound facts | Current-path/final-join/memory tests, recovered indirect call/jump cases, explicit budget outcomes |
| 3 | DFA-003 and DFA-005 | Restores missing pattern- and pointer-origin code discovery | Original Windows corpus/action cases, pointer/code negatives, delayed analysis fallout |
| 4 | DFA-008 and DFA-006/007/010 | Boundary changes have large downstream effects and existing speculative fallout must be handled | Directional Shared Return cases; exact flow-type no-return barriers; real compiler-spec integration; source/namespace tests |
| 5 | DFA-011/012/013/014/015/019/020, then DFA-016/017 | Correct semantic annotations and report/lifting contracts | Per-module Java-derived regressions, complete option/docs mapping, function-report integration |

Each experiment must change one defined contract, retain the prior output signature/benchmark baseline, and report removed **and newly introduced** mismatches. These repairs intentionally change previously wrong results; the earlier requirement that pure optimizations preserve analysis results does not require preserving those defects. Keep optimization-only changes separate from semantic fixes.

Use `default`, not `all`, for GTA5 validation, with the established full-run **900-second** stop policy and informative instruction/event/stage counters. Keep oracle callbacks online; do not replace them with end-only verification. Final missing/body diagnostics are additional completeness checks. No full-result SQLite/event-log persistence or oracle-derived seeding should be introduced into the benchmark CLI. Preserve the option to accumulate bounded diagnostics when investigating many differences; the preset's zero-error default alone will stop on the first online error.

After the repair milestones, run focused analyzer tests and directly dependent integrations first, then the previously requested **full project suite**, explicitly including `tests/integration/end_to_end_tests.cppm` / `FunctionReportGenerationWritesAllOracleStyleFiles`. Reaching a function-count target or a sub-15-minute duration alone is not acceptance. Verify generated artifact content, body ownership, annotations, cancellation, telemetry context, and ordinary small integration inputs as well.

### Residual uncertainty and areas not established

1. The oracle does not record its complete analysis history/settings. Some differences may reflect manual body repair, different enabled features, extensions, or version-specific behavior. Obtain a reproducible Java analysis configuration before requiring exact whole-program equality.
2. The 37,315 missing entries have not been individually assigned to an analyzer. Their small/thunk/caller statistics are overlapping triage groups, not additive explanations. Likewise, the 16,831 same-outer-bound body differences do not all prove a missing indirect edge.
3. The provider cap is a confirmed semantic difference with only 11 measured above-bound cases in this correlation. Do not prioritize removing it as a presumed cure for most mismatches.
4. Java's full listing, address-set, symbol, external-function, compiler-spec, and transactional repair APIs are broader than the shared native model. Several features need a shared architectural contract, not isolated patches in each analyzer. Preserve the independent lifting architecture while adding the required semantic guarantees.
5. This audit read the enabled implementations, relevant native tests/docs, principal Java analyzers, and behavior-defining helpers. It did not execute Java/native differential cases, exhaust every transitive data-type/parser branch, inspect disabled feature internals comprehensively, or establish complete emulator/decompiler equivalence. Proposed scenarios are validation requirements, not claimed test results.
6. Clearing/reanalysis will change assumptions behind caches (disassembly completion, string scans, constants, reference-target decisions, FID dependencies). Generation/provenance invalidation and synchronous observer ordering need explicit review before making listing mutation reversible.

## Validation Performed

- Derived the inventory from `default.json`, built-in registration, descriptors, and the 23 active rows in the saved summary. Read every enabled implementation's README and available GHIDRA_PORT; missing documents are recorded under DFA-017.
- Compared original analyzers and key command/symbolic/listing helpers at the recorded upstream revision. Inspected native test source as coverage evidence; no test result is inferred from reading assertions.
- Parsed the complete saved mismatch tables and the oracle's metadata/inventory; independently parsed the target's PE exception directory and verified SHA-256 identity. The bounded correlation artifact is linked above. This was read-only evidence extraction, not a new analysis run.
- Checked report-relative file references, default-phase coverage, original source-path resolution, English text, and the final documentation diff. Exact check results and elapsed process details are recorded in [the execution report](../../../tasks/2026-10-15_10-32-44_default_analyzer_java_audit.md).
- No analyzer source/runtime behavior was changed. No build, GoogleTest/CTest run, new GTA5 benchmark, RPC session, Grafana mutation, formatter, or static analyzer was performed for this documentation-only audit. These cannot validate hypothetical fixes and would not strengthen the stated source findings. The implementation acceptance work above remains outstanding.

## Review Outcome

The audit identified **21 findings: eight high, eleven medium, and two low; no critical finding was established**. Every one of the 23 default runtime phases is covered above. Findings remain unchecked because this task documents evidence and repairs rather than implementing those repairs. DFA-001 is the most directly supported starting point; DFA-004/005 and DFA-003 explain important missing discovery capabilities, while DFA-006/008/018 affect boundary/thunk correctness. None of the proposed repairs is claimed to have improved GTA5 output yet.
