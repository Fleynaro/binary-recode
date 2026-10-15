# Default Analyzer Compatibility with Original Ghidra Java

- Date/start: 2026-10-15 10:32:44 UTC.
- Reviewer: Codex.
- Reviewed revision: `060d73c8f25317443564c96e6cc07449ea083e64` (`perf(analyzers): optimize large analyses and report bounded progress`). Analyzer source was clean at audit start; unrelated domain/runtime working-tree edits are outside this review.
- Scope: every enabled analyzer in [the explicit default profile](../tests/cli/default.json), its README/GHIDRA_PORT, its C++ source and relevant tests, and original Java implementation/helpers under `GHIDRA_SOURCE_DIR/Ghidra`.
- Purpose: identify concrete port differences that can explain missing functions, extra entries, and incorrect bodies in the GTA5 oracle comparison, then propose evidence-based repairs.
- Assumptions: a difference from Java is not automatically a defect; independent architecture and intentional omissions must be distinguished from violations of required behavior. A static-source match is not evidence of GTA5 output equality.
- Validation: source inspection and reference/coverage checks; no analyzer behavior is changed by this review.
- Areas not inspected: disabled analyzer internals except where needed to understand enabled behavior; UI, persistence, and unrelated domain/runtime edits.

## Review Status

- [x] Record exact revision and profile/runtime scope.
- [ ] Compare every enabled analyzer with original Java and relevant helpers.
- [ ] Inspect cross-cutting body construction, seed selection, and scheduling semantics.
- [ ] Rank findings by severity and explain expected oracle effects without claiming unmeasured improvement.
- [ ] Verify references, analyzer coverage, and final documentation diff.

## Findings

No critical finding has been established. The following source differences are confirmed; their exact causal contribution requires controlled repair experiments.

### High: DFA-001 — Provider placeholders lack Java's entry-stage body repair

- [ ] Repair and validate.
- C++ evidence: [provider seeding](../shared/src/analyzer_context.cppm) lines 1719–1803 inserts a one-address body and emits `function_added`. [Disassemble Entry Points](../disassemble_entry_points/src/disassemble_entry_points.cppm) lines 56–133 only decodes seeds. [Subroutine References](../subroutine_references/src/subroutine_references.cppm) lines 106–127 repairs an existing placeholder only when it is the target of a processed call reference.
- Java evidence: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java` lines 98–107, 131–133, 195–259 identifies dummy functions, disassembles them, and calls `CreateFunctionCmd.fixupFunctionBody()` on the resulting repair set. Its `doDisassembly()` lines 486–500 also promotes decoded external entry points to functions. Native entry analysis has neither step.
- Expected/actual scenario: a non-chained `.pdata` entry that is reached through data/vtable metadata or a jump but is not a direct call target can retain `{entry}` after its instructions have been decoded. Java's dummy-function repair is not conditional on a processed direct-call target.
- Recorded GTA5 symptom: **32,068 of the 73,849 final body-mismatch rows contain exactly the one-byte native body `{entry}`**. Examples include `0x140001000`, `0x140001374`, `0x140001444`, and `0x140001498`. This is a measured output signature, not proof that all 32,068 share the same cause.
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

### High: DFA-003 — Function Start Search does not preserve corpus/phase/action semantics

- [ ] Correct and validate the pattern pipeline.
- C++ evidence: [load_patterns](../function_start_search/src/function_start_search.cppm) lines 286–305 scans files by filename and loads every `_prepatterns.xml`; it does not evaluate language/compiler constraint XML. Lines 599–602 retain only the first match at one mark; [candidate insertion](../shared/src/analyzer_context.cppm) lines 3891–3900 rejects later properties at that address. Pre Search lines 929–943 only collects candidates. Ordinary Search lines 967–970 scans ordinary patterns only when the shared candidate map is empty. `satisfies_properties()` lines 809–854 commits real disassembly during validation and uses a bounded simplified walk. `satisfies_after()` lines 688–727 tests immediate previous-byte ownership and only `ReferenceKind::data` for pointer constraints.
- Java evidence: `FunctionStartPreFuncAnalyzer.java` uses `prepatternconstraints.xml` through the full parent `added()` implementation at priority 199. The x86 pre-constraints select **no Windows x86-64 pre-corpus**; x86-64 GCC selects the GCC pre-corpus. `FunctionStartAnalyzer.java` lines 223–348 applies all selected actions, uses `PseudoDisassembler.checkValidSubroutine()`, and separates context, disassembly, function results, and possible delayed starts. Lines 379–473 implement predecessor/function-above checks and exclude read/write references from pure-pointer evidence. Lines 794–859 search the selected address set and schedule definite and possible functions separately.
- Impact/scenarios: an irrelevant pre-match can prevent the entire ordinary corpus from being scanned; required pre-stage no-return/thunk actions are delayed past disassembly; first-match retention loses alternative valid actions; validation can define code for a subsequently rejected candidate. The native default's disabled After Code/Data phases do not replace Java's one-time `PossibleDelayedFunctionCreator`.
- Recommended repair: select corpora from actual language/compiler constraints, execute pre-actions at their intended priority, keep ordinary search independent of delayed candidates, preserve per-match action alternatives/context, and use non-mutating pseudo-validation before committing accepted code. Reproduce function-above/fallthrough and pure-data-reference guards.
- Regression risks/validation: broad pattern acceptance can create spurious entries or decode data. Use the original x86-64 Windows corpus and Java vectors for pre/ordinary coexistence, possible starts, multiple actions at one address, read/write pointer rejection, and failed validation with zero listing mutations. In the saved GTA5 run this pipeline created only **23 functions**; the number of missing functions it could recover remains unmeasured.

### Oracle provenance and measured symptom inventory

The GTA5 oracle [SUMMARY.md](../../../tests/ghidra_analysis_oracle/data/report/gta5/SUMMARY.md) explicitly says it was exported from an **already analyzed open program** and that export did not run analysis. Its recorded compiler specification is `windows`, and `functions.json` records `x86:LE:64:default`. The export does not establish which analyzer settings, manual edits, additional extensions, or prior analysis phases produced that program. Default-port parity can improve the native analysis, but equality with this inventory must not be assumed solely from matching a nominal preset.

The [saved mismatch report](../tests/cli/reports/gta5_default_oracle_mismatches.md) contains 73,849 body mismatches, 37,315 missing entries, and 68 unexpected entries. A read-only parse of its complete body table found:

| Output signature | Rows | Interpretation limit |
| --- | ---: | --- |
| Native body is exactly `{entry}` | 32,068 | Strong placeholder symptom; ownership/origin still needs tracing |
| Same outer bounds, different interior ranges | 16,831 | Missing/extra internal flow, listing, or manually adjusted body evidence |
| Native maximum is below oracle maximum | 53,263 | Includes placeholders; not an independent set |
| Native maximum is above oracle maximum | 3,012 | Possible over-expansion, missing boundaries, or oracle history |

These categories overlap. No sum of these rows is used as an attribution count.

## Per-Analyzer Comparison

Investigation in progress.

## Verified Strengths and Residual Risks

Pending source inspection.
