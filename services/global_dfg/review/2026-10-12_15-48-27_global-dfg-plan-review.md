# Global DFG Code and Design Compliance Review

## Review Metadata

- Start: 2026-10-12 15:48:27 UTC.
- Reviewer: Codex.
- Final reviewed commit: `c449be03e2add936fe90081b0d079e9df68857b7` (`test(global-dfg): cover guarded entity discriminator flows`). Review started at `d868ecd927ba12ce02aa5f6df9d34801841861b6`; the intervening commit adds tests/reports and leaves production service/contracts unchanged.
- Initial worktree state: clean.
- Scope: standalone service, public core contracts, focused build wiring, tests, generated Markdown goldens, and compliance with [the required design](../../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md).
- Runtime/frontend integration is excluded by the implementation task. Review does not authorize implementation fixes.
- Method: trace public contracts through implementation, compare mandatory requirements and tests, inspect deterministic graph reports, and run focused validation.

Navigation: [assessment](#executive-assessment) · [findings](#findings) · [phase compliance](#design-compliance-by-phase) · [50-case matrix](#mandatory-test-matrix-all-50-design-cases) · [seven report audits](#integration-report-audit) · [visualization proposals](#recommended-markdown-visualization-design) · [validation](#validation-performed) · [exact diagnostic source](#diagnostic-source-appendix).

## Executive Assessment

**The original reviewed revision did not deliver the complete implementation.** Later follow-ups have resolved the recorded priority-10 and priority-9 defects, the priority-8 findings R08-R13, and the priority-5/6 findings R15-R16. R14 has received substantial implementation, but its universal value-specific SCC/MemorySSA and compiler-generated regression gates remain open. The current status is summarized below; the source evidence in each older finding describes the reviewed commit unless the follow-up note says otherwise.

At the reviewed commit, the suite passed **46 tests across eight suites**, including all seven Markdown goldens. During review, **17 additional diagnostic scenarios all failed their semantic assertions**. The temporary assertions were compiled through the normal build wrapper; original test bytes were restored after every run. Those failures included false exact memory results, incorrect branch predicates, missing dependencies reported as complete, and stale target overlays after body mutation. The priority-10 follow-up resolved R01–R02; this priority-9 follow-up resolves R03–R07, adds typed guarded slice edges, and the focused suite now contains **61 tests across nine suites**. The remaining priority-8 findings and unimplemented plan phases still limit trust.

| Assessment | Score | Interpretation |
|---|---:|---|
| Independence, ownership, and build foundation | 8/10 | Clear separation from the decompiler; portable immutable graph handles and a focused target exist. |
| Correctness readiness for downstream lifting | 3/10 | Demonstrated violations of dependency and certainty contracts require correction first. |
| Weighted design completion at the original review snapshot | **38/100** | Historical engineering estimate derived from the phase rubric below; not a measured percentage of correct code. |
| Existing report usefulness | 6/10 | Full local inventories and graphs are valuable, but semantic defects, missing global views, and presentation gaps limit trust. |
| Current follow-up fulfillment of the complete original scope | Incomplete | Most scoped service gates are now covered; general recursive value/MemorySSA summaries and compiler-generated binary regressions remain open. |

### Follow-up status for priorities 5 through 8

| Finding | Priority | Current status |
|---|---:|---|
| R08 | 8/10 | Resolved in the priority-8 follow-up. |
| R09 | 8/10 | Resolved in the priority-8 follow-up. |
| R10 | 8/10 | Resolved in the priority-8 follow-up. |
| R11 | 7/10 | Resolved in the current follow-up with linear memory links, indexed target lookup, bounded revision-aware caches, and a multi-function scale fixture. |
| R12 | 7/10 | Resolved in the current follow-up with revision-pinned graph, node, call-site, and query-result identities. |
| R13 | 7/10 | Resolved in the current follow-up with shared budgets, result envelopes, explicit truncation reasons, and unknown-remainder policy coverage. |
| R14 | 8/10 | Partially resolved; recursive input and storage-preservation fixed points, persistence, contextual cycles, byte composition, and measured scale are present. A general value-specific SCC/MemorySSA domain and compiled-binary corpus remain open. |
| R15 | 6/10 | Resolved for the recorded semantic contradictions, with asserted local subtype guards, edge/PHI invariants, corrected aliases/sketches, raw stack-memory fixtures, and typed context report rows. |
| R16 | 5/10 | Resolved with query failure identity, structured diagnostic-log capture, operation correlation, revision/cache attributes, and successful/failing span tests. |

### Scoring and evidence rules

- **Priority 10:** fix before trusting any affected result; false exactness or stale semantic identity.
- **Priority 8–9:** central CFG/SSA/interprocedural correctness or a major required capability.
- **Priority 6–7:** substantial acceptance, consistency, completeness, or scalability gaps.
- **Priority 4–5:** observability and explanation limitations that hamper diagnosis.
- **Priority 1–3:** presentation and documentation maintenance.
- Severity describes impact; priority also considers the original task's acceptance requirements. No security exploit, deployed data loss, or other **critical** issue was established. High severity is used for demonstrated analysis errors.
- **Dynamic evidence** means a controlled diagnostic fixture failed against the reviewed implementation. **Static evidence** means the cited code/contract directly establishes the gap. Missing planned work is identified explicitly rather than described as a runtime crash.

## Inspected Scope and Assumptions

Inspected the complete [public contract](../../../core/contracts/global_dfg.cppm), the [builder](../src/global_dfg_builder.cppm), the [service and query engine](../src/global_dfg_service.cppm), [unit tests](../tests/global_dfg_tests.cppm), [integration tests](../tests/global_dfg_integration_tests.cppm), [fixture support](../tests/global_dfg_test_support.cppm), and [report generator](../tests/global_dfg_report_generator.cppm). Also inspected service/test CMake files, module registration/export changes, focused build wrappers, module READMEs, all seven report baselines, the [earlier execution report](../../../tasks/2026-10-12_12-54-31_global-isolated-dfg.md), the [required design](../../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md), and relevant sections of the [decompiler graph guide](../../decompiler/HIGH_PCODE_DFG_CFG.md) and original integration fixture definitions.

Assumptions:

1. Canonical Low P-code includes valid multi-operation instructions, relative internal branches, ordinary LOAD/STORE memory operations, reused machine registers, and overlapping slices. Those are required inputs, not optional malformed cases.
2. A result marked complete must retain every dependency admitted by the modeled machine facts. Conservative additional possibilities are acceptable; deleting genuine origins or asserting false preservation is not.
3. Explicit machine profiles are trusted input facts. An architecture adapter can be deferred, but the service must correctly interpret supplied machine facts.
4. Runtime/RPC/frontend integration and worker scheduling are excluded by the user's standalone-service instruction. Their absence is not scored as a defect. Self-contained serialization/reload and scale tests are still explicit plan requirements; integrating them into runtime storage is a separate task.
5. This review does not establish equivalence with original Ghidra algorithms. It evaluates the independent implementation against the supplied design and repository reference material.

## Findings

### Critical

No verified critical findings. This does not certify the implementation's analysis results; the high findings below block that conclusion.

### High

#### GDFG-R01 — A body change retains a now-invalid exhaustive call-target overlay — Priority 10/10

- [x] Resolved in the priority-10 follow-up; see [execution report](../../../tasks/2026-10-12_16-57-31_fix_global_dfg_priority_10.md). **Original evidence: dynamic and static.** Sources at the reviewed revision: [publication](../src/global_dfg_service.cppm#L195), [orphan cleanup](../src/global_dfg_service.cppm#L950), [overlay precedence](../src/global_dfg_service.cppm#L969), and [call-site identity construction](../src/global_dfg_builder.cppm#L523).
- **Expected:** changing CALL/CALLIND machine semantics invalidates or explicitly remaps target knowledge associated with the old graph revision. Queries must not use disproven targets.
- **Actual/reproduction:** publish `A: RCX=100; CALL P`, explicitly resolve its site to a preserving function `P`, then rebuild A with the same call instruction/ordinal targeting a function `Q` that writes RCX. `resolve_call_output` reports preservation with `has_unresolved_remainder=false`, using P's old overlay.
- **Root cause:** the call-site key has no graph/version/target-expression component. Cleanup removes only vanished site strings. Explicit target rows override the new direct machine target without validating their dependencies.
- **Impact:** a body mutation can produce a confident old value and wrong reverse caller/context relations. The existing mutation test changes a COPY constant, so it misses this lifecycle failure.
- **Recommended fix:** associate each overlay with the source graph revision and boundary fingerprint; validate/remap it on publication, otherwise invalidate it. Preserve target-only updates without rebuilding unrelated local graphs.
- **Regression/validation:** add direct-target changes, CALLIND expression changes, removed/reintroduced sites, and stale update requests; verify both target and reverse indexes, output uncertainty, and retained old snapshot behavior.

#### GDFG-R02 — Memory queries can return false exact values, including through a writing callee — Priority 10/10

- [x] False exactness resolved conservatively in the priority-10 follow-up; see [execution report](../../../tasks/2026-10-12_16-57-31_fix_global_dfg_priority_10.md). **Original evidence: two dynamic counterexamples.** Sources at the reviewed revision: [memory matching](../src/global_dfg_service.cppm#L1375), [preservation proof](../src/global_dfg_service.cppm#L1743), [call-output resolution](../src/global_dfg_service.cppm#L1811), and [location contract](../../../core/contracts/global_dfg.cppm#L435).
- **Expected:** distinguish absolute addresses from symbolic pointer values and memory contents from register storage. A callee STORE must invalidate affected caller memory or supply a sound new value.
- **Actual/reproduction A:** `STORE ram[8]=42; LOAD ram[RCX]`, with RCX represented by register storage at offset 8. Querying contents through that symbolic location returns 42 with no unresolved remainder. The STORE address is compared with the register's storage offset, not RCX's value.
- **Actual/reproduction B:** caller stores 42 at absolute address `0x100`, calls a known callee that stores 43 there, then queries call output memory. The result is the old constant **42**, complete. Preservation checks only P-code output varnodes; STORE has no output and is ignored.
- **Root cause:** one `StorageLocation` is used for incompatible address meanings. `resolve_call_output_locked` uses the register preservation predicate even when `memory_contents=true`.
- **Impact:** invented memory origins can feed incorrect reconstruction and tag/layout hypotheses. These are unsound results, not merely conservative unknowns.
- **Recommended fix:** introduce a typed address expression/location variant; prove must-alias against address SSA, widths, and memory spaces. Separate register and memory call effects, with an explicit unknown memory envelope until a callee memory summary proves preservation.
- **Regression/validation:** test symbolic versus constant addresses with equal numeric offsets, distinct memory spaces, known and unknown callee stores, partial overlaps, and consistent answers between call-output and after-call point queries.

#### GDFG-R03 — Guards use the first matching storage definition instead of reaching SSA — Priority 9/10

- [x] Resolved in the priority-9 follow-up; see [execution report](../../../tasks/2026-10-12_17-07-29_fix_global_dfg_priority_9.md). Branch guards are refreshed after SSA linking from the CBRANCH's exact input value, and unsupported merged conditions retain an SSA identity. The reused-storage and PHI-condition regressions pass; both affected Markdown baselines were refreshed after reviewing the semantic diff. Comparison leaves remain readable storage labels rather than full bit-vector formulas.
- **Expected:** the predicate attached to a branch must reference the actual reaching comparison/SSA value of that branch input.
- **Actual/reproduction:** define a flag with `RDX==1`, overwrite it with `RCX==2`, then branch on it. The taken guard is `(true && register:16:8 == const:1:8)`, although the correct comparison is RCX==2. The routine scans every instruction from the beginning and returns the first matching output storage.
- **Existing report evidence:** the overlap loop's second test is `mask != 0`, but e5/e6 repeat `count == 0` and its negation. The irreducible dispatch's second test is `start==1`, but its guard repeats `start==0`; this creates contradictory path text even before considering loop widening.
- **Impact:** guards, guarded memory alternatives, and discriminator evidence refer to the wrong execution condition. Acyclic cases can still be labeled `exact_under_cfg`.
- **Recommended fix:** construct predicate atoms after SSA linking, from the branch input's reaching value and bit-vector operation; use stable value identities, polarity, and structured Boolean operators. Widen unsupported expressions explicitly.
- **Regression/validation:** cover reused flags, reused unique temporaries, later definitions, PHI conditions, NOT/NOTEQUAL, signed comparisons, and loops. Require semantic guard assertions before accepting revised goldens.

#### GDFG-R04 — Cyclic SSA construction leaves persistent PHIs with no inputs — Priority 9/10

- [x] Resolved in the priority-9 follow-up; see [execution report](../../../tasks/2026-10-12_17-07-29_fix_global_dfg_priority_9.md). Recursive single-predecessor placeholders are sealed with their exact incoming edge, and PHI input insertion updates reverse uses atomically. The regression checks nonempty inputs, matching edge slots, and predecessor arity across the cycle fixture.
- **Expected:** every retained PHI is sealed with exactly one incoming value per represented incoming edge, or is replaced by a canonical equivalent/explicit unknown with an explanation.
- **Actual/reproduction:** enter a loop whose header has an entry and back edge, and start resolving an unchanged register from the next single-predecessor block. Recursion reserves a PHI for that block, but the single-predecessor return path never populates it. The diagnostic produced empty V6 and V9.
- **Existing report evidence:** V26/V27 (`replacement`) and V32/V33 (`accumulator bytes 0 through 1`) are persistent PHIs with empty inputs and empty edge mappings. Other PHIs depend on these nodes.
- **Root cause:** `active.contains(key)` reserves a placeholder, but only the multi-predecessor branch seals PHIs. There is no final graph invariant check or trivial-PHI elimination.
- **Impact:** backward dependency walks terminate at artificial roots and can miss original inputs. Correctly identifying a loop header and producing some two-input PHIs does not establish correct cyclic SSA.
- **Recommended fix:** use a sealed-block SSA construction or a proven dominance/frontier renaming algorithm, with complete recursive placeholder finalization. Validate PHI arity, edge ownership, and graph use/definition symmetry before publication.
- **Regression/validation:** unchanged loop inputs, single-predecessor cycle members, nested/irreducible loops, parallel edges, and composed partial writes. Every PHI's slot must round-trip through its CFG edge.

#### GDFG-R05 — Global slices lose real dependencies while reporting completeness — Priority 9/10

- [x] Resolved for the reported missing-dependency and false-completeness cases in the priority-9 follow-up; see [execution report](../../../tasks/2026-10-12_17-07-29_fix_global_dfg_priority_9.md). PHI, memory-content, call-input, call-effect, and matched continuation paths are now traversed with storage, call context, and guard in the visited-state identity. The public slice result includes typed guarded edges. Unknown targets, missing graphs, unsupported local control flow, and query budgets remain explicitly incomplete; memory effects without a modeled summary are not claimed complete.
- **Expected:** forward/backward traversal follows the requested value, memory, and boundary dependencies and reports unsupported relations as incomplete. Call/return contexts must match.
- **Pre-fix reproductions (now covered by passing regressions):**
  1. Forward slice from one diamond-arm definition does not reach the PHI's consumer: PHI inputs have no reverse `uses` links.
  2. Backward slice from a LOAD result does not reach an exact preceding STORE: it follows address inputs only, not memory contents.
  3. Forward slice from a caller's RCX definition does not reach a known callee's RCX consumer: raw CALL has no argument operand, and no lazy boundary discovery connects the value to the call.
  4. For A→B→C with untouched RCX and RDX and C computing `RCX+RDX`, backward slicing loses A/O1. All implicit B entries share node zero and the visited key omits storage.
- All four diagnostics returned `incomplete=false` for the lost dependency. This violates the design's safe-degradation rule.
- **Additional static gap:** slice state contains no call string/continuation, guard, or object binding. Call effects expand target local reads rather than actual exit values; an overwriting callee that does not read the old storage contributes no origin. Missing target graphs can be skipped without a completeness marker. `GlobalDfgEdgeKind` is declared but not used to represent returned traversal relations.
- **Recommended fix:** centralize typed adjacency/query expansion for value, PHI, address, memory content, argument, effect, and matched-return edges. Include storage, graph revision, context, and guard abstraction in visited-state identity. Resolve demanded exit state for call effects.
- **Regression/validation:** all four diagnostics, bidirectional reachability symmetry, callee constant outputs, two callers/continuations, multiple implicit registers, guarded PHIs, missing targets, and edge-kind filtering. Protect the sparse-entry invariant while adding virtual links.

#### GDFG-R06 — Relative Low P-code branches inside one instruction are flattened — Priority 9/10

- [x] Resolved through the design's safe-degradation fallback in the priority-9 follow-up; see [execution report](../../../tasks/2026-10-12_17-07-29_fix_global_dfg_priority_9.md). Multi-operation control transfers and terminal relative transfers without a decoded destination set `cfg_incomplete` and `has_unmodeled_control_flow`, which slice and point queries propagate. A complete indirect successor table remains usable. Operation-level block splitting is still pending, so these inputs are visibly incomplete rather than modeled as exact intra-instruction CFGs.
- **Expected:** a constant-space BRANCH/CBRANCH target may be relative to the current P-code ordinal. Control-flow splitting must work at operation granularity inside a decoded instruction.
- **Actual/reproduction:** one instruction emits `CBRANCH +3; RCX=1; BRANCH +2; RCX=2; RAX=RCX`, followed by a machine RETURN. The builder publishes one block, no PHI, and an artificial tail-call boundary for the internal BRANCH. It effectively sequences both writes.
- **Root cause:** `effective_flow` examines the last operation and CFG leaders are instruction indexes. `local_branch_target` interprets constant operands as machine addresses; call classification does not distinguish internal relative destinations.
- **Impact:** normal Sleigh-derived multi-operation instructions can acquire incorrect data and control flow. One-operation-per-instruction fixtures systematically avoid this input class.
- **Recommended fix:** normalize machine and relative P-code destinations into explicit operation-level flow targets before block formation. Reject or mark unsupported forms incomplete until implemented; never publish them as complete straight-line semantics.
- **Regression/validation:** intra-instruction diamonds/loops, branches to the next instruction, invalid relative destinations, and combinations with decoded external FlowInfo. Verify that genuine tail transfers remain distinct.

#### GDFG-R07 — Object and tag stability proofs use storage names and omit callee mutations — Priority 9/10

- [x] The two demonstrated false proofs are resolved conservatively in the priority-9 follow-up; see [execution report](../../../tasks/2026-10-12_17-07-29_fix_global_dfg_priority_9.md). Rewriting the observed base storage, a preceding nested call, or a may-alias write in the caller or callee now invalidates same-object/current-tag evidence. This intentionally prefers incomplete evidence; pointer copies, PHI-merged object expressions, and loop-sensitive alias proofs remain conservative precision limits.
- **Expected:** prove equality of the actual object SSA/base expression and validate the discriminator memory observation through caller and callee paths. Historical checks must remain distinguishable from current memory invariants.
- **Actual/reproduction A:** read `RCX.type`, test it, then assign `RCX=RDX` before reading `RCX.field`. The analyzer reports `same_object_proven=true` for the original tag and the new object.
- **Actual/reproduction B:** Y checks `object.type==1` and calls X; X writes `object.type=2` before reading a field. Contextual evidence still reports the caller tag with `incomplete=false`. The existing inside-callee mutation test covers a local tag observation, not this caller-to-callee scenario.
- **Root cause:** normalization retains a `StorageLocation`, discarding the base value's SSA identity. Contextual staleness is checked only between tag read and call in the caller. The shared helper uses numeric operation-ID intervals instead of CFG/MemorySSA paths, so it cannot establish general loop-sensitive stability.
- **Impact:** the service can attach a tag to the wrong object or stale tag state and build unsupported layout hypotheses. Raw register equality is not an object-identity proof.
- **Recommended fix:** retain normalized SSA expressions plus observation/memory versions, alias certainty, and structured predicate polarity. Check may-clobbers across the complete bound context and before each callee access. Represent historical/stale/current evidence separately.
- **Regression/validation:** same register reassigned, pointer copies, PHI objects, different objects with equal offsets, caller/callee tag writes, loop-carried mutations, and negative/range predicates. Ensure grouping never equates a compared constant on a negated branch with a proven tag value.

#### GDFG-R08 — Local input-use summaries confuse derived values, read/modify/write, and slices — Priority 8/10

- [x] Resolved in the 2026-10-12 priority-8 follow-up. Evidence: [SSA entry-origin walk](../src/global_dfg_builder.cppm#L883), [byte/path summary transfer](../src/global_dfg_builder.cppm#L1252), and [range-aware summary query](../src/global_dfg_service.cppm#L77). Entry reads now retain original SSA/PHI origins; byte-slice summaries prevent disjoint alias propagation; read-before-write, opaque-call uncertainty, reachable exits, and non-terminating back-edge paths are modeled conservatively. Tests cover the three reproductions, conditional initialization, partial and zero-extending writes, disjoint slices, infinite/unreachable paths, and opaque calls. Ranges above 256 bytes or with overflowing coordinates widen to Unknown.
- **Expected:** classify whether the requested original entry bits are consumed, independent of later definitions in the same storage. Wider reads consume covered narrower entry slices; reads precede writes within a read/modify/write operation.
- **Actual/reproductions:**
  - `RCX=RDX; RAX=RCX` reports entry RCX as `May`, although RCX's incoming value is overwritten and only incoming RDX is consumed.
  - `RCX=RCX+1` on the only terminating path reports `May`, not `Must`.
  - A real eight-byte RCX entry read queried as its low four-byte slice reports **`ProvenNo`**.
- **Root cause:** `depends_on_entry` checks dependence on any entry, then labels the current operand's storage as the input. The transfer retains unread state after writes and adds a killed state even after a definite read. Queries/summary records use exact equality instead of incoming-bit interval semantics.
- **Pre-fix impact:** downstream input recovery could miss actual input bits or invent local inputs. Reports listed derived flags, loop locals, and unique temporaries as actual incoming-storage reads.
- **Recommended fix:** track original entry-slice origins explicitly; implement a finite bit/range live-and-consumed transfer with read-before-write ordering and an explicit exit policy. Preserve May/Must/Unknown rather than inferring from generic transitive dependence.
- **Regression/validation:** focused tests cover the three diagnostics, conditional initialization, partial overwrites/zero extension, aliased slices, infinite paths, unreachable blocks, and unknown calls. Entry origins are cross-checked against linked SSA/PHI walks.

#### GDFG-R09 — Stack argument tests bypass actual Low P-code memory semantics — Priority 8/10

- [x] Resolved in the 2026-10-12 priority-8 follow-up. Evidence: [stack address normalization](../src/global_dfg_service.cppm#L1525), [affine SP evaluator](../src/global_dfg_service.cppm#L1673), [call-input frame mapping](../src/global_dfg_service.cppm#L1788), and [raw six-argument report fixture](../tests/global_dfg_integration_tests.cppm#L592). Callee stack ranges map through the established call/tail frame transform, then real caller STORE addresses are evaluated as affine entry-SP-relative byte ranges and matched against stored SSA contents. Dynamic or ambiguous SP/address expressions and partial overlaps remain unresolved. Unit cases cover Win64 fifth/sixth slots, frame-adjusted LOAD-to-STORE forwarding, negative locals, and partial overlap; the six-argument report now uses raw STORE/LOAD Low P-code.
- **Expected:** map `Callee.EntrySP+0x28` to `Caller.PreCallSP+0x20`, then resolve the caller's real memory STORE for those bytes.
- **Pre-fix reproduction (now covered by passing regressions):** caller emits `address=SP+0x20; STORE ram[address]=0x55; CALL C`, with an established SP/return-address profile. `resolve_call_input(stack+0x28)` previously missed 0x55 and returned an implicit stack entry without an unresolved remainder.
- **Root cause:** the translated location is searched as an ordinary stack-space output varnode. The x64 integration test writes arguments with `COPY stack:0x20` and `COPY stack:0x28`; the callee reads synthetic stack varnodes directly. No LOAD/STORE/address mapping is exercised.
- **Pre-fix impact:** the report demonstrated arithmetic on pre-normalized pseudo-stack slots, not the planned stack-memory path from canonical Sleigh Low P-code. Real binary stack arguments were unsupported despite the success of the ABI-shaped fixture.
- **Recommended fix:** make stack locations symbolic memory expressions anchored to entry/pre-call SP; normalize real LOAD/STORE addresses and reuse the memory resolver. Label current COPY-stack fixtures as normalized storage fixtures until this path exists.
- **Regression/validation:** focused tests cover actual Win64 fifth/sixth argument stores, frame adjustment plus real load/store copying, negative/local frame offsets, overlapping slots, dynamic SP, tail transfers, and the mandatory `StackTransitNotAutomatic` negative case. The updated byte-exact report renders the raw operations and memory access tables.

#### GDFG-R10 — Local point resolution keeps walking past a call effect — Priority 8/10

- [x] Resolved in the 2026-10-12 priority-8 follow-up. Evidence: [local call-effect barrier](../src/global_dfg_service.cppm#L1290), [nested result accounting](../src/global_dfg_service.cppm#L1310), and [call-clobber regressions](../tests/global_dfg_tests.cppm#L1086). CALL is now a hard path barrier in local point resolution, including depth/cycle exhaustion. Candidate-preserving paths retain target guards; nested incompleteness and visited-state cost are propagated. Tests reject old caller values after unknown and definite writes, preserve them only on a guarded preserving path, and cover mixed/residual targets and a zero-depth query.
- **Expected:** a call-effect result replaces the reaching state on that path; pre-call values survive only under a proven preserving alternative/guard.
- **Pre-fix reproduction (now covered by passing regressions):** caller assigns RCX=100, calls a known function that writes RCX=200, then queries RCX. The result previously contained an unknown effect and the old caller definition as an additional unguarded May alternative.
- **Root cause:** the call branch uses `continue` in the reverse operation loop. It resumes scanning older operations after appending effect alternatives; depth/cycle exhaustion takes the same path. Ordinary definitions stop with `goto value_found_on_path`.
- **Pre-fix impact:** impossible old-value provenance was exposed after definite overwrites and duplicate preserving alternatives could lose target guards. The unknown flag prevented the example from being a single exact 100, but did not make the spurious unguarded provenance correct.
- **Recommended fix:** stop that predecessor path at the effect barrier. Have the effect resolver explicitly represent any preserving branch, with target and path guards. Preserve nested incomplete reasons and cost accounting.
- **Regression/validation:** focused tests cover unknown, definitely writing, preserving, mixed-target, residual, and depth-limited calls. Assertions verify required alternatives and forbidden old-value alternatives.

#### GDFG-R14 — Required interprocedural summaries and acceptance gates remain incomplete — Priority 8/10

- [ ] Partially resolved in the current priority-5-through-8 follow-up; see [execution report](../../../tasks/2026-10-12_18-22-32_fix_global_dfg_priorities_5_to_8.md). **Evidence: design-to-code comparison and focused regression tests.** Current sources: [effective input worklist](../src/global_dfg_service.cppm#L3937), [storage-preservation worklist and cache](../src/global_dfg_service.cppm#L3421), [memory fragment composition](../src/global_dfg_service.cppm#L3575), [snapshot codec](../src/global_dfg_snapshot_codec.cppm), [scale and recursive-summary tests](../tests/global_dfg_tests.cppm#L4149), [contextual reports](../tests/global_dfg_integration_tests.cppm#L1074), and [documented precision limits](../README.md#L70).
- **Expected:** recursive call effects converge in a finite domain; call inputs/outputs and memory fragments compose through virtual edges with explicit budgets and revisions; report and scale gates produce deterministic, verifiable evidence. The design also asks for compiler-generated binary regressions.
- **Implemented since the reviewed revision:** effective input queries traverse with one shared worklist and preserve base consumers; register storage-preservation uses a finite descending worklist over reachable callees and caches only completed facts under transitive graph/target revisions; stale query and call-site identities are rejected; call-context cycles widen explicitly; call-return slices preserve originating call-site guards; exact overlapping byte fragments compose across known callees; nested same-object tag facts filter only definite contradictions; portable snapshots load atomically; dominance/post-dominance/control-dependence indexes exist; and the measured acceptance fixture now combines 1,000,001 local operation/value nodes with a separate 128-function/127-call chain.
- **Remaining gap:** register outputs and memory effects do not share one general value-specific SCC summary lattice. Recursive exact-value and MemorySSA queries stop at their explicit depth/cycle boundary with Unknown. Memory fragments require bounded exact addresses; general points-to aliasing, arbitrary symbolic byte ranges, endianness-sensitive scalar reconstruction, and arbitrary Boolean guard solving are intentionally unsupported. The stress graph is synthetic rather than a broad optimized compiler-generated binary corpus covering exceptions, intrinsics, switch lowering, stack realignment, tailcalls, inline assembly, and unusual conventions.
- **Impact:** implemented relations are conservative and tested, but consumers cannot obtain precise value-specific summaries for every recursive SCC or general aliasing memory effect. The standalone service should not claim complete planned binary-lifting coverage.
- **Recommended fix:** add a finite value-output and memory-summary lattice with SCC widening and dependency invalidation, then add compiled fixtures for the stated compiler behaviors. Keep the existing Unknown fallbacks until those cases have sound positive and negative assertions.
- **Regression/validation:** passing evidence includes mutual-recursive base-consumer behavior, pure-preserving and clobbering SCCs with cache invalidation, growing/shrinking targets, matched cross-return contexts, nested tags and cycle widening, persistence rollback/reload, local and interprocedural overlapping bytes, indexed scale, and the complete focused suite. Runtime/RPC scheduling remains excluded from this standalone service task.

#### GDFG-R11 — Index construction and updates contradict the planned scale model — Priority 7/10

- [x] Resolved in the current priority-5-through-8 follow-up; see [execution report](../../../tasks/2026-10-12_18-22-32_fix_global_dfg_priorities_5_to_8.md). Current evidence: compact immediate memory-predecessor links and a direct memory-access index in [the builder](../src/global_dfg_builder.cppm#L1337), direct entry and reverse caller indexes plus bounded dependency-aware query caches in [the service](../src/global_dfg_service.cppm#L1806), and a measured 1,000,001-node query plus a separate 128-function/127-call worklist query in [the scale test](../tests/global_dfg_tests.cppm#L4149). The final scale artifact records 777,142,272 bytes of positive private-memory growth, one cold miss and 1,000 warm hits, and 382 states for the multi-function query.
- **Expected:** indexed relevant lookup, incremental reverse-link maintenance, bounded memory, and versioned cached demand queries.
- **Actual:** each memory access stores IDs for every earlier same-space access: `M*(M-1)/2` entries. At 10,000 accesses that is about 400 MB of raw IDs; at 100,000 it is about 40 GB, before vector overhead. Each target update rebuilds caller indexes across the project; each direct-target lookup scans installed functions. Point/value lookups repeatedly scan vectors despite available block identity data. No resolver cache or register interval-definition index exists.
- **Impact:** memory usage and publication cost can dominate before the required million-node scenario. A small unit suite does not validate scale.
- **Recommended fix:** use a compact memory-version/effect chain with lazy alias queries, address-to-function lookup, operation-position/value indexes, incremental inverse links, versioned summaries, and dependency-tracked caches.
- **Regression/validation:** measure build bytes/time, single-target update work, cache hits/misses, states visited, and large-function memory behavior. Record machine/configuration and repeat counts in a separate performance artifact; avoid unstable durations in byte-exact goldens.

### Medium

#### GDFG-R12 — Query contracts cannot pin or validate the graph revision of their inputs — Priority 7/10

- [x] Resolved in the current priority-5-through-8 follow-up; see [execution report](../../../tasks/2026-10-12_18-22-32_fix_global_dfg_priorities_5_to_8.md). Node references, program points, call-site IDs, symbolic values, slice origins, and query results carry graph/target revisions; stale expected revisions return explicit diagnostics. `StaleGraphAndTargetReferencesAreRejected` and `BodyMutationInvalidatesCallTargetOverlay` cover stale point, summary, and call-site behavior.
- **Expected:** a client retaining an immutable graph can query its node identities against that revision, or receive an explicit stale-reference diagnostic. Results must identify their graph/target snapshot.
- **Actual/reproduction:** save old O1, rebuild the function with a different O1, then query `{FunctionKey, operation=1}`. The service silently interprets it in the newest graph. Program points, slice origins, and persistent symbolic value IDs omit graph version; target revision is not returned in resolution results. A shared lock gives one coherent current view within a query, but cannot distinguish stale client identities.
- **Impact:** future service/runtime consumers can attach results to the wrong immutable graph after asynchronous rebuilds. The current old-handle test does not query through that old handle.
- **Recommended fix:** accept revision-pinned node/program-point references or a snapshot handle; expose consulted revisions in results. Add explicit exit-policy and memory-location semantics to the contract while it is still standalone.
- **Regression/validation:** stale operations/values/call sites, old-snapshot queries during publication, and cross-function results with mixed source handles. Avoid making prototype changes rebuild machine graphs.

#### GDFG-R13 — Query budgets and truncation are not consistently observable — Priority 7/10

- [x] Resolved in the current priority-5-through-8 follow-up; see [execution report](../../../tasks/2026-10-12_18-22-32_fix_global_dfg_priorities_5_to_8.md). Context, input-summary, storage-preservation, memory, and call-output paths now share bounded accounting or return explicit limit reasons; result DTOs carry completeness, reason, visited-state, graph-revision, and target-snapshot fields. Tests cover zero/one contexts, depth/state exhaustion, recursive summary budgets, unknown-remainder policy, and call-context cycle widening.
- **Expected:** every dropped context/path or exceeded budget is visible to callers, and one query budget accounts for nested work.
- **Actual/reproduction:** request at most one context for a function with two incoming sites. The `for` loop breaks before queuing the current parent; `pending` may be empty, so even `context_budget_hit` can be false. The API returns only a vector, with no aggregate completeness/reason. A depth-limited context is skipped silently. Nested resolution resets state counters; recursive preservation has no passed budget; service-specific unknown reasons are not always propagated. `include_unknown_remainders` is declared but never read.
- **Impact:** empty/short results can look exhaustive, and configured budgets do not reliably bound or explain work. This directly undermines negative conclusions and scale diagnostics.
- **Recommended fix:** share a budget/accounting object across all expansions and return a contextual result envelope with completeness, reason, retained residuals, and consulted revisions. Define and honor every policy field; budget guard/alternative memory too.
- **Regression/validation:** zero/one contexts, multiple callers, nested depth limits, large acyclic preservation chains, shared nested-state exhaustion, and explicit unknown inclusion behavior.

#### GDFG-R15 — Accepted reports contain semantic contradictions and weakly asserted observations — Priority 6/10

- [x] Resolved for the recorded contradictions in the current priority-5-through-8 follow-up; see [execution report](../../../tasks/2026-10-12_18-22-32_fix_global_dfg_priorities_5_to_8.md). Report tests assert edge ordinals and PHI slots, unique aliases, and exact type-guard ownership for subtype loads; sketches now show the correct register aliases and explicit Ped padding; the Win64 case uses raw SP-relative STORE/LOAD operations; two-caller and nested reports render typed context envelopes; all eight checked-in reports compare byte-for-byte. Renderer-specific Mermaid QA remains a separate R17 item.
- **Expected:** report diagrams, tables, sketches, and query conclusions agree with independently asserted semantics. Exact IDs/slots must preserve the public contract.
- **Actual:** every CFG outgoing ordinal is zero, including both branches of the same source; the field is never assigned in `append_cfg_edge`. Reports preserve incorrect guards and empty PHIs from R03/R04. The overlap fixture labels input storage `register:0x18:2` as `accumulator bytes 0 through 1`, although the accumulator is at `0x80`; its C sketch calls that input `narrow_replacement`. The Ped sketch declares an eight-byte Entity prefix followed immediately by floats, but comments/Low P-code place those floats at +16/+20; no padding/reserved fields account for the gap.
- **Additional limits:** Query observations are supplied prose, not serialized query result objects. The newest discriminator report asserts opcode counts and offsets, not the claimed per-field guards. The newest two-caller report explicitly runs no context aggregation, so it does not visually verify the design's X/Y/Z engine. The x64 case uses synthetic COPY-stack storage (R09).
- **Impact:** readers can learn the wrong control flow, register relationship, or layout from passing reports. Golden equality establishes stability, not semantic correctness.
- **Recommended fix:** assert graph invariants and semantic results before printing; generate observations from typed query results; correct sketches/aliases deliberately. Assign and round-trip outgoing ordinals. Review expected-versus-generated diffs before updating baselines.
- **Regression/validation:** table-to-graph ID/slot checks, valid PHI inputs, actual guard/evidence assertions, storage alias uniqueness, sketch offset consistency, and independent expected query rows.

#### GDFG-R16 — Telemetry exists, but coverage and diagnostic identity are incomplete — Priority 5/10

- [x] Resolved in the current priority-5-through-8 follow-up; see [execution report](../../../tasks/2026-10-12_18-22-32_fix_global_dfg_priorities_5_to_8.md). Build, publication, persistence, context, and resolver boundaries emit spans/structured lifecycle or failure logs with bounded counts, revisions, result categories, and logical operation IDs. `BuildEmitsStageSpansAndCounts`, cache-revision cases, and `FailedPointQueryEmitsCorrelatedIdentityAndDiagnostic` capture success/failure spans and required logs and assert function identity, graph revision, cache behavior, diagnostics, and operation correlation.
- **Expected:** service operations expose bounded identity/revision, outcomes, budgets and meaningful costs; tests cover successful and failing queries, logs, and operation correlation.
- **Actual:** useful stage spans and structured build/update logs are present. The sole telemetry test checks three stage names, service outcome and positive duration; despite its name/comment, it does not assert service counts. There is no focused test of query failure/partial spans, structured logs, active operation correlation, or nested accounting. Public operations rely on an ambient operation ID and do not document standalone ownership of that context. Graph version/counts alone do not identify which function was analyzed in a trace containing several builds.
- **Impact:** analysis errors and scaling work cannot yet be followed reliably from a standalone service report/trace. R13 can also report an incomplete context search as an `ok` span.
- **Recommended fix:** standardize function/graph/target revision attributes and completeness reasons; document ambient context expectations. Add service-level log/query/error coverage using the existing telemetry facilities. If capture filters service attributes, use a supported test seam or separately authorize the minimal shared harness extension; do not remove meaningful assertions silently.
- **Regression/validation:** invalid input, missing nodes, residual targets, budget exhaustion, known-target refinement, multi-function traces, and exact operation-ID correlation. Measure aggregate stage costs; avoid hot per-operation logging.

### Low

#### GDFG-R17 — Diagram presentation omits essential relationships and loses visual provenance — Priority 3/10

- [ ] Unresolved. **Evidence: generator and all seven report sources.** Sources: [CFG labels](../tests/global_dfg_report_generator.cppm#L290), [collapsed value endpoint](../tests/global_dfg_report_generator.cppm#L352), [DFG edges](../tests/global_dfg_report_generator.cppm#L383), and [call table](../tests/global_dfg_report_generator.cppm#L495).
- **Expected:** a reader can follow concrete queries across functions, distinguish dependence kinds and unknowns, and map a visible relationship to the full stable graph identity.
- **Actual:** all graphs are unstyled flowcharts. CFG labels show taken/fallthrough but no predicate expression. DFG edges have input ordinals but no value/address/memory/control category; no global call-binding view exists. Collapsed edges preserve producer O IDs but omit the collapsed V ID, despite the comment claiming identity preservation. Call kinds are numeric. Memory tables omit normalized base/offset and alias certainty. Labels are assembled with literal `\\n`, although `mermaid_label` converts only real newline characters to `<br/>`; the intended multiline formatting is not explicitly emitted as HTML line breaks.
- **Impact:** large figures require repeatedly opening tables and inferring semantics. Literal newline escapes are renderer-dependent presentation debt; no renderer-based visual QA was completed in this review, so a universal rendering failure is not claimed.
- **Recommended fix:** implement the prioritized visual sections below with a compact default view, detailed collapsible tables, stable short IDs, and explicit `<br/>` labels. Keep raw facts distinguishable from sketches and hypotheses.
- **Regression/validation:** parse/render every Mermaid block using the repository's chosen renderer, assert endpoint/value-ID correspondence, and inspect the dense loop and multi-function reports at normal reading width.

#### GDFG-R18 — Documentation status is already inconsistent with the implementation history — Priority 2/10

- [ ] Unresolved. **Evidence: documentation inspection.** Sources: [earlier execution report](../../../tasks/2026-10-12_12-54-31_global-isolated-dfg.md), [service README](../README.md#L25), and [test README](../tests/README.md).
- **Expected:** published completion/count/precision claims remain synchronized with the code and clearly distinguish original implementation results from later additions.
- **Actual:** the earlier report mentions 42 tests in its timeline but 40 in its final outcome, and records three reports; current HEAD has 46 tests/seven reports. The README first describes partial overlaps as unknown, then later documents profile-driven composition. Some interface comments promise matched-context slice results although the engine has no continuation state.
- **Impact:** future work can mistake an old partial milestone or an interface aspiration for current guarantees.
- **Recommended fix:** retain historical timestamps/results accurately, append later milestones rather than rewriting history, and align public comments/README guarantees with implemented behavior. Link the unresolved review before claiming full completion.
- **Regression/validation:** review all user-visible guarantees and report counts alongside each feature milestone.

## Design Compliance by Phase

Completion rubric: **0/5** absent; **1/5** vocabulary/skeleton; **2/5** useful limited implementation; **3/5** broad partial capability; **4/5** acceptance gate satisfied with minor gaps; **5/5** complete gate plus regression evidence. Half points distinguish substantial limitations. Weights favor correctness and the standalone service; excluded runtime integration has zero weight.

| Phase | Weight | Completion | Weighted points | Delivered | Open gate / finding |
|---|---:|---:|---:|---|---|
| 0: semantics and oracle fixtures | 10 | 2/5 | 4 | Independent raw-input proof; explicit storage/effect profile; contradictory metadata fixture. | No documented native-action inventory/oracle comparison or complete machine semantics. Custom builder choice lacks equivalent acceptance evidence. R03/R06/R09. |
| 1: isolated local graph | 20 | 2.5/5 | 10 | Portable snapshots, operations/blocks/edge IDs, sparse entries, call barriers, local indexes. | Broken cyclic PHIs and internal branches; outgoing slots wrong; definition interval index absent. R03–R06/R08. |
| 2: lazy registers and stack | 20 | 2/5 | 8 | Before/after queries; implicit entries; toy transit; explicit register compositions; constant SP deltas. | Raw stack memory unresolved; overlapping demand-only reads limited; call barrier traversal flawed. R02/R08–R10. |
| 3: virtual links and targets | 15 | 2/5 | 6 | Direct/indirect candidates, residuals, target revisions, reverse caller lookup, no target-only local rebuild. | No matched returns/cache invalidation; stale overlay survives body mutation; forward transit incomplete. R01/R05/R12. |
| 4: memory, guards, paths | 15 | 1.5/5 | 4.5 | Exact absolute-store queries, predecessor memory walk, explicit switch facts, bounded textual guards. | False exact memory, wrong reaching predicates, no dominance/post-dominance/CDG/guard DAG, no byte composition. R02/R03/R11. |
| 5: contextual discriminator engine | 10 | 1.5/5 | 3 | Direct-caller toy tag evidence, separate local guards, tentative shared layout with `proves_inheritance=false`. | Wrong SSA object identity; callee mutation ignored; nested binding/filtering/cycles missing. R07/R13/R14. |
| 6: standalone scale/reliability | 10 | 1/5 | 2 | Basic limits, mutex-coherent query/publication, spans/logs, deterministic local reports. | No SCC summaries, selective dependency cache, reload test, real compiled regressions or million-node measurements. R11–R16. |
| **Total** | **100** | | **37.5 ≈ 38/100** | | |

### What is already useful and verified

- [x] The service is independent of `services/decompiler`; CMake links Core, RuntimeTelemetry and Std only.
- [x] Core exposes value-only DTOs and a reusable service interface; no native decompiler pointer escapes.
- [x] Immutable graph ownership and the shared-lock query boundary prevent half-published target rows within one query.
- [x] Sparse entry allocation and one-register A→B→C transit are demonstrated without a persistent B.RCX entry.
- [x] Target-only candidate changes preserve local graph object identity and node IDs in focused tests.
- [x] Unknown targets/residual indirect candidates remain explicit in the tested resolver paths.
- [x] Exact-profile narrow-register preservation and EAX-style zero extension have dedicated structural tests.
- [x] Local target/fallthrough meaning and parallel incoming edge identities are represented explicitly in supported instruction-level CFGs.
- [x] Seven separate integration cases generate per-function CFG/DFG reports; the original two challenging fixture shapes and a multi-function fixture are present.
- [x] English purpose comments, type/member documentation, meaningful stage spans, and module READMEs are substantial strengths.

These checked strengths are scoped to their demonstrated paths; they do not discharge the high findings.

## Mandatory Test Matrix: All 50 Design Cases

**Covered** means a meaningful passing controlled scenario exists for the named requirement. **Partial** means the existing setup/assertions cover only part of the requirement. **Failing** means review established a counterexample to its claimed invariant. **Missing** means no matching acceptance scenario/engine was found. Similar names are not treated as equivalent tests.

Across the 50 required cases: **17 Covered, 16 Partial, 7 Failing, and 10 Missing**. These are requirement classifications, not counts of GoogleTest cases; one existing test can exercise several requirements, and a passing narrow fixture can coexist with a failing counterexample.

### Local SSA and type independence

| Required case | Status | Existing evidence and remaining issue |
|---|---|---|
| LocalEntryOnlyOnUse | Covered | `SparseEntryValuesAndOpaqueCallEffects` plus three-function report; no eager ABI entry allocation. |
| TypeMetadataInvariant | Covered | Conflicting signatures/names yield equal machine operations/value links. Full guard/edge serialization comparison should still be added. |
| RegisterPartialOverwrite | Partial | Explicit profile composition passes; automatic aliases, generic slicing and demand-only compositions are incomplete. |
| EaxZeroExtends | Covered | Explicit zero-extension rule removes prior high-bit input; architecture adapter remains external. |
| PhiByEdgeSlot | Partial | Parallel incoming IDs/slots pass; outgoing ordinals remain wrong and PHI reverse links are absent. |
| LoopPhi | Failing | One test checks a two-input PHI and termination; R04 exposes unsealed PHIs. |
| ReadAfterWriteVsReadBeforeWrite | Failing | Conditional test exists; R08 demonstrates incorrect original-input and read/modify/write facts. |
| ReturnNotPrototypeDriven | Covered | Raw RETURN remains unchanged under recovered prototype differences. |
| UnknownCFGEdge | Covered | Unrecovered BRANCHIND marks incomplete local CFG/guards. |

### Calls and transit

| Required case | Status | Existing evidence and remaining issue |
|---|---|---|
| TransitRCX_A_B_C | Covered | Single-register backward transit is asserted and reported. Multi-register/global directions remain R05. |
| MixedTransitAndTransform | Partial | Separate origins/ADD are checked; combined transit state and forward traversal are not reliable. |
| CallClobberCannotLeakOldValue | Partial | Existing test checks unknown presence; R10 proves old unguarded provenance remains. |
| KnownPreservingTargetRefinesEffect | Covered | Leaf preservation refines without rebuilding local graph. |
| MultipleTargetsJoin | Partial | Preserve/unknown union exists; actual overwriter exit relation and full target-conditioned guards are absent. |
| ResidualIndirectTarget | Covered | Known candidates do not remove residual uncertainty. |
| TargetSetChangesBothWays | Covered | Candidate growth/shrink and revision changes are exercised. |
| TailcallStackSemantics | Partial | Return-address shift differs in normalized stack fixtures; raw stack memory remains R09. |
| SameCallsiteMultipleContexts | Missing | No context-preserving guarded call-state acceptance case. |
| CrossReturnMismatch | Missing | No continuation model or two-caller matching test. |
| MutualRecursionFixedPoint | Partial | Existing test expects Unknown termination, not a preserved base-effect SCC fixed point. |
| UnknownABIConservative | Covered | Machine inputs are not suppressed by an assumed standard argument register list. |

### Stack and memory

| Required case | Status | Existing evidence and remaining issue |
|---|---|---|
| Win64FifthArg | Partial | Synthetic COPY-stack slot mapping passes; real SP-relative STORE diagnostic fails. |
| StackFrameAdjustment | Partial | Constant SP arithmetic and normalized stack outputs tested; real chained LOAD/STORE moves absent. |
| StackTransitNotAutomatic | Covered | Normal-frame slot equality does not automatically create forwarding in the controlled fixture. |
| StackUnknownSP | Covered | Dynamic SP mapping returns explicit uncertainty. |
| AliasMayVsMust | Partial | Dynamic-store unknown fallback exists; structured may/must alias alternatives and proof are incomplete. |
| CallMayWriteMemory | Failing | Unknown local call barrier tested; known callee STORE produces false preservation through call-output API, R02. |
| PointerChase | Missing | No two-level pointer-field/pointee distinction acceptance case. |
| OverlappingFieldWrites | Partial | Conservative partial-overlap fallback exists; byte/bit composition and the mandatory dedicated test are absent. |

### Guards and contextual evidence

| Required case | Status | Existing evidence and remaining issue |
|---|---|---|
| IfVehicleThenField | Partial | Positive toy evidence passes; SSA identity and reaching predicate counterexamples fail. |
| IfPedElseIf | Partial | New report contains separate flag storage and field offsets; guards/evidence are not asserted semantically. |
| PhiConditionalValue | Missing | No slice/evidence test asserts each PHI alternative's actual edge guard. |
| SwitchDiscriminator | Partial | Provider-supplied case guards retained; discriminator/default evidence integration not complete. |
| IncompleteJumpTableGuard | Covered | Explicit residual edge degrades guard completeness. |
| XZTwoCallerGuards | Covered | Toy unit test preserves two contexts/tags and local guard TRUE. New report does not run that aggregation. |
| GuardWrongObject | Failing | Different-register negative exists, but reassignment of the same register incorrectly proves identity. |
| GuardModifiedBeforeCall | Partial | Linear intervening call/store cases exist; CFG/loop-sensitive memory stability absent. |
| GuardModifiedInsideCallee | Failing | Local case passes; contextual caller-tag/callee-write diagnostic fails. |
| ContextSpecificXFields | Missing | No internal-alternative filtering under caller contexts. |
| NestedTagHierarchy | Missing | No nested tag/flags predicate-and-field-set acceptance case. |
| CommonFieldNotInheritanceProof | Covered | Tentative shared layout retains `proves_inheritance=false`. |
| CallContextCycles | Missing | No memoized cyclic-context engine with an aggregate completeness contract. |

### Incremental, persistence and scale

| Required case | Status | Existing evidence and remaining issue |
|---|---|---|
| IndirectResolveNoRebuild | Covered | Late target update preserves graph identity and local IDs. |
| SelectiveInvalidation | Missing | No dependent query/summary cache exists to exercise this requirement. |
| SnapshotConsistency | Covered | Shared lock and concurrent target test establish a coherent target set for each query. Stale client versions are a separate R12 issue. |
| PersistenceReload | Missing | No graph/target serialization and reload equivalence test. |
| UnknownNeverBecomesProvenNo | Failing | Incomplete-CFG fixture passes; narrower slice of a wider entry read incorrectly returns ProvenNo. |
| MillionNodeIndexedQueries | Missing | No measured large synthetic program, cache rates, memory cap or indexed query benchmark. |
| QueryBudgetReportsIncomplete | Partial | One-state slice truncation passes; context truncation/nested accounting remain R13. |
| BytecodeMutationRebuild | Failing | New COPY revision and old-handle immutability pass; changed call semantics retain stale overlay, R01. |

Additional required coverage is absent for real compiler-generated binaries across optimization, intrinsics, exceptional/unwind paths, switch lowering, stack realignment, inline assembly, vtable calls and unusual ABI cases. Hand-authored Low P-code remains valuable but does not replace that regression layer.

## Integration Report Audit

All seven report texts and their fixture/generator paths were inspected. Their byte-exact comparisons pass. Mermaid source/graph structure was reviewed; **browser/CLI rendering and screenshot QA were not performed**, so layout claims are limited to emitted Markdown/source. This limitation should be closed when implementing the visual recommendations.

| Report | What is correct/useful | Problems or missing evidence | Trust assessment |
|---|---|---|---|
| [IrreducibleThreeEntryStateMachine](../tests/reports/control_flow/IrreducibleThreeEntryStateMachine.md) | Explicit multi-entry loop CFG, all operations/PHI rows, source sketch and raw input. | Reused condition storage produces incorrect dispatch/exit predicates; summaries list derived storage as incoming reads; all outgoing slots zero. Dense DFG has no loop/SCC grouping or highlighted query. | Graph topology is useful; guards/input conclusions require R03/R08 fixes. |
| [OverlappingSubregisterWritesThroughLoopJoins](../tests/reports/control_flow/OverlappingSubregisterWritesThroughLoopJoins.md) | Preserving write rules and composition edges are visible; five-byte SUBPIECE retained. | Four empty PHIs; e5/e6 repeat the wrong test; `register:0x18:2` mislabeled as part of accumulator at `0x80`; no bit-range diagram or query validation. | Must not be used as a correct SSA/guard reference in its current form. |
| [TransitRegisterAcrossThreeFunctions](../tests/reports/interprocedural/TransitRegisterAcrossThreeFunctions.md) | A's definition, B's absent persistent RCX entry and C's real local use are correctly asserted for one register. Prose explicitly avoids claiming resolved LOAD contents. | Three separate graphs do not visually show boundary bindings or the backward query; effective May appears only as prose; no target revision/context table. C source sketches use a global RCX convention for explanation only. | Valid narrow transit example; not a general global-slice demonstration. |
| [DiamondJoinUsesExactIncomingEdgePhi](../tests/reports/control_flow/DiamondJoinUsesExactIncomingEdgePhi.md) | Two incoming PHI slots and distinct arm definitions are asserted; compact readable example. | Outgoing ordinals wrong; forward propagation through PHI is broken but invisible; alternative guards not shown on a dedicated query slice. | Good backward join illustration after ordinal correction; bidirectional correctness not established. |
| [MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument](../tests/reports/abi/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md) | Positional RCX/XMM1/R8/R9 mapping and raw 2.5f bits are checked; +0x28/+0x30 to +0x20/+0x28 arithmetic demonstrated. | Both stack arguments are COPY-stack pseudo-storage, not real memory; report hides that distinction under a canonical Low P-code boundary statement. No stack frame picture or actual binding/result table. | Correct normalized slot exercise; not evidence of raw Win64 stack-memory resolution. |
| [DiscriminatorSelectsVehicleAndPedFields](../tests/reports/class_recovery/DiscriminatorSelectsVehicleAndPedFields.md) | Shared prefix and six offsets are present; separate flags avoid the reused-flag failure; local branch structure is understandable. | Ped C layout lacks padding for +16/+20; test checks counts/offsets rather than guard/evidence results; no field-layout/guard matrix, unknown memory-origin legend, or returned evidence. | Useful local input illustration; no acceptance proof for the discriminator engine. |
| [GuardedVehicleAndPedCallersRemainSeparate](../tests/reports/class_recovery/GuardedVehicleAndPedCallersRemainSeparate.md) | X stays locally unconditional and Y/Z are rendered separately; report explicitly says aggregation is not run. | No visible contextual guards on X's accesses, object bindings, tag evidence or call-chain queries; separate graphs leave the key X/Y/Z relationship to prose. | Honest local separation example; the central contextual behavior still needs a report. |

### Why the golden checks did not catch these problems

`verify_function_report` compares complete generated text with a baseline and additionally checks collapsed storage-vertex formatting. It does not independently prove CFG/SSA/memory semantics. Fixture assertions often check counts, selected nodes or existence of an unknown, so an invalid empty PHI or wrong guard can be accepted once and remain a stable golden. Keep byte-exact comparison, but place semantic invariants and expected query results before it.

## Recommended Markdown Visualization Design

The goal should be **maximum useful visibility**, with several focused views linked by stable IDs. One increasingly large DFG becomes harder to read; keep complete tables in `<details>` and show the relationships needed for each question in small diagrams. All recommendations below are proposed output, not claims that the current engine already computes the necessary facts.

### Priority and implementation order

| Priority | Addition | What it makes understandable | Required data |
|---:|---|---|---|
| 10 | Correctness/completeness panel plus expected-versus-actual query table | Which conclusions are proven, possible, stale, unresolved or truncated. | Typed result envelopes, reasons, invariants, consulted revisions. |
| 9 | Whole-program call/binding overview | Which local graphs are connected; where registers/stack/memory cross boundaries. | Call sites, target candidates/residuals, demand-only entry bindings. |
| 9 | Highlighted backward and forward query slices | Exact origin-to-consumer path and every unresolved branch. | Typed edges, guards, matched contexts, origin IDs. |
| 9 | Context/object/tag/field matrix and object layout diagram | Why the same X field is observed under vehicle and ped contexts without proving inheritance. | SSA object binding, tag observation/version, local/contextual guard and alias certainty. |
| 8 | PHI slot diagram linked to CFG edges | Which predecessor occurrence supplies each value, with polarity and guard. | Valid sealed PHIs, incoming/outgoing edge slots. |
| 8 | Stack frame boundary diagram | Entry SP versus pre-call SP, return address, frame delta and byte correspondence. | Normalized actual memory expressions and frame transform. |
| 8 | Register byte/bit composition bands | Which bytes come from prior state, narrow write or architectural zeros. | ISA write rules, slice offsets/widths and SSA inputs. |
| 7 | Memory-effect timeline per query | Last must-alias store, intervening may-alias writes/calls, and entry-memory fallback. | Memory versions/effects, alias class, CFG path guards. |
| 7 | Incremental before/after target revision view | What changed after a target discovery and which local IDs stayed fixed. | Two coherent snapshots and dependency invalidation records. |
| 6 | Local/effective input summary matrix | B can have no materialized RCX entry yet effectively consume RCX through C. | Correct per-slice May/Must/Unknown, exit policy, summary revision. |
| 5 | Telemetry stage tree and deterministic query cost counters | Which stages ran and where bounded work went. | Captured span outcomes, normalized counts, visited states/cache stats. |
| 3 | Legend, named call kinds, navigation, stable links and consistent line breaks | Makes all other views readable without interpreting enum numbers or giant tables. | Renderer-safe labels, anchors, display aliases plus raw identities. |

### Suggested report structure

1. Case purpose, explicit expected invariants and an assertion checklist.
2. Snapshot/schema/architecture/effect-policy identity and completeness summary.
3. Call graph and a compact demand-binding table for multi-function cases.
4. Per function: explanatory sketch, input Low P-code, CFG with real predicates, compact DFG grouped by block/SCC, input-use summary, and memory accesses.
5. Query-specific slices in both directions with numbered steps and a typed result table.
6. Contextual field/evidence section, including wrong-object/stale/unknown alternatives and tentative hypotheses.
7. Target-update comparison, budgets, unresolved reasons and cost counters where relevant.
8. Full operations, SSA values, use links, CFG slots and memory facts in collapsible tables.

Use colors plus text/shapes: entry nodes rounded, PHIs diamonds, calls double-bordered, unknowns dashed/red, memory states distinct, contexts labeled C1/C2. Do not rely on color alone. Distinguish **value**, **address**, **memory content**, **control**, **may-alias**, **argument binding**, and **return/effect** edges. Place the legend next to each figure family.

### Example: make the existing transit report explain its query

Proposed overview based on the currently demonstrated single-register fixture:

```mermaid
flowchart LR
    subgraph A["transit_A"]
        A1["O1 / V1<br/>RCX := 0x123400"]
        AB[["call A to B"]]
    end
    subgraph B["transit_B"]
        BI(["implicit Entry RCX<br/>no persistent SSA node"])
        BC[["call B to C"]]
    end
    subgraph C["transit_C"]
        CI(["materialized Entry RCX"])
        CA["address := RCX + 0x30"]
        CL["LOAD 4 bytes<br/>contents unresolved"]
    end
    A1 -->|pre-call reaching value| AB
    AB -.->|query-time binding| BI
    BI -.->|transit mapping| BC
    BC -.->|query-time binding| CI
    CI -->|address dependence| CA
    CA -->|address dependence| CL
```

The dashed links must be labeled virtual/query-time so readers do not infer stored argument nodes in B. Follow it with rows containing query API/point, caller and callee coordinates, returned Function/GraphVersion/ValueId, guard, certainty, unresolved reason, and provenance. Highlight the same steps in each local graph.

### Example: contextual evidence for the two-caller report

This is a proposed view for a future test that actually invokes and asserts the contextual engine:

```mermaid
flowchart TD
    Y["Y: historical check object.type == 1"] --> CY[["context C1 / call Y to X"]]
    Z["Z: historical check object.type == 2"] --> CZ[["context C2 / call Z to X"]]
    CY -.->|SSA object binding and memory stability proof| X["X: shared field LOAD<br/>local guard TRUE"]
    CZ -.->|SSA object binding and memory stability proof| X
    X --> E["two separate evidence records<br/>tentative shared layout"]
    E --> H["inheritance remains unproven"]
```

| Context | Local guard | Caller guard | Object binding | Tag stability at access | Result status |
|---|---|---|---|---|---|
| C1: Y→X | TRUE | type observation == 1 | Exact SSA base relation required | Proven unchanged or explicitly stale/unknown | Separate evidence with provenance |
| C2: Z→X | TRUE | type observation == 2 | Exact SSA base relation required | Proven unchanged or explicitly stale/unknown | Separate evidence with provenance |
| Residual/unknown caller | TRUE | Unknown | Unknown | Unknown | Incomplete context set |

For the subtype fixture, add a layout table or SVG/Mermaid view with offsets, widths, actual normalized base SSA ID, accesses, and guards. Include reserved bytes explicitly. A two-dimensional field-by-context matrix immediately shows common versus conditional fields without asserting source inheritance.

### Example: PHI, stack, and memory views

- **PHI:** a small three-column diagram `predecessor edge eN / incoming slot → source V → PHI V → consumer O`. Put the actual edge guard on each input. Display an explicit error if any slot is missing; never print an empty PHI as an ordinary value.
- **Stack:** show `Caller.EntrySP`, `PreCallSP=EntrySP+delta`, `Callee.EntrySP=PreCallSP-8`; align byte bands for caller `+0x20` and callee `+0x28`. Draw the actual STORE/LOAD/value path. Tail transfer gets a separate diagram with zero additional return-address shift.
- **Register pieces:** render byte positions 0…7 as a table, one row before and one row after each partial write. Color/text-label old SSA bytes, written bytes, and zeros; explicitly mark endianness and architecture assumptions. This would make the overlap fixture much easier to validate.
- **Memory:** show STORE→memory version→LOAD content separately from pointer→address→LOAD. Insert unknown call/may-alias clobber nodes along the memory path; include entry memory if no local source is established.

### Determinism and rendering checks

- Serialize typed results in deterministic order; retain raw IDs and coordinates beside aliases. Include collapsed V IDs on direct producer-to-consumer edges.
- Use explicit `<br/>` in Mermaid labels and escape all node/edge text. Render all Mermaid blocks with a pinned supported version; check the dense irreducible graph, long call-site labels, quoted text, pipes, angle brackets and negative/range predicates.
- Keep wall-clock timings, absolute paths and process trace IDs outside byte-exact goldens. Put measured performance and trace artifacts in separate validation reports; golden reports can contain deterministic stage names, budgets, state counts and normalized outcomes.
- Add semantic preconditions: nonempty/sealed PHIs, unique outgoing ordinals, edge-slot round trips, def/use symmetry, valid IDs, and complete-result dependency checks. Fail before comparing the golden when an invariant is broken.
- On intentional updates, inspect a generated-versus-baseline diff and summarize why graph semantics changed. A golden update must not become the mechanism that accepts an unexplained logic regression.

## Prioritized Remediation Roadmap

| Order | Work | Priority | Completion criterion |
|---:|---|---:|---|
| 1 | Repair stale target overlays, memory-location/call effects, SSA predicates and object identity. | 10 | R01/R02/R03/R07 diagnostic scenarios pass; no false exactness or wrong-object proof. |
| 2 | Correct operation-level CFG and sealed cyclic SSA; add graph invariant validation. | 9 | R04/R06 and PHI/edge round-trip checks pass across loops, parallel edges and internal branches. |
| 3 | Rebuild typed slice expansion with storage/context-aware state and matched returns. | 9 | R05 diagnostics plus CrossReturnMismatch/SameCallsiteMultipleContexts pass in both directions. |
| 4 | Correct bit-range input summaries, call barriers and raw stack-memory mapping. | 8 | R08/R09/R10 pass; real Win64 argument STORE/LOAD fixtures resolve. |
| 5 | Add SCC summaries, coherent revision-pinned contracts and complete budget envelopes. | 8 | Recursive base effects retained; stale references rejected; every truncation visible. |
| 6 | Replace quadratic memory lists and project-wide rebuilds with indexes/caches/dependency maintenance. | 7 | Million-node/indexed-update benchmark records bounded memory and relevant-state costs. |
| 7 | Complete remaining guard/alias/context, persistence and real compiled regression gates. | 7 | Mandatory matrix has explicit passing acceptance evidence, not substitutes by name. |
| 8 | Correct and enrich visual goldens from asserted query data; add telemetry coverage and renderer QA. | 6 | Seven existing reports semantically corrected; global/context/stack/PHI/memory views verified; partial/failure telemetry asserted. |

## Validation Performed

| Command / check | Runs | Result | Duration |
|---|---:|---|---|
| `cmd /c build.bat global_dfg --test` | 2 | Passed; first at initial HEAD, second after restoring all temporary diagnostics at final reviewed HEAD. | 31.602 s and 9.194 s. CTest owner entry 0.08 s and 0.10 s. |
| `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_brief=1` | 2 | Passed: 44 tests initially; **46 tests** finally, eight suites. | GoogleTest body time 29 ms and 38 ms. |
| Temporary `build.bat global_dfg --test --gtest_filter=GlobalDfgReviewProbe.*` | 3 | Compiled successfully; semantic assertions failed: 10/10, 15/15, and **17/17** diagnostic scenarios. | 35.943 s, 10.291 s, approximately 9.6 s for the third command. |
| Source restoration | After each probe batch | Original test bytes restored in `finally`; SHA-256 confirmed in the first two runs and final clean implementation diff confirmed restoration. | Included in diagnostic command timings. |
| Golden verification | Normal focused suite | All seven complete report baselines matched after source restoration. | Included above. |
| Source/design/report inspection | One review pass with targeted follow-ups | Findings and all 50 mandatory cases mapped above. | See execution report for total process timing. |
| Read-only Markdown artifact audit | Initial pass and corrected classification pass | Seven generated files equal their baselines; 12 functions, 24 Mermaid blocks and 331 emitted edges. No undefined endpoints found by the simple source parser; code fences/details balanced. Four empty PHI rows confirmed in the overlap report. | 0.220 s and 0.138 s. This is source integrity, not Mermaid rendering or semantic validation. |
| Relative file/line references and whitespace diff | Final documentation checks | All 96 checked relative file targets exist and cited line numbers are within their files; code fences/details balanced; `git diff --check` passes. | Subsecond commands. Two audit-harness false positives were corrected by excluding Markdown code spans/fences; neither was a report or service regression. |

The build wrapper exceeded the command runner's initial 30-second wait twice; each completion was collected once. There was no recurring polling loop. Diagnostic failures are intentionally retained as review evidence; accepted test sources and golden files were not changed to hide them.

### Diagnostic scenarios and actual outcomes

The review-only probe source/runner/log remain disposable build-tree artifacts; production and committed tests are unchanged. Reproduction semantics are provided here, and the exact diagnostic source is retained in the appendix, so the evidence remains reproducible independently of those temporary files.

| Diagnostic name | Required invariant | Observed failure | Finding |
|---|---|---|---|
| CallBarrierStopsOldDefinition | Callee overwrite blocks old caller RCX origin. | Old origin remains among two alternatives. | R10 |
| GuardUsesReachingComparison | Second flag definition supplies branch predicate. | Returns first RDX==1 predicate instead of RCX==2. | R03 |
| EveryPhiHasIncomingValues | Cycle placeholders are sealed. | V6 and V9 have zero inputs. | R04 |
| ForwardSliceCrossesPhi | Arm definition reaches join consumer. | O5 absent, incomplete=false. | R05 |
| DerivedInputIsNotOriginalRegisterInput | RCX overwrite prevents original entry consumption. | May returned instead of ProvenNo. | R08 |
| ReadModifyWriteMustConsumeInput | Single ADD consumes incoming RCX on every path. | May returned instead of Must. | R08 |
| DynamicMemoryAddressIsNotStorageOffset | Unknown pointer does not equal its register offset. | Constant memory 42 returned complete. | R02 |
| BackwardSliceIncludesMemoryContent | LOAD content reaches preceding exact STORE. | STORE absent, incomplete=false. | R05 |
| ForwardSliceCrossesArgumentBoundary | Caller definition reaches real callee input consumer. | No callee node, incomplete=false. | R05 |
| BodyMutationInvalidatesCallTargetOverlay | Rebuilt call cannot use old preserving target set. | Old overlay produces complete preservation. | R01 |
| ObjectBindingUsesSsaIdentity | Reassigned RCX is a different object value. | same_object_proven=true. | R07 |
| StackArgumentResolvesRawMemoryStore | SP-relative STORE supplies mapped fifth argument. | STORE value missed, incomplete=false. | R09 |
| IntraInstructionPcodeBranchesAreModeled | Relative branch diamond creates real alternatives. | One block/no PHI and spurious tail call. | R06 |
| ImplicitTransitStatesKeepStorageIdentity | RCX and RDX remain distinct through B. | A/O1 lost, incomplete=false. | R05 |
| NarrowInputQueryRecognizesWiderRead | Wide incoming read consumes contained narrow bits. | ProvenNo returned. | R08 |
| CallOutputHonorsCalleeMemoryWrites | Known STORE invalidates old caller memory. | Old constant 42 returned complete instead of 43/Unknown. | R02 |
| CallerTagEvidenceChecksCalleeMutation | Callee tag write invalidates current tag evidence. | Evidence retained, incomplete=false. | R07 |

### Priority 9 follow-up validation

The later [priority-9 execution report](../../../tasks/2026-10-12_17-07-29_fix_global_dfg_priority_9.md) records the complete command history, failed iterations, and resolutions. After the fixes, `build.bat global_dfg --test` passed the focused service target with all **61 tests**. Targeted filtered runs also passed the CFG fallback cases and the typed PHI, memory, call-input, and call-effect slice-edge cases. One intermediate full run caught an over-conservative classification of a fully enumerated indirect switch; the builder was corrected to retain complete explicit switch successors, and the final full run passed.

## Areas Not Validated and Residual Risks

- No full-project build, unrelated tests, formatter, clang-tidy or other static-analysis tool was run; the focused service mode covers the reviewed target graph.
- No live runtime/RPC/Grafana session was used: this service is intentionally not registered in runtime, and deterministic self-contained counterexamples established the causes directly.
- No browser/CLI Mermaid rendering or screenshot comparison was performed; source-level visual audit and byte-exact reports do not certify final renderer layout.
- No million-node benchmark, profiler session, sanitizer run, persistence round trip or real compiler-generated binary regression was available in this service.
- Concurrency validation is limited to the existing target-publication test and code inspection. Concurrent build publication order, writer starvation under long shared-lock queries, and stale snapshot consumers need dedicated tests.
- Unmodeled machine/user operations such as `CALLOTHER`, exceptional/nonreturning control effects, signed/negative stack coordinates, and uncommon architecture alias rules need explicit effect policies and regression coverage before broad binary deployment. No claim of complete opcode coverage is made.
- The toy X/Y/Z evidence uses simple same-register affine bases. Pointer copies/chases, nested context substitution, path-sensitive mutations, and negative/range discriminator grouping remain high-risk cases.

## Unresolved Design Questions

These questions are follow-up contract decisions; they do not weaken the demonstrated counterexamples or block this review:

- Which input normalization belongs to the future architecture adapter, and which forms must this service directly accept? Document raw canonical Low P-code versus synthetic stack-space normalization explicitly; current integration tests conflate them.
- Which exits define `Must`: all normal returns, all reachable terminals, nonreturning calls, exceptional exits, or infinite paths? The public contract needs an explicit policy before summaries are consumed by lifting.
- Should clients query retained immutable snapshots, or only the latest snapshot with stale-reference rejection? Choose one supported lifecycle and encode revisions in every node-bearing request/result.
- Which Markdown host and pinned Mermaid version are authoritative for report rendering? Source-level checks alone cannot guarantee readable multiline labels and dense graph layout.

## Final Conclusion

The standalone architecture and initial tooling are worth retaining. At the original reviewed commit, the implementation was a **partial analysis prototype with known correctness defects**. Follow-ups have repaired and verified all recorded priority-10 and priority-9 high findings, including the safe incomplete fallback for operation-internal control flow and typed guarded slice relationships. The priority-8 findings and acceptance gates remain open, including local input-use precision, realistic stack arguments, scale, persistence, and compiled-binary regressions. The current seven reports are useful debugging inventories; several still cannot serve as complete semantic reference examples. Continue with the remaining design phases, then expand report views from asserted typed results and add the focused visual layers proposed above.

## Diagnostic Source Appendix

The following is the exact final 17-case diagnostic source compiled during this review. It depends on the imports and fixture helpers already available in `tests/global_dfg_tests.cppm` at the reviewed commit. For reproduction, append it temporarily to that module, run `build.bat global_dfg --test --gtest_filter=GlobalDfgReviewProbe.*`, then restore the original module bytes and rebuild the normal focused suite. Do not use these expected failing diagnostics to replace accepted assertions or update golden baselines. The review did not commit changes to executable tests.

<details>
<summary>Expand exact controlled counterexamples (17 tests)</summary>

```cpp
// Review-only diagnostic assertions. These controlled machine fixtures expose semantic counterexamples without
// changing production code or accepted golden files. The runner temporarily appends them to the existing test module.

namespace recode::services::global_dfg::tests {

/// Creates a compact review fixture with optional explicit per-instruction flow overrides.
/// @param name Function identity unique to this diagnostic.
/// @param entry First one-byte instruction address.
/// @param operations Low P-code operations in address order; the last operation is a terminal RETURN.
/// @param flows Explicit branch/call flow indexed by zero-based instruction ordinal.
/// @return Portable input accepted by the normal service builder.
static GlobalDfgFunctionInput review_input(std::string name, std::uint64_t entry,
    std::vector<PcodeOp> operations, std::map<std::size_t, FlowInfo> flows = {}) {
    std::vector<Instruction> instructions;
    for (std::size_t i = 0; i < operations.size(); ++i) {
        auto flow = flows.contains(i) ? flows.at(i) : FlowInfo{};
        if (i + 1U == operations.size()) flow = return_flow();
        instructions.push_back(one_operation_instruction(name, "ram", entry + i, operations[i], flow));
    }
    return function_input(std::move(name), "ram", entry, std::move(instructions));
}

/// Checks that a resolved clobbering call prevents the old caller definition becoming an unconditional alternative.
TEST(GlobalDfgReviewProbe, CallBarrierStopsOldDefinition) {
    const auto rcx = storage("register", 8U);
    auto callee = review_input("probe_clobber", 0x7200, {
        operation(PcodeOpcode::copy, rcx, {storage("const", 200)}),
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0)})});
    auto caller = review_input("probe_caller", 0x7100, {
        operation(PcodeOpcode::copy, rcx, {storage("const", 100)}),
        operation(PcodeOpcode::call, std::nullopt, {storage("const", 0x7200)}),
        operation(PcodeOpcode::copy, storage("register", 0), {rcx}),
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0)})},
        {{1, FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"},0x7200}, std::nullopt, true, false}}});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto graph = service.build_function(caller); ASSERT_TRUE(graph);
    ASSERT_TRUE(service.update_call_targets((*graph)->call_boundaries.front().id, {callee.function.key}, false));
    const auto result = service.resolve_value_at(caller.function.key, {3U, GlobalDfgPointPosition::before}, {rcx, false, {}});
    ASSERT_TRUE(result);
    EXPECT_FALSE(std::ranges::any_of(result->alternatives, [&](const auto& a) {
        return a.value.value_id == (*graph)->operations.front().output && a.value.kind == GlobalDfgValueKind::operation_output;
    })) << "The pre-call definition must be blocked; alternatives=" << result->alternatives.size();
}

/// Checks that reused flag storage resolves to its latest reaching comparison rather than the first function match.
TEST(GlobalDfgReviewProbe, GuardUsesReachingComparison) {
    const auto flag = storage("unique", 0x90, 1);
    auto input = review_input("probe_guard", 0x7300, {
        operation(PcodeOpcode::int_equal, flag, {storage("register",16), storage("const",1)}),
        operation(PcodeOpcode::int_equal, flag, {storage("register",8), storage("const",2)}),
        operation(PcodeOpcode::cbranch, std::nullopt, {storage("const",0x7304), flag}),
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const",0)}),
        operation(PcodeOpcode::copy, storage("register",0), {storage("register",8)}),
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const",0)})},
        {{2,conditional_flow("ram",0x7304)}, {3,return_flow()}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto guard = service.get_local_guard(input.function.key,5); ASSERT_TRUE(guard);
    EXPECT_NE(guard->expression.find("register:8:8 == const:2:8"), std::string::npos) << guard->expression;
}

/// Checks that cycle-breaking PHI placeholders are sealed even when recursion starts in a one-predecessor block.
TEST(GlobalDfgReviewProbe, EveryPhiHasIncomingValues) {
    auto input = review_input("probe_phi",0x7400,{
        operation(PcodeOpcode::branch,std::nullopt,{storage("const",0x7401)}),
        operation(PcodeOpcode::branch,std::nullopt,{storage("const",0x7402)}),
        operation(PcodeOpcode::copy,storage("register",0),{storage("register",8)}),
        operation(PcodeOpcode::cbranch,std::nullopt,{storage("const",0x7401),storage("register",0x90,1)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{0,branch_flow("ram",0x7401)},{1,branch_flow("ram",0x7402)},{3,conditional_flow("ram",0x7401)}});
    GlobalDataFlowService service; const auto graph=service.build_function(input); ASSERT_TRUE(graph);
    for(const auto& value:(*graph)->values) if(value.kind==GlobalDfgValueKind::phi)
        EXPECT_FALSE(value.inputs.empty()) << "Unsealed PHI V" << value.id;
}

/// Checks that reverse use links connect an incoming value through a PHI to the join's consumer.
TEST(GlobalDfgReviewProbe, ForwardSliceCrossesPhi) {
    const auto rcx=storage("register",8);
    auto input=review_input("probe_forward_phi",0x7500,{
        operation(PcodeOpcode::cbranch,std::nullopt,{storage("const",0x7503),storage("register",0x90,1)}),
        operation(PcodeOpcode::copy,rcx,{storage("const",1)}),
        operation(PcodeOpcode::branch,std::nullopt,{storage("const",0x7504)}),
        operation(PcodeOpcode::copy,rcx,{storage("const",2)}),
        operation(PcodeOpcode::copy,storage("register",0),{rcx}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{0,conditional_flow("ram",0x7503)},{2,branch_flow("ram",0x7504)}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto slice=service.forward_slice({input.function.key,2,true});
    EXPECT_TRUE(std::ranges::any_of(slice.nodes,[](const auto& node){return node.is_operation&&node.id==5;}))
        << "Join consumer O5 absent; incomplete=" << slice.incomplete;
}

/// Checks that a locally overwritten register is not reported as consuming its original entry bits via another input.
TEST(GlobalDfgReviewProbe, DerivedInputIsNotOriginalRegisterInput) {
    const auto rcx=storage("register",8);
    auto input=review_input("probe_local_input",0x7600,{
        operation(PcodeOpcode::copy,rcx,{storage("register",16)}),
        operation(PcodeOpcode::copy,storage("register",0),{rcx}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto result=service.local_may_read_input(input.function.key,rcx); ASSERT_TRUE(result);
    EXPECT_EQ(*result,GlobalDfgProofState::proven_no);
}

/// Checks that definite read-before-write in one ADD is classified Must rather than inventing an unread killed path.
TEST(GlobalDfgReviewProbe, ReadModifyWriteMustConsumeInput) {
    const auto rcx=storage("register",8);
    auto input=review_input("probe_rmw",0x7700,{
        operation(PcodeOpcode::int_add,rcx,{rcx,storage("const",1)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto result=service.local_may_read_input(input.function.key,rcx); ASSERT_TRUE(result);
    EXPECT_EQ(*result,GlobalDfgProofState::must);
}

/// Checks that symbolic pointer-storage offsets cannot alias constant memory addresses merely by numeric equality.
TEST(GlobalDfgReviewProbe, DynamicMemoryAddressIsNotStorageOffset) {
    const auto ptr=storage("register",8,4);
    auto input=review_input("probe_memory",0x7800,{
        operation(PcodeOpcode::store,std::nullopt,{storage("const",1),storage("const",8),storage("const",42,4)},memory_space("ram")),
        operation(PcodeOpcode::load,storage("unique",32,4),{storage("const",1),ptr},memory_space("ram")),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto result=service.resolve_value_at(input.function.key,{2,GlobalDfgPointPosition::before},
        {ptr,true,AddressSpaceId{"ram"}}); ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder) << "Unknown pointer incorrectly resolved to constant address 8";
}

/// Checks that backward value slicing traverses loaded memory contents to the exact reaching STORE.
TEST(GlobalDfgReviewProbe, BackwardSliceIncludesMemoryContent) {
    auto input=review_input("probe_memory_slice",0x7900,{
        operation(PcodeOpcode::store,std::nullopt,{storage("const",1),storage("const",0x100),storage("const",42,4)},memory_space("ram")),
        operation(PcodeOpcode::load,storage("unique",32,4),{storage("const",1),storage("const",0x100)},memory_space("ram")),
        operation(PcodeOpcode::copy,storage("register",0,4),{storage("unique",32,4)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto slice=service.backward_slice({input.function.key,3,true});
    EXPECT_TRUE(std::ranges::any_of(slice.nodes,[](const auto& node){return node.is_operation&&node.id==1;}))
        << "Reaching STORE absent; incomplete=" << slice.incomplete;
}

/// Checks that forward slicing discovers a callee's real RCX use even though raw CALL has no argument operands.
TEST(GlobalDfgReviewProbe, ForwardSliceCrossesArgumentBoundary) {
    const auto rcx=storage("register",8);
    auto callee=review_input("probe_forward_callee",0x7b00,{
        operation(PcodeOpcode::copy,storage("register",0),{rcx}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    auto caller=review_input("probe_forward_caller",0x7a00,{
        operation(PcodeOpcode::copy,rcx,{storage("const",100)}),
        operation(PcodeOpcode::call,std::nullopt,{storage("const",0x7b00)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{1,FlowInfo{FlowKind::call,Address{AddressSpaceId{"ram"},0x7b00},std::nullopt,true,false}}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(callee));
    const auto graph=service.build_function(caller); ASSERT_TRUE(graph);
    ASSERT_TRUE(service.update_call_targets((*graph)->call_boundaries.front().id,{callee.function.key},false));
    const auto slice=service.forward_slice({caller.function.key,1,true});
    EXPECT_TRUE(std::ranges::any_of(slice.nodes,[&](const auto& node){return node.function.entity==callee.function.key.entity;}))
        << "Known callee consumer absent; incomplete=" << slice.incomplete;
}

/// Checks that a body change to the target expression cannot retain an exhaustive target overlay from the old body.
TEST(GlobalDfgReviewProbe, BodyMutationInvalidatesCallTargetOverlay) {
    const auto rcx=storage("register",8);
    auto preserved=review_input("probe_preserved",0x7d00,{operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    auto clobbered=review_input("probe_changed_target",0x7e00,{
        operation(PcodeOpcode::copy,rcx,{storage("const",200)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    auto caller=review_input("probe_mutated_caller",0x7c00,{
        operation(PcodeOpcode::copy,rcx,{storage("const",100)}),
        operation(PcodeOpcode::call,std::nullopt,{storage("const",0x7d00)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{1,FlowInfo{FlowKind::call,Address{AddressSpaceId{"ram"},0x7d00},std::nullopt,true,false}}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(preserved)); ASSERT_TRUE(service.build_function(clobbered));
    const auto original=service.build_function(caller); ASSERT_TRUE(original);
    ASSERT_TRUE(service.update_call_targets((*original)->call_boundaries.front().id,{preserved.function.key},false));
    caller.body_revision=2;
    caller.instructions[1].pcode.operations.front().inputs.front()=storage("const",0x7e00);
    caller.instructions[1].flow.target=Address{AddressSpaceId{"ram"},0x7e00};
    const auto replacement=service.build_function(caller); ASSERT_TRUE(replacement);
    const auto result=service.resolve_call_output((*replacement)->call_boundaries.front().id,{rcx,false,{}}); ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder) << "New clobbering target inherited old preserving overlay";
}

/// Checks that reassigning the same base register breaks the tag-object identity even without a memory write.
TEST(GlobalDfgReviewProbe, ObjectBindingUsesSsaIdentity) {
    const auto base=storage("register",8);
    const auto tag=storage("unique",0x28,4);
    const auto flag=storage("unique",0x30,1);
    auto input=review_input("probe_object_binding",0x7f00,{
        operation(PcodeOpcode::int_add,storage("unique",0x20),{base,storage("const",4)}),
        operation(PcodeOpcode::load,tag,{storage("const",1),storage("unique",0x20)},memory_space("ram")),
        operation(PcodeOpcode::int_equal,flag,{tag,storage("const",1,4)}),
        operation(PcodeOpcode::cbranch,std::nullopt,{storage("const",0x7f05),flag}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)}),
        operation(PcodeOpcode::copy,base,{storage("register",16)}),
        operation(PcodeOpcode::int_add,storage("unique",0x38),{base,storage("const",0x30)}),
        operation(PcodeOpcode::load,storage("unique",0x40,4),{storage("const",1),storage("unique",0x38)},memory_space("ram")),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{3,conditional_flow("ram",0x7f05)},{4,return_flow()}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto result=service.analyze_discriminator({input.function.key,base,0x30,0x34});
    EXPECT_FALSE(std::ranges::any_of(result.evidence,[](const auto& evidence){return evidence.same_object_proven;}))
        << "Tag on original RCX attached to a field of reassigned RCX";
}

/// Checks real SP-relative Low P-code STOREs supply outgoing stack arguments rather than artificial stack COPYs.
TEST(GlobalDfgReviewProbe, StackArgumentResolvesRawMemoryStore) {
    const auto sp=storage("register",0x20);
    auto input=review_input("probe_stack_store",0x8100,{
        operation(PcodeOpcode::int_add,storage("unique",0x10),{sp,storage("const",0x20)}),
        operation(PcodeOpcode::store,std::nullopt,{storage("const",1),storage("unique",0x10),storage("const",0x55)},memory_space("ram")),
        operation(PcodeOpcode::call,std::nullopt,{storage("const",0x8200)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{2,FlowInfo{FlowKind::call,Address{AddressSpaceId{"ram"},0x8200},std::nullopt,true,false}}});
    GlobalDfgMachineEffectProfile profile;
    profile.id="probe-stack-profile"; profile.return_address_size=8; profile.stack_pointer=sp;
    profile.convention_is_established=true; input.effect_profile=profile;
    GlobalDataFlowService service; const auto graph=service.build_function(input); ASSERT_TRUE(graph);
    const auto result=service.resolve_call_input((*graph)->call_boundaries.front().id,{storage("stack",0x28),false,{}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(std::ranges::any_of(result->alternatives,[](const auto& a){return a.value.constant_value==0x55;}))
        << "SP-relative STORE was missed; incomplete=" << result->has_unresolved_remainder;
}

/// Checks instruction-internal relative Low P-code branches produce control-flow alternatives and a reaching PHI.
TEST(GlobalDfgReviewProbe, IntraInstructionPcodeBranchesAreModeled) {
    const auto rcx=storage("register",8);
    auto input=function_input("probe_internal_branch","ram",0x8300,{
        instruction("probe_internal_branch",Address{AddressSpaceId{"ram"},0x8300},{
            operation(PcodeOpcode::cbranch,std::nullopt,{storage("const",3),storage("register",0x90,1)}),
            operation(PcodeOpcode::copy,rcx,{storage("const",1)}),
            operation(PcodeOpcode::branch,std::nullopt,{storage("const",2)}),
            operation(PcodeOpcode::copy,rcx,{storage("const",2)}),
            operation(PcodeOpcode::copy,storage("register",0),{rcx})}),
        one_operation_instruction("probe_internal_branch","ram",0x8301,
            operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)}),return_flow())});
    GlobalDataFlowService service; const auto graph=service.build_function(input); ASSERT_TRUE(graph);
    EXPECT_TRUE(std::ranges::any_of((*graph)->values,[](const auto& v){return v.kind==GlobalDfgValueKind::phi;}))
        << "Internal branch flattened; blocks=" << (*graph)->blocks.size();
    EXPECT_TRUE((*graph)->call_boundaries.empty()) << "Internal relative BRANCH classified as tail call";
}

/// Checks distinct symbolic transit registers do not collapse into the same visited state in the intermediary.
TEST(GlobalDfgReviewProbe, ImplicitTransitStatesKeepStorageIdentity) {
    const auto rcx=storage("register",8); const auto rdx=storage("register",16);
    auto c=review_input("probe_transit_C",0x8600,{
        operation(PcodeOpcode::int_add,storage("register",0),{rcx,rdx}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    auto b=review_input("probe_transit_B",0x8500,{
        operation(PcodeOpcode::call,std::nullopt,{storage("const",0x8600)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{0,FlowInfo{FlowKind::call,Address{AddressSpaceId{"ram"},0x8600},std::nullopt,true,false}}});
    auto a=review_input("probe_transit_A",0x8400,{
        operation(PcodeOpcode::copy,rcx,{storage("const",11)}),
        operation(PcodeOpcode::copy,rdx,{storage("const",22)}),
        operation(PcodeOpcode::call,std::nullopt,{storage("const",0x8500)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{2,FlowInfo{FlowKind::call,Address{AddressSpaceId{"ram"},0x8500},std::nullopt,true,false}}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(c)); ASSERT_TRUE(service.build_function(b));
    ASSERT_TRUE(service.build_function(a)); const auto slice=service.backward_slice({c.function.key,1,true});
    for(const auto expected:{1U,2U}) EXPECT_TRUE(std::ranges::any_of(slice.nodes,[&](const auto& node){
        return node.function.entity==a.function.key.entity&&node.is_operation&&node.id==expected;
    })) << "Lost origin A/O" << expected << "; incomplete=" << slice.incomplete;
}

/// Checks register-slice input queries conservatively account for wider raw reads that consume the requested bits.
TEST(GlobalDfgReviewProbe, NarrowInputQueryRecognizesWiderRead) {
    auto input=review_input("probe_slice_input",0x8700,{
        operation(PcodeOpcode::copy,storage("register",0),{storage("register",8)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(input));
    const auto result=service.local_may_read_input(input.function.key,storage("register",8,4)); ASSERT_TRUE(result);
    EXPECT_NE(*result,GlobalDfgProofState::proven_no) << "The wider 8-byte read consumes these 4 entry bytes";
}

/// Checks a known callee STORE is treated as a memory effect rather than preservation of its caller's old bytes.
TEST(GlobalDfgReviewProbe, CallOutputHonorsCalleeMemoryWrites) {
    const auto address=storage("const",0x100,4);
    auto callee=review_input("probe_memory_callee",0x8900,{
        operation(PcodeOpcode::store,std::nullopt,{storage("const",1),storage("const",0x100),storage("const",43,4)},memory_space("ram")),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    auto caller=review_input("probe_memory_caller",0x8800,{
        operation(PcodeOpcode::store,std::nullopt,{storage("const",1),storage("const",0x100),storage("const",42,4)},memory_space("ram")),
        operation(PcodeOpcode::call,std::nullopt,{storage("const",0x8900)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{1,FlowInfo{FlowKind::call,Address{AddressSpaceId{"ram"},0x8900},std::nullopt,true,false}}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(callee));
    const auto graph=service.build_function(caller); ASSERT_TRUE(graph);
    const auto result=service.resolve_call_output((*graph)->call_boundaries.front().id,{address,true,AddressSpaceId{"ram"}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder || std::ranges::any_of(result->alternatives,[](const auto& a){return a.value.constant_value==43;}))
        << "Known STORE was ignored; old constant=" << result->alternatives.front().value.constant_value.value_or(0);
}

/// Checks caller tag evidence is not promoted to a current callee invariant after the callee changes that field.
TEST(GlobalDfgReviewProbe, CallerTagEvidenceChecksCalleeMutation) {
    const auto base=storage("register",8); const auto tag=storage("unique",0x28,4); const auto flag=storage("unique",0x30,1);
    auto callee=review_input("probe_mutating_X",0x8b00,{
        operation(PcodeOpcode::int_add,storage("unique",0x10),{base,storage("const",4)}),
        operation(PcodeOpcode::store,std::nullopt,{storage("const",1),storage("unique",0x10),storage("const",2,4)},memory_space("ram")),
        operation(PcodeOpcode::int_add,storage("unique",0x38),{base,storage("const",0x30)}),
        operation(PcodeOpcode::load,storage("unique",0x40,4),{storage("const",1),storage("unique",0x38)},memory_space("ram")),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})});
    auto caller=review_input("probe_guarded_Y",0x8a00,{
        operation(PcodeOpcode::int_add,storage("unique",0x20),{base,storage("const",4)}),
        operation(PcodeOpcode::load,tag,{storage("const",1),storage("unique",0x20)},memory_space("ram")),
        operation(PcodeOpcode::int_equal,flag,{tag,storage("const",1,4)}),
        operation(PcodeOpcode::cbranch,std::nullopt,{storage("const",0x8a05),flag}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)}),
        operation(PcodeOpcode::call,std::nullopt,{storage("const",0x8b00)}),
        operation(PcodeOpcode::return_op,std::nullopt,{storage("const",0)})},
        {{3,conditional_flow("ram",0x8a05)},{4,return_flow()},
         {5,FlowInfo{FlowKind::call,Address{AddressSpaceId{"ram"},0x8b00},std::nullopt,true,false}}});
    GlobalDataFlowService service; ASSERT_TRUE(service.build_function(callee)); ASSERT_TRUE(service.build_function(caller));
    const auto result=service.analyze_discriminator({callee.function.key,base,0x30,0x34});
    EXPECT_TRUE(result.incomplete || result.evidence.empty()) << "Current-field evidence survived the callee tag overwrite";
}

} // namespace recode::services::global_dfg::tests
```

</details>
