# Hypothesis System Backend Test Plan

**Status:** Implementation in progress. Executable coverage and remaining planned cases are tracked in the [Hypothesis Test Ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md); a passing implemented slice does not imply completion of the pending cases in this plan.

**Date:** 2026-10-03.

**Framework:** GoogleTest, C++23 modules, existing repository build wrappers.

**Primary contract:** Independently reviewed, complete Markdown golden reports with executable semantic validation and Mermaid visualizations.

**Architecture authority:** [Hypothesis System Integration Plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md). [IDEA.md](IDEA.md) explains the original motivation; where it is less precise, use the integration plan's corrected ownership, scope, memory, support and durability contracts.

## 1. Objective and acceptance standard

The suite must make wrong knowledge visible. A test must distinguish a justified conclusion, a conditional or approximate conclusion, a competing interpretation, and the absence of enough evidence. A plausible-looking structure or graph is insufficient.

The implementation agent **must implement these tests by generating readable English `.md` reports and comparing their complete canonical text with checked-in baselines, rather than writing numerous `EXPECT_*` statements for individual nodes and fields**. Each isolated semantic scenario gets its own report. Mutation scenarios contain named BEFORE, AFTER and DELTA sections. Reports are both an executable regression contract and a visual explanation of the hypothesis system.

Use the actual pattern in [decompiler integration tests](../../services/decompiler/tests/decompiler_integration_tests.cppm), [report generator](../../services/decompiler/tests/decompiler_report_generator.cppm), [report CMake registration](../../services/decompiler/tests/CMakeLists.txt), and the [direct memory example golden](../../services/decompiler/tests/reports/decompiler_examples/DirectLowPcodeLoadStoreEndToEnd.md). The existing `verify_function_report` writes the generated artifact and compares the entire string against its golden; it also uses setup assertions. Extend/reuse the relevant deterministic reporting utilities while giving hypothesis-specific sections their owning modules. Do not make portable core tests import runtime or the native decompiler merely to print a report.

Completion requires all of the following:

1. Every architecture contract in section 4 has concrete test IDs, an owner and an implementation phase.
2. The isolated examples in section 5 run production graph export and the semantic analyzers being tested, starting with explicitly seeded function hypotheses and hand-authored low p-code.
3. Every test has explicit allowed results and forbidden conclusions. Unknown evidence is tested positively as an expected result.
4. Reports show CFG, DFG, hypothesis/support provenance, SameType routes/components, conditions and selected alternatives where applicable. Empty results are shown explicitly.
5. Every lifecycle test checks current and retained historical snapshots, and replay where the action is durable.
6. Mutation/property tests demonstrate that the suite catches representative implementation mistakes; a newly generated golden alone is never proof of correctness.
7. Focused tests, report infrastructure tests, appropriate static validation and a final full test pass succeed. Deferred phase capabilities remain visibly pending rather than silently skipped.

This plan covers backend semantics, persistence, scheduling, resolution, query and RPC data contracts. Frontend rendering is outside implementation scope here; backend reports must contain enough information for later interactive visualization. Full discovery over PE binaries is a separate, small integration layer, not a prerequisite for the isolated suite.

## 2. Harness and Markdown contract

### 2.1 Isolation boundaries

Create a test-only `HypothesisScenario` adapter around the real implementation APIs when those APIs exist. This name and the helper names below are proposed harness names, not current production classes.

| Layer | Real code under test | Permitted fixture substitution |
|---|---|---|
| Portable contracts | Canonical keys/codecs, graph payload validation, typed references | Fixed byte vectors, constructed payloads, injected collision hasher |
| Local semantics | Native decompiler SSA/High CFG export, memory/condition/SameType/field/tag analyzers | Scripted low p-code provider; retained synthetic resource; manually seeded FunctionHypothesis and declared test evidence |
| Incremental semantics | Real registry, indexes, support closure, resolver, read-set validation | Controlled scheduler/clock, explicit completion/cancellation hooks |
| History/project | Real event codecs, log, SQLite projection, retained blobs and project commands | Temporary project; injectable I/O failure points; no external service |
| Backend RPC | Real dispatch/serialization and selected adapters | In-process transport or loopback fixture; seeded project |
| Discovery seam | Real adapter before lossy legacy carving | Tiny deterministic candidate proposals; one separate existing binary smoke fixture |

Mocking the function-discovery result is authorized and desirable. Mocking the DFG/CFG, SameType output, StructField output, resolver or invalidation algorithm in their own integration tests is prohibited. Manually asserted type equality is valid for **component/index/lifecycle** tests, but cannot substitute for a **SameType inference** test. Reports mark every supplied proposition as `seed`, every production conclusion as `derived`, and every assumption with its origin.

Default fixture setup:

- Retain a small synthetic resource interpretation with declared code/data spaces, byte order, pointer width and ABI interpretation. Placeholder backing bytes permit provider loading; they are not executed or decoded.
- Publish a FunctionHypothesis with explicit entry, half-open body ranges and one root activation. No broad `services/analyzers` discovery pipeline is run.
- Feed [low p-code domain operations](../../core/domain/low_pcode.cppm) through a deterministic provider, as [ScriptedPcodeProvider](../../services/decompiler/tests/decompiler_test_support.cppm) already does.
- Produce decoded CFG plus a matching High CFG/DFG export bundle. Capture raw ABI evidence before optimization. Publish exact graph hypotheses with real mandatory references and supports.
- Run only the relevant production semantic analyzers/materializers, publish their proposals through the commit lane, settle bounded work, and pin the resulting snapshot for report queries.
- Omit source prototypes and predeclared structures unless the case explicitly tests seed assumptions. Width alone does not establish signedness, pointer type, member name or a complete layout.

### 2.2 Required report sections

Each report follows the same navigable template. Omit a section only by printing `Not applicable: <reason>`; an empty graph/table says `None`.

1. **Scenario and contract:** stable case ID, English rationale, architecture clauses, expected conclusions and forbidden conclusions.
2. **Inputs:** exact low p-code by source address and sequence, fixture resource/ABI/space/width/endian settings, seeded hypotheses/supports/assumptions, rule/configuration versions and query budgets.
3. **Snapshot ledger:** named steps, logical command IDs, history heads, committed/published state and canonical snapshot/resolution identities. No wall-clock timestamps or random UUIDs in golden text.
4. **Decoded CFG and matching High CFG:** separate Mermaid diagrams; block/edge tables, true/false/unresolved/exceptional edges, exact predecessor references, reachability, decoded-to-high mapping with explicit unknown/multiple mappings.
5. **DFG:** operation and value nodes, edge-role diagrams, complete edge tables including operand ordinal, output definition, repeated operands, phi predecessor, width/space/constant, memory-effect links and ABI endpoints. Original and simplified views remain distinct.
6. **Memory observations:** effective address expression, access width/range, base value, displacement/index/residual, read/write role, memory version, alias classification, reaching effects and provenance.
7. **Conditions and occurrences:** Boolean DAG/atom table, guard precision/reasons, exact observation identity, context/call binding, phi route and feasibility. Print `unknown` and `necessary_overapproximation` explicitly.
8. **Hypotheses and support graph:** immutable ID/payload/subject/scope, mandatory owner/reference, each sufficient recipe with named premises, activation/withdrawal tags, evidence/rule/read-set, validity and why. Use explicit recipe nodes so AND versus OR is visible.
9. **SameType:** atomic relations, pointer/pointee/qualified type level, unconditional components as sorted member sets, contextual routes and accumulated guards/proofs. Component display labels are disposable. Object/value identity is separate.
10. **Recovered fields/layouts/prototypes/tags:** all alternatives, width/type precision, direct/derived and may/definite status, nominated aggregate root, constituents and completeness/read-set dependencies.
11. **Resolution and selected outputs:** chosen hypotheses AND chosen recipe IDs, requirements, preferences/assessment rationale, holes/conflicts, selected compatibility queries, generated declarations/C where relevant.
12. **Query transcript:** forward/reverse traversals, fields-for-endpoint, explain pages, tag locations, cursors, byte/item budgets and completeness from public query APIs.
13. **BEFORE / AFTER / DELTA:** for each action; added/withdrawn activations, newly applicable/stale/orphaned IDs, removed/remaining recipes, changed relation sets, component splits/merges, scheduled partitions, selected changes and retained payloads. Unchanged IDs are stated explicitly.
14. **Invariant/oracle results:** machine-computed checks, tested domains/counts, violations and independent expected comparison, not a handwritten `PASS` paragraph.

Use a shared legend: solid dependency edges are recipe premises, thick/labelled edges are mandatory references, dashed edges are semantic relations or context links; every edge also carries its textual role. Do not rely on color alone. Show origins such as `F_X -> HighCFG_X -> DFG_X -> access_X -> recipe_field -> field -> aggregate -> resolution`. Access records and recipes need not become top-level hypotheses merely because they appear in the diagram.

### 2.3 Golden integrity and deterministic rendering

Goldens live under the **owning test directory's `reports/`**, one file per case/parameter variant. Generated files live under the configured build's `test-reports/hypothesis/<owner>/<case>.md`. Use CMake compile definitions for roots, following the existing pattern; do not add environment variables just to locate reports. Never write actual output over the baseline during a normal run.

Canonicalize UTF-8, LF, trailing whitespace and repository-relative paths. Sort truly unordered candidate/support sets by canonical ID; preserve operation order, phi input ordinals, ABI pieces, event causality and repeated edges. Print exact semantic IDs/digests; readable aliases (`F_X`, `DFG_X:v3`) supplement rather than replace them. Exclude memory addresses of C++ objects, process IDs, machine paths, volatile telemetry IDs, timing and nondeterministic thread schedules. Do not strip graph identity, errors, precision or provenance to stabilize a golden.

For deterministic equality tests, compare full IDs/payload digests from independently constructed runs before rendering. For explicitly unordered scheduling traces, report normalized final semantics and causal milestones, not an invented total execution order. Failure artifacts include the generated report, a unified text diff, and the first differing semantic table/step. Keep Mermaid slices small through per-function/per-step diagrams; complete tables remain authoritative. Never truncate small semantic fixtures. Large cases report explicit truncation plus independently validated complete counts/digests.

A missing baseline, report-write failure, invariant violation, missing mandatory section or renderer exception fails the test. Allow a few `ASSERT_*` checks for fixture initialization and safe access, one aggregate invariant assertion and one complete report comparison. Do not hide exceptions in a success-shaped report. Baseline updates require inspecting the generated-versus-fixed diff and documenting the intended semantic change.

### 2.4 Reports must test semantics, not only formatting

Use a compact independent reference evaluator on small finite fixtures for support eligibility, scoped type reachability, must/may tag joins, coherent selection and mutation sequences. It must not call the corresponding production algorithm or reuse its caches. Render reference-versus-actual membership/outcomes into the report and fail once on any mismatch. Hand-reviewed exact tables are sufficient for deterministic tiny examples; randomized cases use the independent oracle.

Run a generic invariant checker over the complete real snapshot/graph, render every result, and fail on any violation even if a baseline accidentally contains the same defect. Required invariants include:

- Valid exact owners/references; recipe AND/OR sufficiency and no ungrounded proof cycles.
- One SSA definition per value; correct edge kind/ordinal; reciprocal adjacency uses the same edge identity; phi incoming edge belongs to the matching High CFG and block.
- Selection closure under chosen compatible recipes; no hard-pin resurrection; scoped support never promoted unconditionally without an explicit rule.
- Stable hypothesis IDs/payloads across selection/component changes; graph-local nodes never accepted under a different graph ID.
- Index/query result parity with a bounded brute-force reference scan, including reverse references and negative/enumeration dependencies.
- No exposed half-invalidated snapshot; no unrecoverable retained references; retired support tags cannot reactivate through retry.

Report infrastructure has its own tiny independent goldens: empty graph, repeated edge, AND/OR recipe, graph-local ID collision, unknown condition, quote/pipe/HTML-sensitive labels, invalid UTF-8 diagnostics policy, multiline error, failed renderer and multi-step delta. Test Mermaid/Markdown escaping and that changing one operand, owner, precision or activation causes the complete report comparison to fail. A report generator that omits a failed subsystem must not make its tests pass.

## 3. Low p-code fixture notation and execution rules

All listings below describe concrete provider inputs using the existing API. They are **design snippets**, not compiled code or a proposed parser. The implementation agent translates them into documented C++23 test helpers and individual test cases.

```cpp
import std;
import recode.core.low_pcode;
import recode.core.pcode_opcode;
namespace lp = recode::core::low_pcode;
using recode::core::PcodeOpcode;

// Proposed fixture aliases: every width is in bytes.
// U(offset, width) = lp::unique(offset, width)
// R(offset, width) = lp::reg(offset, width)
// C(bits, width)   = lp::constant(bits, width)
// A(address)      = lp::varnode("ram", address, 8)
// I(address, {operations...}) = a length-1 DecodedInstruction record,
// with sequence_index assigned in original operation order and explicit
// DecodedFlowInfo matching its terminator, plus function/resource ownership.
```

Default fixture registers are `RAX=R(0,8)`, `RCX/p=R(8,8)`, `RDX/q=R(0x10,8)`, `RBX=R(0x18,8)`, `RSP=R(0x20,8)`, `R8=R(0x80,8)`, `R9=R(0x88,8)`. These offsets match the existing test architecture, not an arbitrary Windows register numbering convention. Narrow aliases use the same byte offset and declared width. Extend the test architecture with actual XMM and alias storage as required. For interprocedural ABI tests explicitly supply a Windows x64 convention interpretation; do not silently treat the existing `__cdecl` test default as independently proved ABI knowledge.

Each `I` record occupies `[address,address+1)`; normal fallthrough reaches the next consecutive record. Every address reached by the engine has a supplied record. A direct `BRANCH`/`CBRANCH`/`CALL` target uses `A(address)` in code space. `C` is not an absolute branch destination: constant-space branch operands have an intra-instruction relative meaning. Raw CALL has a target operand and no output; argument/return registers and pre-optimization observations drive endpoint binding. Use `lp::operation(PcodeOpcode::call, std::nullopt, {A(target)})` and `call_ind` for missing convenience wrappers. RETURN's raw `C(0,8)` is its return-target operand; materialize the returned scalar in RAX beforehand.

LOAD/STORE use the canonical memory-space field: `lp::LOAD(dst,address,"ram")` and `lp::STORE(address,value,"ram")`. Do not insert a legacy space-selector input. Synthetic source records need no Sleigh or machine instruction bytes.

**PHI rule:** ordinary low p-code fixtures assign the same storage on different CFG paths; the real native SSA analysis creates MULTIEQUAL. Do not inject a fabricated phi into raw machine p-code to bypass SSA. To exercise rare high-only operations or corrupt metadata, use a separate graph-contract test with an explicitly marked constructed/export-mutated payload; this is not an inference integration test.

Native optimization may fold COPYs, constants or loads. Reports keep exact raw input, checked raw-to-high provenance and the actual High CFG/DFG. Specify semantic routes, widths and required observations; do not demand one surviving high node per raw operation. If information required for sound hypotheses is lost, export/capture it before optimization or report unknown. Supplying a known layout solely to force the desired answer invalidates the field-recovery test.

Fixture subjects `T_X`, `T_Y`, etc. are fixed nominated recovery subjects for pointee interpretations. A manual binding/equality is explicitly declared test evidence. A raw offset access can propose a width-known, type-unknown field candidate on a nominated subject, but cannot assert a particular C type or a complete object extent without additional evidence. Queries over conditional fields retain their exact scope.

## 4. Architecture-to-test coverage map

The following matrix covers every integration-plan section. Case prefixes map to the detailed categories in section 6; fixture IDs map to section 5. No phase may mark its contracts complete with only a general end-to-end smoke test.

| Integration-plan contract | Case families / fixture anchors | Owning layer | Earliest gate |
|---|---|---|---|
| §§1–2 verified seams, selected API assumptions and snapshots | MIG, API, LIFE; F00/F18 | Project, RPC | Phase 0 baseline, phases 3–4 cut |
| §3 immutability, five connection kinds, OR-of-AND, assessment/state axes | ID, SUP, LIFE, RES; F01/F06 | Core/runtime | Phase 2 |
| §4 stable subjects/keys, graph refs, collisions, remapping | ID, IR, EDIT; F01/F04/F18 | Core/decompiler/project | Phases 1, 5 |
| §5 compact registry, typed stores, deltas, read leases | STORE, PROP, PERF; F06/F19 | Runtime | Phase 2, measured phase 11 |
| §6 withdrawal, exact owner, retention, atomic closure | SUP, LIFE, HIST; F06/F19 | Runtime/replay | Phases 2, 5 |
| §7 logical layers and cache versus semantic knowledge | IR, TAG, HIST, STORE | All owning layers | Phases 2, 5, 8 |
| §8 candidate functions, discovery loss point and migration | CAND, MIG, API; F18 | Project/analyzer seam/RPC | Phases 3–4 |
| §9 graph bundle/opcodes/provenance/ABI/guards/phi/memory | IR, CFG-EDGE-01, CFG, MEM, ABI; F00–F04/F08/F15–F17/F20–F22 | Core/decompiler/semantics | Phases 5–6 |
| §10 context, target alternatives, recursion/tail calls | CALL, ABI, CFG; F10/F11/F14/F23–F25 | Semantics/runtime | Phase 6 |
| §11 MemoryExpr, access versus field, stable subjects, nesting | MEM, FIELD; F01–F03/F07/F08/F12/F16/F22/F26 | Semantics | Phases 5, 7 |
| §12 SameType, compatible scope/level, splitting and aggregates | TYPE, FIELD, LAYOUT; F04–F07/F09/F12/F26 | Semantics/runtime | Phase 7, variants phase 9 |
| §13 tags, directional transfer, promotion and indexes | TAG, HIST; F04/F08/F13/F14/F19 | Semantics/replay | Phase 8 |
| §14 scheduling/read sets/replacement/fixed points/context telemetry | INC, TELE, PROP; F05/F06/F19/F25 | Runtime/semantics | Phases 2, 7–8 |
| §15 hot/lazy/reverse/partition/query indexes | INDEX, API, PERF; F05/F06/F14 | Runtime/RPC | Each index's introducing phase |
| §16 events/blobs/batches/SQLite/migration/cache identity | HIST, MIG, EDIT; F06/F18/F19 | Runtime/project/replay | Phases 1, 3, 5 |
| §17 coherent recipe-aware resolution and holes | RES, LAYOUT, CAND; F09/F18 | Runtime/project | Phase 2 before read switch |
| §18 durable edits, exact parameter owner and source remap | EDIT, ABI, HIST; F09/F18/F26 | Project/RPC | Phases 3–5, 7 |
| §19 observed withdrawal, causal branch merge and payload transfer | BRANCH, HIST; F06/F09/F18 | Runtime/replay | Phase 10 |
| §20 RPC identities/pages/context/source/diagnostics | API; F05/F11/F18/F26 | Backend RPC | Phases 4–8 |
| §21 scale/limits/checkpoints/cold graphs/threading | PERF, STORE, PROP | Runtime | Phase 11; limits from first use |
| §22 staged authority/rollback/legacy compatibility | MIG, API, HIST | Project/replay | Per-kind cuts |
| §23 every hypothesis kind, retention/granularity | ID, SUP, DECL, RES; F27/F28 | Core/runtime/semantics | Corresponding kind's phase |
| §24 portable types, strong refs, owning spans | ID, STORE, IR | Core/runtime | Phases 1–2, 5 |
| §25 validation checklist | All families, report infrastructure | All owning layers | Every phase |
| §26 dangerous assumptions and deferred decisions | Counterexamples, mutation checks, phase ledger | All owning layers | Before relevant durable/API contract |
| §27 acceptance A–J | F18; F05; F11; F04; F07; F13/F14; F09; F06; INC-01; HIST-02 | Cross-layer isolated scenarios | Phase corresponding to behavior |

## 5. Isolated low p-code scenario catalogue

Each fixture is deliberately small. Every numbered variant below becomes a separate GoogleTest case and report, using its own stable name. Lifecycle and infrastructure cases reuse these inputs instead of duplicating large p-code programs.

### F00 — Minimal body, unreachable code and malformed input controls

```cpp
I(0x1000, {lp::COPY(R(0,8), C(7,8)), lp::RETURN(C(0,8))});
```

Expected: one reachable decoded block, return value 7, exact function/high-CFG/DFG ownership, no field/type equality/tag/parameter inference from a bare constant. The selected resolution and exact graph references are reportable without a prototype.

Variants: empty body rejects cleanly; body ends before the record; decode requested at a missing address; zero-length record; zero-width varnode; wrong opcode arity; unknown memory space; branch outside body; overlapping provider records; nonterminal fallthrough with no next record. Report precise errors and **no partially published graph**. An unreachable second record performing a LOAD is retained as supplied input but does not support a reachable field. A decoded unreachable block is not silently treated as an executable high block.

### F01 — Scalar field observation, address/value separation and support deduplication

```cpp
I(0x1100, {
    lp::COPY(U(0,8), R(8,8)),
    lp::INT_ADD(U(8,8), U(0,8), C(0x20,8)),
    lp::LOAD(U(0x10,4), U(8,8), "ram"),
    lp::INT_ZEXT(R(0,8), U(0x10,4)),
    lp::RETURN(C(0,8))
});
```

Nominate `T_X` for p's pointee interpretation. Expected memory observation is `(base=p, displacement=+0x20, indices=[], width=4, space=ram)`. The LOAD address and loaded scalar are different values; neither field type nor tag flows merely from the address to the contents. In the positive case, enable the production member-proposal rule for this nominated recovery interpretation: it must derive `H20(T_X,+0x20,width=4,type=unknown,guard=True/exact)` as a candidate. Omitting H20 is a failure of that case, not an acceptable unknown result. A separate no-subject/no-member-premise control expects only an access observation. The candidate must retain its uncertainty; no forced `uint32_t`, name `health`, pointer, object alias or complete size. If unsigned-use evidence is deliberately added, a separate candidate/recipe records that evidence.

Variants: run twice with unchanged inputs (same hypothesis/support IDs, no extra activation or score); add a second independent source access supporting the same **lifted stable subject/payload/scope** (one field, two recipes); use another unbound subject (two unrelated fields); return only the computed address (address-taking observation, no invented LOAD); rename the member separately (field/type IDs unchanged); withdraw one versus both supports. If optimized copies disappear, their checked provenance remains available. Re-export identical CFG/DFG contents with a different producer configuration: graph proposition IDs must remain stable while producer provenance stays represented by separate support. Change only DFG evidence/prototype assumptions: preserve the identical CFG proposition ID, change the DFG ID, and reject a forged content fingerprint. Confirm function-scoped hypothesis listing follows bounded evidence dependencies to show an unowned StructField row while keeping exact premise IDs separate from mandatory owner references.

### F02 — Canonical affine expressions, signed offsets and wraparound

```cpp
I(0x1200, {
    lp::INT_ADD(U(0,8), R(8,8), C(0x10,8)),
    lp::INT_ADD(U(8,8), U(0,8), C(0x10,8)),
    lp::INT_ADD(U(0x10,8), C(0x20,8), R(8,8)),
    lp::LOAD(U(0x18,4), U(8,8), "ram"),
    lp::STORE(U(0x10,8), U(0x18,4), "ram"),
    lp::INT_SUB(U(0x20,8), R(8,8), C(8,8)),
    lp::LOAD(U(0x28,4), U(0x20,8), "ram"),
    lp::INT_ADD(R(0,4), U(0x18,4), U(0x28,4)),
    lp::RETURN(C(0,8))
});
```

Expected: first read and write share normalized `p+0x20`, with separate access direction/width/effects and source sites. Last read is `p-8`, not an unsigned enormous field offset. No object-start adjustment or packing is invented. Variants: equivalent affine term ordering; 32-bit pointer arithmetic; sign versus zero extension of a 32-bit index; `p+0xfffffffffffffff8`; displacement addition outside signed affine representability; pointer bit-vector wraparound; nonlinear `p+(i*j)` retains a residual; address-space word size other than one. Report exact original modular arithmetic when affine normalization cannot preserve it.

### F03 — Array member versus scalar field, multiple index terms

```cpp
I(0x1300, {
    lp::INT_MULT(U(0,8), R(0x10,8), C(4,8)),
    lp::INT_ADD(U(8,8), R(8,8), U(0,8)),
    lp::INT_ADD(U(0x10,8), U(8,8), C(0x20,8)),
    lp::LOAD(R(0,4), U(0x10,8), "ram"),
    lp::RETURN(C(0,8))
});
```

Expected MemoryExpr `p+0x20+i*4`; a 4-byte element access. No unconditional scalar field at every sampled index, no known array length and no claim p/q are equal types because both appear in the address. Permitted candidates include array-member/array/pointer-arithmetic interpretations with explicit evidence and unknown extent.

Variants: displacement zero; index zero supplied as actual constant versus unknown input; scale zero/one/negative; `p+i*16+j*4+0x40` using R8 for j; same index twice (combine coefficients only under equal-width valid arithmetic); out-of-bounds unknown; vector element width 16 with stride 4; pointer-width mismatch. Report why each interpretation is proposed or withheld.

Implementation checkpoint (2026-10-09): the endpoint query already preserves `p+0x20+i*4` as exact graph-scoped affine address evidence and leaves `fixedFieldOffsetBytes` unset. The Hypothesis List inspector now shows bounded endpoint-rooted LOAD/STORE observations, labels extra affine terms as possible indexing or pointer arithmetic, and opens the exact DFG operation. It explicitly leaves array extent and element type unknown. The unresolved-address count is graph-wide because those observations cannot be tied to this endpoint, and result-budget exhaustion is exposed separately so an all-or-nothing empty page is not shown as a successful empty scan. `AbiCallEndpointFieldAccess.MatchesExactEntryValueAndKeepsAddressUncertaintyExplicit` now includes the exact scaled-index chain. Durable `ArrayHypothesis`/`ArrayFieldHypothesis` propositions, multiple-index interpretation, extent inference, branch/path qualifiers, and function-entry-only array candidates remain pending; this closes the evidence visibility and scalar-suppression slice, not the complete F03 contract.

### F04 — Diamond produces real MULTIEQUAL and route-dependent fields

```cpp
I(0x1400, {lp::INT_EQUAL(U(0,1), R(0x80,4), C(1,4)),
           lp::CBRANCH(A(0x1403), U(0,1))});
I(0x1401, {lp::COPY(R(0x18,8), R(0x10,8)), lp::BRANCH(A(0x1404))});
I(0x1402, {lp::RETURN(C(0,8))}); // Unreachable input control.
I(0x1403, {lp::COPY(R(0x18,8), R(8,8))});
I(0x1404, {lp::INT_ADD(U(8,8), R(0x18,8), C(0x20,8)),
           lp::LOAD(R(0,4), U(8,8), "ram"), lp::RETURN(C(0,8))});
```

Expected reachable routes: false `1400->1401->1404`, true `1400->1403->1404`; no route through 1402. SSA merges RBX's p/q definitions. Report the actual High CFG predecessor edge for each MULTIEQUAL input; never infer it from drawing order. The +0x20 access has origin p under `tag==1` and q under `tag!=1`. With distinct nominated pointee subjects, fields remain scoped to their origin routes; no unconditional SameType(p,q).

Variants: equal type but distinct objects proved independently (type merge permitted, alias still unknown); only p carries Ammo (conditional/may result after phi); both feasible inputs carry Ammo (definite on their covered routes); infeasible path removed by a real constant condition; swapped provider enumeration order; two identical operands with distinct predecessor edges; malformed/missing predecessor mapping in a graph-contract test; withdrawal of one origin proof without modifying immutable topology. If the native optimizer changes the diamond, report the matching exported graph and route correspondence instead of manufacturing a phi.

### F05 — Fields collected across three functions through supported SameType

```cpp
I(0x1500, {lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
           lp::LOAD(R(0,4), U(0,8), "ram"), lp::RETURN(C(0,8))}); // X
I(0x1600, {lp::INT_ADD(U(0,8), R(8,8), C(0x30,8)),
           lp::STORE(U(0,8), R(0x10,4), "ram"), lp::RETURN(C(0,8))}); // Y
I(0x1700, {lp::INT_ADD(U(0,8), R(8,8), C(0x40,8)),
           lp::LOAD(R(0,8), U(0,8), "ram"), lp::RETURN(C(0,8))}); // Z
```

Seed exact **pointee-level** equality evidence `T_X=T_Y` and `T_Y=T_Z`, with independent root proofs. These are component/aggregation tests, not inference proof. Initially `fields(X endpoint)` returns offsets +0x20/4, +0x30/4, +0x40/8 with joining relation IDs, unknown types and stable source subjects. A nominated-root aggregate cites fields, relation recipes and field/relation enumeration fingerprints. It is partial unless a separately declared completeness contract is justified; accesses do not prove the binary's complete structure.

Variants: omit both equalities (X query sees X only); one equality (X/Y only); use call/type evidence derived by F10 rather than manually seeded equality (inference integration); withdraw bridge Y=Z (components {X,Y} and {Z}); add alternate X=Z proof (no split); zero fields in one member; huge but bounded component; add new field without removing old ones; query by ABI endpoint before any Parameter/PrototypeHypothesis. Show structural padding only as rendering, never newly inferred semantic fields.

### F06 — Withdrawal cascade with independent field support

Use F05 plus an independent W function:

```cpp
I(0x1800, {lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
           lp::LOAD(R(0,4), U(0,8), "ram"), lp::RETURN(C(0,8))}); // W
```

Lift X and W accesses onto fixed abstract subject `T_ROOT` using separately supported bindings. Equal field `H20` has recipes `dX` and `dW`; neither its unconditional scope nor subject has an exact mandatory reference to X's DFG. X's DFG always has mandatory owner F_X and matching High CFG.

Execute: BEFORE; withdraw one F_X discovery activation while another exists; withdraw the last F_X activation; AFTER closure; withdraw dW's last activation; reactivate with a **new** tag; evict/reload old graph pages; reopen historical BEFORE. Expected: X's graphs become inapplicable despite an extra graph-export recipe; H20 survives via W, then becomes stale only after all sufficient recipes are lost. Exact-node tags on X become orphaned/inapplicable. Current aggregates depending on lost relation/field recipes are re-evaluated. Required owner cannot be replaced by W. Historical X graph bytes/IDs remain retained. A hard pin on F_X never restores applicability. Every step includes reverse-index closure and before/after deltas.

### F07 — Nested pointer fields versus embedded/interior member

```cpp
I(0x1900, {
    lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
    lp::LOAD(U(8,8), U(0,8), "ram"),
    lp::INT_ADD(U(0x10,8), U(8,8), C(8,8)),
    lp::LOAD(R(0,8), U(0x10,8), "ram"), lp::RETURN(C(0,8))
});
```

Expected: TypeA +0x20 has a pointer interpretation justified by pointer-width LOAD output used as an address; TypeB +0x8 is a second field candidate on the loaded pointer's pointee subject. A nested bridge references the exact first loaded value and effects. No A +0x28 flattening, no SameType(A,B) and no pointer-pointee conflation. Loaded +0x8 value stays type-unknown unless further use proves an interpretation; a handle alternative is retained when not ruled out.

Embedded variant replaces `LOAD(U(8,8),U(0,8),"ram")` with `COPY(U(8,8),U(0,8))`. Its final effective address is p+0x28; with explicit layout/binding evidence it may propose an embedded member at +0x20, not a pointer field. Variants: transparent copy of loaded pointer; pointer-width truncation; unknown aliasing write before second load; recursive A.next pointer whose pointee subject is A; two pointer levels; removing the bridge only invalidates dependent nested interpretations.

### F08 — Definite memory transfer and barriers

```cpp
I(0x1a00, {
    lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
    lp::STORE(U(0,8), R(0x10,4), "ram"),
    lp::LOAD(R(0,4), U(0,8), "ram"), lp::RETURN(C(0,8))
});
```

Tag the stored RDX value Ammo. Expected definite transfer to returned loaded value only with the must-alias, matching-range, reaching-write and no-clobber proof; show the actual effect version. Native forwarding may remove a LOAD, so the report includes original observations and the checked replacement route.

Variants insert a STORE through unbound R8 (may alias -> may/unknown); proved disjoint range (transfer survives); same address overwrite with untagged value (old tag does not reach); 2-byte overwrite inside the 4-byte region (no definite whole-value Ammo); 8-byte STORE/4-byte LOAD and opposite sizes (range-specific rule only); volatile region; atomic/unknown-effect metadata; unknown external CALL; unsupported CALLOTHER/INDIRECT; different address spaces; LOAD before STORE; diamond with tagged write on one route only. Equal offsets and SameType do not prove must-alias.

### F09 — Overlapping field candidates and additive user override

```cpp
I(0x1b00, {
    lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
    lp::INT_ADD(U(8,8), R(8,8), C(0x24,8)),
    lp::LOAD(U(0x10,4), U(0,8), "ram"),
    lp::LOAD(U(0x18,4), U(8,8), "ram"),
    lp::INT_ADD(R(0,4), U(0x10,4), U(0x18,4)), lp::RETURN(C(0,8))
});
```

Supply explicit automatic uint32 interpretation evidence to form A20/A24 and S_auto; record that evidence rather than guessing from widths. User command atomically adds U20:uint64, S_user preserving all other compatible fields, and a preference. AFTER selects S_user; A20/A24/S_auto remain supported alternatives. Header/type queries share the exact resolution. Removing the preference preserves U20; withdrawing user support is a different action. A failed/cancelled precommit override exposes none of its three records.

Variants: a single raw 8-byte read at +0x20 (does not refute two subfields); incompatible Weapon*/Vehicle* candidates without guards (no inferred C union); explicit supported union candidate (overlap allowed under declared consumer capability); impossible alignment/extent; invalid negative member location; conflicting hard pins (local hole, unrelated functions usable); alternative aggregate with another sufficient recipe; field rename independent of type/layout ID.

### F10 — Direct call binding without a source prototype

```cpp
I(0x1c00, {
    lp::COPY(R(0x18,8), R(8,8)), // Save caller p across a call.
    lp::operation(PcodeOpcode::call, std::nullopt, {A(0x1d00)}),
    lp::RETURN(C(0,8))
});
I(0x1d00, {lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
           lp::LOAD(R(0,4), U(0,8), "ram"), lp::RETURN(C(0,8))});
```

Seed function candidates, a call-target assertion and ABI/convention evidence; seed **no** ParameterHypothesis, PrototypeHypothesis, known structure or SameType. Expected raw argument endpoint/binding caller RCX -> callee entry RCX and matched return RAX -> caller call result. The positive inference variant supplies independent evidence that the bound endpoint preserves the nominated pointee interpretation without a reinterpretation/conversion. Configure the corresponding production equality rule: it **must derive** exact SameType for these two interpreted subjects under this call scope, with that binding/type-preservation premise in its recipe. No directly seeded SameType is permitted in this case. Its negative sibling supplies only ABI bit/storage binding, without type-preservation evidence: compatibility/unknown is expected and exact SameType is forbidden. Neither variant permits unconditional equality of every caller input or a general same-object conclusion from SameType. `fields(caller endpoint, call context)` in the positive variant must find +0x20 through this route before prototype inference.

Variants: missing ABI evidence; missing target; known candidate with unloaded DFG; multiple same-entry target candidates; raw RCX usage optimized away by an assumed zero-argument prototype; late derived prototype produces a new DFG version; function with unused endpoint; no-return target; two returns with different values. A prototype must not validate itself solely through a graph built from that prototype.

### F11 — Sequential caller discriminator, two contexts and mutation

```cpp
I(0x1e00, {lp::COPY(R(0x18,8), R(8,8)),
           lp::INT_ADD(U(0,8), R(0x18,8), C(4,8)),
           lp::LOAD(U(8,4), U(0,8), "ram"),
           lp::INT_EQUAL(U(0x10,1), U(8,4), C(1,4)),
           lp::CBRANCH(A(0x1e02), U(0x10,1))});
I(0x1e01, {lp::BRANCH(A(0x1e03))});
I(0x1e02, {lp::COPY(R(8,8), R(0x18,8)),
           lp::operation(PcodeOpcode::call, std::nullopt, {A(0x1f00)})});
I(0x1e03, {lp::INT_ADD(U(0x28,8), R(0x18,8), C(4,8)),
           lp::LOAD(U(0x18,4), U(0x28,8), "ram"),
           lp::INT_EQUAL(U(0x20,1), U(0x18,4), C(2,4)),
           lp::CBRANCH(A(0x1e05), U(0x20,1))});
I(0x1e04, {lp::RETURN(C(0,8))});
I(0x1e05, {lp::COPY(R(8,8), R(0x18,8)),
           lp::operation(PcodeOpcode::call, std::nullopt, {A(0x1f00)}),
           lp::RETURN(C(0,8))});
I(0x1f00, {lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
           lp::LOAD(R(0,4), U(0,8), "ram"), lp::RETURN(C(0,8))});
```

Expected C1/C2 bind the same static callee endpoint under distinct occurrences/contexts. With a supported no-write-to-discriminator effect summary, same-bound-observation guards can be related precisely. With unknown effects the two loads have different memory versions; the first Foo call may change the second test. Record entry reachability guard separately from a claim about a later callee load. Never place one global `under_condition` on Foo's static node.

Foo's common +0x20 access is observed in both contexts; this alone does not distinguish variants. Variants: Foo writes +4 before its field load; intervening external call may clobber; Foo provably writes a disjoint field; two different objects with identical tag values; caller argument rebound to another object; discriminator width/signedness changes; withdraw only C1's target/binding (C2 evidence survives). BEFORE/AFTER display exactly which inherited predicates become stale or approximate, while raw call-entry context remains explainable.

### F12 — Positive discriminated variants and negative counterexamples

```cpp
I(0x2000, {lp::INT_ADD(U(0,8), R(8,8), C(4,8)),
           lp::LOAD(R(0x18,4), U(0,8), "ram"),
           lp::INT_EQUAL(U(0x10,1), R(0x18,4), C(1,4)),
           lp::CBRANCH(A(0x2003), U(0x10,1))});
I(0x2001, {lp::INT_EQUAL(U(0x18,1), R(0x18,4), C(2,4)),
           lp::CBRANCH(A(0x2004), U(0x18,1))});
I(0x2002, {lp::COPY(R(0,8), C(0,8)), lp::RETURN(C(0,8))});
I(0x2003, {lp::INT_ADD(U(0x20,8), R(8,8), C(0x20,8)),
           lp::LOAD(R(0,8), U(0x20,8), "ram"), lp::RETURN(C(0,8))});
I(0x2004, {lp::INT_ADD(U(0x28,8), R(8,8), C(0x30,8)),
           lp::LOAD(R(0,8), U(0x28,8), "ram"), lp::RETURN(C(0,8))});
```

Expected common +4 discriminator observation and conditional +0x20 versus +0x30 fields. Both tests use the same loaded value/memory version; implemented equality logic can prove tag==1/tag==2 disjoint. A conditional TypeAggregate variant may be proposed with explicit partial coverage: other tag values still reach default. Returning an 8-byte load does not prove its pointer type.

Variants: identical offset with different independently justified pointee types; overlapping guards `tag!=0` and `tag==1` (not disjoint); two unrelated discriminators; reloaded tag after STORE; unknown/widened conditions; same common field accessed in both branches (no spurious distinction); 1/2/3 multiway dispatch; default fields; bitmask discriminator. Conditional structures are not evidence of class inheritance. Report exact supported capabilities and explicit unknown/deferred interpretation when a guard solver does not support an expression.

### F13 — Ammo through copy and quantity arithmetic; stopping rules

```cpp
I(0x2100, {lp::COPY(U(0,4), R(0x10,4)),
           lp::INT_ADD(U(8,4), U(0,4), C(10,4)),
           lp::INT_EQUAL(U(0x10,1), U(8,4), C(0,4)),
           lp::INT_AND(U(0x18,4), U(8,4), C(0xff,4)),
           lp::INT_ADD(R(0,4), U(8,4), U(0x18,4)), lp::RETURN(C(0,8))});
```

Seed Ammo on the exact incoming quantity value. Under declared versioned rules, COPY and ADD-constant retain Ammo; comparison result is Boolean, mask result is not automatically Ammo, and addition with another semantically unknown quantity is not automatically definite Ammo. Preserve width/wraparound semantics and rule assumptions. If the unused comparison is optimized away, its raw observation stays visible; do not fabricate a surviving high association.

Variants: subtraction; add two Ammo quantities under an explicit compatible-units rule; Ammo+Health (no automatic preservation); multiply scale/unit conversion; zero/sign extension and truncation; overflow policy; reverse traversal doesn't create reverse tag inference; address tagged as object versus memory contents; conflicting tags coexist with assessments rather than overwrite. Remove last seed, add independent second seed, rerun materializer and change rule version. Counts/events must not grow for equal reruns.

### F14 — Two callers share a callee but cannot share return occurrences

```cpp
I(0x2200, {lp::COPY(R(8,4), R(0x10,4)),
           lp::operation(PcodeOpcode::call, std::nullopt, {A(0x2400)}),
           lp::RETURN(C(0,8))}); // Caller A: input is tagged Ammo.
I(0x2300, {lp::COPY(R(8,4), R(0x10,4)),
           lp::operation(PcodeOpcode::call, std::nullopt, {A(0x2400)}),
           lp::RETURN(C(0,8))}); // Caller B: input is untagged.
I(0x2400, {lp::INT_ADD(R(0,4), R(8,4), C(1,4)), lp::RETURN(C(0,8))});
```

Expected Ammo enters the callee occurrence K_A and returns to A only. Callee static value can have a contextual tag in K_A; it has no global definite Ammo annotation infecting K_B. Forward/reverse explain routes match the same callsite/target activation. Variants: same caller with two callsites; alternative indirect targets; callee chooses between two arguments; nested calls beyond depth budget (explicit may/merged context); graph unloaded then reloaded; withdraw call target/ABI link; tail call F24; recursive F25. Publish a derived occurrence before a durable rename/pin refers to it, then delete hot materialization and replay.

### F15 — Loop-carried SSA, guard widening and seed withdrawal

```cpp
I(0x2500, {lp::COPY(R(0x18,4), C(0,4)), lp::BRANCH(A(0x2502))});
I(0x2501, {lp::INT_ADD(R(0x18,4), R(0x18,4), C(1,4))});
I(0x2502, {lp::INT_LESS(U(0,1), R(0x18,4), R(0x10,4)),
           lp::CBRANCH(A(0x2501), U(0,1))});
I(0x2503, {lp::COPY(R(0,4), R(0x18,4)), lp::RETURN(C(0,8))});
```

Expected backedge, loop-carried phi with entry/backedge mapping, finite bounded condition/type/tag summaries. Actual zero iterations remain feasible; no unconditional body field/tag merely because the loop body exists. Variants add a field load on the backedge, a tagged external initial quantity, second independent seed, last-seed withdrawal, nested loops, irreducible F20 and budget exhaustion. No circular support recipe or endless event-emitting fixed point. A widened True is labelled approximate, never exact unconditional proof.

### F16 — Bit slices, endian-sensitive ranges and partial writes

```cpp
I(0x2600, {lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
           lp::LOAD(U(8,4), U(0,8), "ram"),
           lp::INT_RIGHT(U(0x10,4), U(8,4), C(4,4)),
           lp::INT_AND(R(0,4), U(0x10,4), C(7,4)), lp::RETURN(C(0,8))});
```

Expected 4-byte storage unit, extraction of value bits [4,7), explicit bitfield candidate only under the configured extraction rule, uncertain signedness/name and no separate byte-sized LOAD. Run little/big endian variants and report value-bit versus physical storage-byte mapping.

Variants: sign shift, crossing byte boundary, overlapping disjoint bitfield candidates, unaligned LOAD, byte STORE into storage unit, vector 16-byte LOAD spanning candidate members, `SUBPIECE`/`PIECE` with ordered byte offsets. Lossy slices do not preserve exact type equality or whole-value Ammo. Unknown bitfield representation is visible to the resolver/header exporter.

### F17 — Equal storage spelling does not mean equal value or graph

```cpp
I(0x2700, {lp::COPY(R(0x18,8), R(8,8)),
           lp::INT_ADD(R(8,8), R(8,8), C(8,8)),
           lp::INT_ADD(U(0,8), R(0x18,8), C(0x20,8)),
           lp::INT_ADD(U(8,8), R(8,8), C(0x20,8)),
           lp::LOAD(U(0x10,4), U(0,8), "ram"),
           lp::LOAD(U(0x18,4), U(8,8), "ram"),
           lp::INT_ADD(R(0,4), U(0x10,4), U(0x18,4)), lp::RETURN(C(0,8))});
```

Expected distinct SSA generations of RCX; accesses normalize relative to original p at +0x20 and +0x28 when valid. Same register name alone is no proof of same value, same object start or pointee equality for interior pointers. Repeat in another DFG whose local node/unique offsets coincide: NodeRefs differ. Variants overlap AL/EAX/RAX aliases and concatenate pieces; exact bit ranges prevent whole-register conflation. Report the real normalized type interpretation, not a global type assigned to `register:8`.

### F18 — Two function candidates at one entry, multiple graph versions

Candidate F1 uses F01's body at 0x2800; F2 has a different body interpretation:

```cpp
I(0x2800, {lp::INT_ADD(U(0,8), R(8,8), C(0x30,8)),
           lp::LOAD(R(0,8), U(0,8), "ram"), lp::RETURN(C(0,8))});
I(0x2801, {lp::COPY(R(0,8), C(9,8)), lp::RETURN(C(0,8))});
```

Declare candidate-specific provider/resource decode interpretations and half-open body payloads: F1 [2800,2801), F2 [2800,2802). The differing interpretation must be included in identity; do not feed contradictory records through one address-keyed provider and pretend they coexist. The extra unreachable F2 record is supplied input, not guaranteed executable body evidence.

Expected function subject has F1/F2, exact owned graphs D1/D2, separate candidate artifact URIs and source maps. Explicit decompile(F2) uses F2 even when F1 is selected. Selecting F2 does not retract F1/D1; last F1 support withdrawal does. Variants: equal body with independent discovery support (dedup); overlapping ranges at different entries; shared-tail policy; same owner with two tool/prototype/config-derived graph versions; stale explicit candidate ID must fail rather than resolve by entry; body/name/assessment edits have distinct identity behavior. Close/reopen and both dependency directions preserve all candidates.

### F19 — Self-loop and externally grounded semantic fixed points

```cpp
I(0x2900, {lp::COPY(R(0x18,4), R(0x10,4)), lp::BRANCH(A(0x2901))});
I(0x2901, {lp::INT_ADD(R(0x18,4), R(0x18,4), C(1,4)),
           lp::INT_NOTEQUAL(U(0,1), R(0x80,4), C(0,4)),
           lp::CBRANCH(A(0x2901), U(0,1))});
I(0x2902, {lp::COPY(R(0,4), R(0x18,4)), lp::RETURN(C(0,8))});
```

Expected cyclic IR is valid; semantic tag materialization has a finite externally grounded summary. Withdraw the input Ammo seed: loop-derived Ammo disappears instead of supporting itself. Independent second seed keeps its covered occurrences. Separately attempt direct, two-node and staged-batch **proof** cycles: commit rejects them without publishing partial state; a supported semantic SameType cycle is legal. Changed analyzer version alone does not delete old supported graph interpretations.

### F20 — Irreducible CFG and bounded OR-of-AND conditions

```cpp
I(0x2a00, {lp::CBRANCH(A(0x2a02), R(0x80,1))});
I(0x2a01, {lp::CBRANCH(A(0x2a03), R(0x88,1))});
I(0x2a02, {lp::CBRANCH(A(0x2a01), R(0x10,1))});
I(0x2a03, {lp::INT_ADD(U(0,8), R(8,8), C(0x20,8)),
           lp::LOAD(R(0,4), U(0,8), "ram"), lp::RETURN(C(0,8))});
```

Expected two-entry cycle through 2a01/2a02, conditional routes to 2a03 and bounded fixed point. Retain conditions as Boolean formulas, never flatten into a set of mandatory atoms. Add a generated acyclic two-path `(A AND B) OR (C AND D)` sibling fixture with explicit CBRANCH records and show its exact formula. Variants exceed disjunct/DAG budgets at N-1/N/N+1, test unknown exceptional/unresolved outgoing edges, and contrast proven False with unknown reachability. All approximations report reasons and prohibit exact variant inference.

### F21 — Opcode inventory and conservative opaque operations

```cpp
I(0x2b00, {lp::COPY(U(0,4), R(0x10,4)),
           lp::INT_ZEXT(U(8,8), U(0,4)),
           lp::INT_SEXT(U(0x10,8), U(0,4)),
           lp::PIECE(U(0x18,8), R(0x80,4), U(0,4)),
           lp::SUBPIECE(R(0,4), U(0x18,8), C(4,4)), lp::RETURN(C(0,8))});
```

Expected signed/unsigned extension, ordered concatenation and high-byte extraction remain semantically distinct. Parameterize every supported PcodeOpcode with legal widths/operands, observable output or side effect, and a precise expected normalized classification. Include comparison signedness, arithmetic/overflow, shifts, float conversion, Boolean ops and constants of nonstandard widths. Each row has its own compact report or explicitly named subcase with exact input, output and edge roles.

Partial implementation: [`pcode_semantics_tests.cppm`](../../core/tests/pcode_semantics_tests.cppm) inventories all declared portable opcodes, checks comparison domains and conservative effect boundaries, and compares a complete report to [`pcode-semantics.md`](../../core/tests/reports/pcode-semantics.md). [`high_pcode_graph_tests.cppm`](../../core/tests/high_pcode_graph_tests.cppm) verifies exact raw provider storage/opcode/call-boundary round-trip, page ordering, invalid ordinal and storage rejection, old-payload decoding without the optional section, and identity changes when raw evidence changes; its complete record table is [`raw-low-pcode-evidence.md`](../../core/tests/reports/raw-low-pcode-evidence.md). The real RPC operation-page case confirms raw operations from native Translate reach the API, and the frontend validator has a malformed-storage case. This covers evidence retention only. Native low-P-Code semantic execution, operand-width/overflow variants, ABI endpoint interpretation, and analyzer transfer behavior are still pending.

High-only CAST/PTRADD/PTRSUB/MULTIEQUAL/INDIRECT metadata is tested through native-generated output or separately constructed graph-validator payloads, clearly labelled. Unknown numeric opcode, unsupported userop and CALLOTHER retain original operands and conservative effects or reject at the boundary; neither acts like COPY. Tests must not rely on an unused operation surviving optimization. Exact bytes for wide constants belong in graph-contract payloads if the current low-pcode immediate API cannot express them.

### F22 — Stack/global/other-space accesses are not receiver fields

```cpp
I(0x2c00, {lp::INT_SUB(U(0,8), R(0x20,8), C(0x20,8)),
           lp::STORE(U(0,8), R(0x10,4), "ram"),
           lp::LOAD(U(8,4), U(0,8), "ram"),
           lp::LOAD(U(0x10,4), C(0x9000,8), "ram"),
           lp::INT_ADD(R(0,4), U(8,4), U(0x10,4)), lp::RETURN(C(0,8))});
```

Expected stack-slot and absolute-global observations, not invented members of RCX's pointee type. With stack convention/global mapping evidence, source storage interpretations are derived explicitly. Alternate mapping/mode/resource creates different scope/identity. Variants data space named `data`, code `program`, register space `registers`, 32-bit pointer architecture, big endian, non-byte-addressable space and unknown stack delta. No names `ram`, `register`, x86 register names or 8-byte width are silently hardcoded by production inference.

### F23 — Indirect call target alternatives and target-set growth

```cpp
I(0x2d00, {lp::operation(PcodeOpcode::call_ind, std::nullopt, {R(0x18,8)}),
           lp::RETURN(C(0,8))});
I(0x2e00, {lp::INT_ADD(R(0,4), R(8,4), C(1,4)), lp::RETURN(C(0,8))});
I(0x2f00, {lp::INT_MULT(R(0,4), R(8,4), C(2,4)), lp::RETURN(C(0,8))});
```

Seed two independently supported target hypotheses, with explicit ABI/effect assumptions. Expected separate links/context/return alternatives; no unconditional definite transfer requiring all targets when only one preserves the meaning. Unknown remainder of target set stays conservative. Add a third target without retracting old ones: target enumeration dependency invalidates an old complete summary. Variants withdraw one target, identical target support dedup, unresolved external target, no-return versus returning target, conflicting conventions and invalid stale target candidate.

### F24 — Tail call does not invent a local normal return

```cpp
I(0x3000, {lp::BRANCH(A(0x3100))}); // Outside caller body: explicit tail-target evidence.
I(0x3100, {lp::INT_ADD(R(0,4), R(8,4), C(1,4)), lp::RETURN(C(0,8))});
```

Normal branch-outside-body validation rejects or reports unresolved flow without explicit tail interpretation. With a supported tail-call hypothesis/convention summary, expected outgoing endpoint binding and caller return summary through the callee; do not fabricate an in-body CALL/RETURN pair. If MVP lacks exact tail handling, report supported opaque/may flow and pending precision. Variants indirect tail branch, changed stack convention, no-return tail target and target withdrawal.

### F25 — Recursion, mutually recursive SCC and termination

```cpp
I(0x3200, {lp::INT_EQUAL(U(0,1), R(8,4), C(0,4)),
           lp::CBRANCH(A(0x3202), U(0,1))});
I(0x3201, {lp::INT_SUB(R(8,4), R(8,4), C(1,4)),
           lp::operation(PcodeOpcode::call, std::nullopt, {A(0x3200)}),
           lp::RETURN(C(0,8))});
I(0x3202, {lp::COPY(R(0,4), C(0,4)), lp::RETURN(C(0,8))});
```

Expected finite SCC summary/context widening; no recursive graph embedding or self-support. Quantity tag policies may relate recursive argument occurrences; the constant base return is not automatically that quantity. Variants mutual recursion using a second function, unknown external call inside SCC, changing one member's effects/target set, cancellation, no semantic-change rerun and last seed removal. Bounded implementation reports context loss explicitly rather than falsely exact matched calls at arbitrary depth.

### F26 — Type level, qualifiers, compatibility and parameter ownership

```cpp
I(0x3300, {lp::COPY(U(0,8), R(8,8)),
           lp::INT_ADD(U(8,8), U(0,8), C(8,8)),
           lp::LOAD(R(0,8), U(8,8), "ram"), lp::RETURN(C(0,8))});
```

Attach declared interpretations A*, const A*, void*, B*, and A** as alternatives to the relevant endpoints/occurrences. COPY bit identity alone is not a universal exact-type theorem; the configured inference rule must identify the intended interpretation and scope. Pointee equality A=A may coexist with unequal pointer qualifiers; A* never collapses with A, A** or subtype B solely through conversion. Interior p+8 requires its own interpretation.

Create ParameterHypothesis P1 owned by F1 and P2 owned by same-entry F2. Storage equality never makes owners interchangeable. Parameter order, split storage pieces, name/type alternatives, bundle versus separate NameHypothesis and membership assessment are reported. Removing F1 support invalidates P1/prototypes requiring it but not P2; manual support cannot rescue P1's mandatory owner. Query fields from the raw endpoint before and after naming it as P1: the underlying stable subject and field candidates remain coherent.

### F27 — Global and enum declarations retain uncertainty

```cpp
I(0x3400, {lp::LOAD(U(0,4), C(0x9000,8), "ram"),
           lp::INT_EQUAL(U(8,1), U(0,4), C(2,4)),
           lp::INT_ZEXT(R(0,4), U(8,1)), lp::RETURN(C(0,8))});
```

Seed alternative global type/name and enum/member hypotheses. Literal 2/comparison alone does not prove an enum. Explicit enum evidence yields candidates without deleting integer alternatives. Global aliases, overlapping mapped storage, independent name edits, resource withdrawal, selected declaration/header parity and replay use the common lifecycle. If represented by Name/TypeAggregate rather than dedicated kinds, validate the same contract without requiring ontology expansion.

### F28 — OO evidence must be separate from conditional layouts

```cpp
I(0x3500, {lp::LOAD(U(0,8), R(8,8), "ram"),
           lp::INT_ADD(U(8,8), U(0,8), C(0x10,8)),
           lp::LOAD(U(0x10,8), U(8,8), "ram"),
           lp::operation(PcodeOpcode::call_ind, std::nullopt, {U(0x10,8)}),
           lp::RETURN(C(0,8))});
```

Expected pointer-load/dispatch observations and uncertain targets; this pattern alone is not proof of a C++ class/vtable/inheritance. In a later OO extension, supply independent table mapping/receiver adjustment/layout evidence and derive Class/Inheritance candidates with exact supports. Variants p+8 receiver adjustment, multiple base alternatives, conflicting base offsets, cyclic inheritance rejection, support withdrawal and unsupported header representation. The required MVP negative case forbids inheritance inferred merely from F12's differing conditional field sets. Positive OO-extension cases remain registered in the phase ledger as pending until the deferred capability exists.

## 6. Required test cases by category

Stable IDs below identify contracts, not source filenames. Suggested GoogleTest names follow `Hypothesis<Type>.<DescriptiveName>`. The implementation ledger records the eventual exact GoogleTest name, fixture/variant, source, golden path, phase and status for **every row and every section-5 variant**. A row containing a parameter matrix expands into independently named cases/reports. A registered case cannot quietly disappear because a GoogleTest filter matched zero tests.

### 6.1 ID — Canonical identities, immutability and portable codecs

Owner: portable [domain tests](../../core/tests/domain_tests.cppm) and [event codec tests](../../core/tests/event_codec_tests.cppm). These cases use canonical vectors or F01/F18 payloads; they do not need native decoding.

| ID | Input/action | Expected report contract |
|---|---|---|
| ID-01 | Freeze canonical vectors for every §23 kind, SubjectRef, resource, support, condition and context | Exact canonical bytes, schema tags, 128-bit IDs and 256-bit digests; round-trip equality, no process-local slots. |
| ID-02 | Same payload, shuffled unordered evidence; different publication timestamp/run UUID | Hypothesis unchanged; equal recipe unchanged; independent evidence has another recipe; runtime metadata never changes semantic identity. |
| ID-03 | Swap phi operands or ABI storage pieces; swap SameType left/right | Ordered encodings differ where meaningful; SameType canonical unordered pair is identical; role labels remain exact. |
| ID-04 | Null/unknown/zero, signed widths, spaces, Unicode name bytes and boundary integers | Values stay distinguishable according to frozen schema; text normalization policy explicit; overflow/malformed encodings fail clearly. |
| ID-05 | Force equal truncated digest for unequal canonical payloads | Fail closed with collision diagnostic; no overwrite, random suffix, false dedup or partial batch. |
| ID-06 | Selection, score/name support or component representative changes on F05/F18 | Stable subjects and immutable body/field/graph payload IDs unchanged; new meaning-bearing candidates receive new IDs. |
| ID-07 | Change graph build/config/prototype/effect inputs and source mapping | New graph/NodeRefs when semantic export changes; exact unchanged export stable; stale node cannot resolve into the new graph. |
| ID-08 | Recursive type subject references, parameter exact-owner alternatives F26 | Finite deterministic keys; no recursive layout hashing; different owners cannot collapse despite equal storage. |
| ID-09 | Unsupported schema/minimum reader, corrupted lengths, unknown kind and trailing bytes | Documented reject/preserve policy, bounded decoder diagnostics, no current-format reinterpretation. |
| ID-10 | Restart, fresh replay, imported branch and rebuilt intern pools | Same stable IDs, scope/content references and canonical bytes; pool slot assignments may differ without semantic change. |

### 6.2 SUP — Support logic, required references and proof safety

Owner: runtime registry tests; use F06 and small explicitly seeded propositions A/B/C/H. Report recipe nodes, not a flattened parent list.

| ID | Input/action | Expected report contract |
|---|---|---|
| SUP-01 | H has `(A AND B) OR C`; withdraw A, then C, then restore A only | H survives via C, becomes stale, remains stale until B also valid; chosen valid recipe reported at every step. |
| SUP-02 | Allocate H without a visible sufficient support; activate empty-parent root | Row alone ineligible; supported only after a valid visible root activation/resource; retry not new evidence. |
| SUP-03 | DFG has two export recipes but loses exact F_X owner or High CFG | DFG inapplicable regardless of recipe count; F_W cannot substitute ownership. |
| SUP-04 | Abstract H20 has independent X/W recipes; exact-node tag refers to DFG_X | H20 survives X loss via W; exact-node tag becomes orphaned; anchor versus mandatory NodeRef is visible. |
| SUP-05 | Conditional C1 evidence offered for unconditional H; equal C1/C2 payloads | Reject insufficient scope or publish scoped claims; no accidental OR weakening through dedup; explicit coverage rule required. |
| SUP-06 | Self, two-node, existing-plus-new and multi-record staged proof cycle | Atomic rejection with cycle path; publication order does not legitimize cyclic proof; externally grounded summaries allowed. |
| SUP-07 | Semantic equality cycle and cyclic CFG with independent roots | Allowed; relation/IR cycle does not become proof cycle; deleting last semantic seed kills derived cyclic reachability. |
| SUP-08 | Withdraw same observed tag twice; retry withdrawn activation; explicit fresh activation | Idempotent withdrawal/retry; old event never revives; new causal activation can restore applicability. |
| SUP-09 | Invalid role, missing premise/required target or scope mismatch in proposal | Whole invalid batch rejected or explicitly diagnosed according to command atomicity; no orphan current child. |
| SUP-10 | Forward owners versus premises; reverse required users versus dependent recipes | Correct separate tables and public query results; relation endpoints do not automatically become causal premises. |

### 6.3 IR — Native graph bundle, metadata and provenance

Owner: decompiler semantic export tests and portable graph validation. Use F00/F01/F04/F15–F22.

| ID | Input/action | Expected report contract |
|---|---|---|
| IR-01 | F01 export and encode/decode/reload | Exact owner, matching High CFG, schema, prototype query assumptions, graph digest; operation/value and adjacency round-trip equal. |
| IR-02 | Repeated input value in ADD/PIECE or phi | Two distinct operand-use edges, exact ordinal and predecessor; no dedup by source/target pair. |
| IR-03 | Every supported opcode with legal widths and observable uses (F21) | Original opcode, normalization, input/output roles, signedness/bit range and opaque effects preserved. Partial: the portable inventory classifies known families, comparison domains, direct effects, and conservative barriers; raw provider opcode/storage evidence round-trips with an older-payload compatibility check, and a real PE RPC page exposes it before optimization. Legal-width low-P-Code execution, ABI endpoint binding, and analyzer transfer checks remain pending. |
| IR-04 | Entry/constants/unknown values, alias generations F17 | At most one definition, explicit no-definition kind, distinct SSA versions and storage bit ranges. |
| IR-05 | F04/F15 decoded CFG differs from transformed High CFG | Phi refers to matching High CFG; mappings are exact/multiple/unknown; raw block IDs never substituted. |
| IR-06 | Same address has multiple raw/high operations, merged or synthetic operations | Sequence and graph version distinguish nodes; provenance supports many-to-many/unknown origins, not invented unique address. |
| IR-07 | Serialize large/nonstandard-width constants and non-default spaces | Full bits and declared width survive; no 64-bit truncation or implicit ram/register fallback. |
| IR-08 | Simplified copy-chain view versus exact native graph | Render/query mapping to exact nodes; semantic outputs unchanged; simplifier never becomes semantic input silently. |
| IR-09 | Corrupt edge IDs/offsets/counts, phi predecessor, SSA definition or bundle fingerprint | Validator rejects with localized diagnostic; reads stay bounded, malformed graph never published. |
| IR-10 | Optimizer removes register/LOAD/COPY under seed assumptions | Retained raw ABI/effect observation or explicit unknown; no proof of absence or self-validating prototype. Partial: DFGs retain raw register input occurrences and a separate `abiCallBoundaries` page with entry-backed register byte ranges captured immediately before a raw call clobber, independent of prototype assumptions. Partial writes, call/opaque barriers, branch joins/widening, incomplete body capture, exact call-operation validation, graph paging, and export fingerprinting are checked in core; the typed call-boundary page is checked through backend RPC serialization and frontend validation. Changing only the seed prototype preserves this raw-derived evidence. Convention roles, call endpoints, High provenance binding, Low-Pcode execution and transfer rules remain pending. Provider prototype outcomes/misses and scalar/split/hidden return storage, no-return/inline/variadic and indirect-storage flags have separate round-trip, native-adapter, RPC and frontend coverage. |

### 6.4 CFG — Conditions, precision and route feasibility

Owner: condition/CFG analyzers; F04/F11/F12/F15/F20. Report typed atoms and exact observation/memory-version binding.

| ID | Input/action | Expected report contract |
|---|---|---|
| CFG-01 | Straight line, diamond and early return | Native true-output identity, branch value link, and raw Boolean-flip/fall-through flags are preserved. A pure normalizer now resolves captured edge polarity and keeps incomplete facts unknown; joins, dominator guards, and unreachable-access suppression remain pending. |
| CFG-02 | `(A AND B) OR (C AND D)` and Boolean normalization | Partial: a typed content-addressed DAG preserves two conjunction route children under OR, canonicalizes insertion order and constants, retains comparison domain/width and memory versions, validates canonical encoding, and extracts supported comparison/BOOL/COPY operations from native DFG values. Exact CBRANCH source-value summaries publish atomically as DFG-owned hypotheses, are validated against the owner's values/LOADs/widths, appear through paged ownership dependencies, and survive event replay. Four true-output/Boolean-flip combinations preserve exact positive or negative guards; incomplete edge facts remain unknown, positive widened guards remain necessary overapproximations, negative widened guards are unknown, and no captured CBRANCH is conservatively widened to True rather than mislabeled exact. Compact edge-guard records now publish with exact CFG/DFG/source references, are recomputed against the paired native edge at store registration, survive replay, and are discoverable through DFG ownership paging and candidate decompile counts. Dominance, path joins, occurrence association and full CFG fixed points remain pending. |
| CFG-03 | Compare equality/inequality, signed/unsigned ordering and typed widths | Correct atoms and supported contradiction proofs; unsupported comparisons remain unknown with reasons. |
| CFG-04 | True, False, absent unknown and widened True | Partial: true/false DAG constants, absent unknown summaries, and true necessary-overapproximation after expression budget exhaustion are distinct and validated. Using widened/unknown guards to block field-presence, disjointness, and must-flow conclusions remains pending. |
| CFG-05 | Same numeric tag compared on same versus different memory versions/objects | Disjointness only where actual binding/version proof permits; equal text/offset insufficient. |
| CFG-06 | F04 phi branch, F15 loop and F20 irreducible routes | Exact incoming-edge association, finite guards, explicit precision degradation and feasible zero-iteration path. |
| CFG-07 | Disjunct/DAG/context budget N-1/N/N+1 and cancelled computation | Partial: core expression builder passes an exact N-node construction and returns marked true widening at N+1 without an exact partial DAG; encoded bytes and node count are bounded. Disjunct/context budgets, cancellation, and conservative CFG-summary widening remain pending. |
| CFG-08 | Incomplete indirect/exceptional edge and condition cache invalidation | Unknown reachability retained; affected cache changes on graph/effect/budget input, no stale exact guard. |

### 6.5 MEM — MemoryExpr and conservative memory effects

Owner: memory analyzers/effect overlay; F02/F03/F07/F08/F16/F22.

| ID | Input/action | Expected report contract |
|---|---|---|
| MEM-01 | Equivalent affine add/term orders and repeated terms | Partial: exact graph-scoped LOAD/STORE sites expose canonical equal-width modular COPY/INT_ADD/INT_SUB/constant-INT_MULT expressions; term order and repeated terms canonicalize, while access sites remain distinct. The nonempty RPC row serializer preserves graph scope and decimal 64-bit IDs. Alias and reaching-store conclusions remain pending. |
| MEM-02 | Negative displacement, address wrap, index extension and nonlinear residual | Partial: signed modular displacement and address wrap are preserved; unsupported nonlinear or width-changing producers remain graph-local residual atoms. Scaled index extension and residual range reasoning remain pending. |
| MEM-03 | Same address read/write at 1/2/4/8/16-byte widths | Partial: native target-space selectors and same-address LOAD/STORE rows are exposed separately from ordered operands; address expressions share independently of access width. The real RPC fixture verifies exact page counts, including empty pages, while a synthetic serializer row verifies nonempty output. Missing historical selectors remain unknown, and explicit access-range, alias, memory-version, and reaching-store analysis remain pending. |
| MEM-04 | F08 must-alias STORE then LOAD | Partial: same-block exact full-range reaching STORE→LOAD is reported as must only when no later possible clobber intervenes; load-before-store is unknown. CFG joins, cross-block reaching definitions, and value/tag transfer remain pending. |
| MEM-05 | Unknown alias, known disjoint, overwrite, LOAD-before-STORE | Partial: unknown alias and opaque/call barriers weaken a prior candidate to may; distinct spaces and nonoverlapping modular intervals over a shared affine base preserve must; a same-range overwrite replaces the reaching candidate; earlier loads do not see later stores. |
| MEM-06 | Partial overlap, path-merged writes, endian bit ranges | Partial: modular byte intervals over a shared SSA base distinguish proven disjoint ranges, including wraparound, from overlapping intervals; a partial or width-mismatched overlap remains may. Byte-by-byte coverage, endian bit ranges, and path-merged must/may remain pending. |
| MEM-07 | External call, unsupported userop, INDIRECT, volatile/atomic metadata | Partial: direct CALL, CALLOTHER, INDIRECT, unrecognized future opcodes, and unlocated/opaque writes block a prior must-flow candidate. Volatile/atomic access metadata and stale discriminator integration remain pending. |
| MEM-08 | Stack/global/other-space accesses and SameType-only relation | Correct storage observation; no receiver field or must-alias inferred solely from equal type/offset. |

### 6.6 TYPE — SameType inference, reversibility and scoped traversal

Owner: SameType analyzer plus runtime component/query tests. Keep inference tests and manually seeded relation/index tests distinctly named.

Current partial coverage is recorded in [`runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md): `TYPE-03` has a canonical symmetric codec, bounded deterministic forward/reverse traversal over manually supplied active rows, and an event-backed `IHypothesisQuery` test that checks scope/context filtering, grounded support scope, withdrawal, pinned historical snapshots, and replay. Guard payloads round-trip their exact context and precision. The runtime store also tests on-demand bridge removal with and without an alternate route and verifies an unrelated component's membership is unchanged, covering part of `TYPE-10`; it does not maintain cached representatives or stage cache invalidation. `TYPE-06` enforces strict same-level equality for value, pointer, pointee, and qualified-storage labels but does not implement compatibility inference. `TYPE-07/08` preserve conjunction guards/precision and alternative routes while requiring one exact guard context. No analyzer derives SameType. `TYPE-01/02/04/05/09/11/12` and cached component lifecycle remain pending.

| ID | Input/action | Expected report contract |
|---|---|---|
| TYPE-01 | F10 real endpoint-binding inference with no seeded equality/prototype; positive type-preservation premise versus ABI-only negative control | Positive must derive exact scoped SameType and expose +0x20 through it; negative must not derive equality from bit/storage binding alone. |
| TYPE-02 | F26 COPY with no type evidence versus declared equal interpretation | Bit copy alone does not force every exact type; positive derivation names rule, interpretation, evidence and scope. |
| TYPE-03 | F05 A=B, B=C; reverse query and shuffled relation insertion | Symmetric relation identity, conditional transitivity under compatible scope/level; member sets independent of insertion order. |
| TYPE-04 | Different objects of same proved type | Component shares fields/types; no same-address/value/alias conclusion; memory effects stay separate. |
| TYPE-05 | Same numeric value, equal offsets, matching register names | No automatic type/object merge; stable subject/SSA/graph scope distinguish cases. |
| TYPE-06 | Pointer/pointee/A**/qualifiers/subtype/void* compatibility F26 | No cross-level transitivity; weaker compatibility not exact equality; qualified interpretation policy explicit. |
| TYPE-07 | A=B under g1, B=C under g2 | A→C route has g1 AND g2; incompatible guards unreachable; unknown compatibility gives may, never unconditional component. |
| TYPE-08 | Two proofs of A→C with alternative guards | OR of proof routes with exact recipe/guard provenance; weakening only through explicit justified rule. |
| TYPE-09 | F04 distinct phi origins and F11 two callee contexts | No global p/q union or callee condition overwrite; query returns per-origin occurrence/context associations. |
| TYPE-10 | Remove bridge B=C; alternate path A=C present/absent | Split only without surviving route; affected component rebuilt; unrelated component untouched. |
| TYPE-11 | Component representative changes, compaction, reactivation | Stable subjects/field/relation IDs unchanged; disposable labels may change; restored relations reproduce membership. |
| TYPE-12 | Same-type group of N members, duplicate evidence and giant split budget | Sparse proof spanning set instead of N² relations; no score inflation; staged budget outcome with atomic view. |

### 6.7 FIELD — StructField creation, support lifting and nested bridges

Owner: field interpretation analyzers; F01–F09/F16/F22.

| ID | Input/action | Expected report contract |
|---|---|---|
| FIELD-01 | F01 nominated subject plus raw +0x20 read | Width-known/type-unknown candidate with real access recipe; unknown remains visible; numeric displacement alone proves no structure/type/name. |
| FIELD-02 | Multiple sites with equal subject/payload/scope versus unbound subjects | One field with separate sufficient recipes versus separate fields; no source-site count inflation. |
| FIELD-03 | Lift Y/W observations to fixed nominated T using alternate equality proofs | Identity anchored to T, proof routes in recipes; removing one route preserves independently supported field. |
| FIELD-04 | Equal offset/width but distinct type/bit range/scope | Separate immutable alternatives; no dedup by offset alone and no accidental unconditional field. |
| FIELD-05 | Array expressions F03 and stack/global F22 | Array/storage alternatives or unknown; no arbitrary scalar receiver field at sampled offsets. |
| FIELD-06 | F07 pointer load bridge versus address-only embedded access | Separate subjects/type levels; no pointer-indirection flattening; embedded interpretation needs declared evidence. |
| FIELD-07 | Recursive pointer, pointer-width mismatch, handle and clobbered route | Finite stable subjects, supported alternative interpretations; failed bridge does not delete raw observations. |
| FIELD-08 | F16 bitfield/vector/unaligned access | Correct storage/bit evidence, overlapping candidates; vector span does not force a single vector member. |
| FIELD-09 | F11/F12 caller/local guards and mutation | Complete supported guard/context retained; unknown memory effect forbids stale discriminated interpretation. |
| FIELD-10 | SameType split, field rename and last source support withdrawal | Field subject/payload identity stable; contextual query membership changes; exact invalid recipes disappear with correct delta. |

### 6.8 LAYOUT — Aggregates, variants and selected declaration validation

Owner: StructRecovery/variant analyzers and resolver; F05/F09/F12/F27/F28.

The typed partial-aggregate foundation is implemented and covered by `LAYOUT-00` below. The project facade has bounded partial and complete-query publishers, and `LAYOUT-03` has stale-claim/currentness lifecycle coverage for member addition, new routes, and direct field-support loss. Revision-pinned aggregate RPCs and Hypothesis List build actions are wired and focused-tested. A no-PDB native RPC fixture now preserves four-byte and eight-byte field propositions at the same offset; the production endpoint rejects ungrouped overlap in both modes, accepts a selected partial group and a full-enumeration complete group, reports partial/current status respectively, and replays both writes idempotently. The frontend exposes explicit grouping while reporting group count. Complete union freshness is now covered by project and native RPC tests. `INC-49` adds a separate stripped-PE constructor-to-constructor aggregate path, including scaled High Pcode stores and a High `CALL` with no arguments; it validates one partial layout assembled from root and SameType-routed fields. Exact field guards and contexts remain visible in partial members, but this does not infer discriminator disjointness or default routes. Producer-wide/transitive membership deltas, scheduler refresh, selected-layout materialization/capability checks, and `LAYOUT-05` through `LAYOUT-08` remain open; a partial aggregate proposal is not a completeness or selected-layout claim.

| ID | Input/action | Expected report contract |
|---|---|---|
| LAYOUT-00 | Exact same-root or exact SameType-routed unconditional field set; repeat candidate creation; withdraw one member's last support; attempt invalid-token/union/overlap/context mutations | One stable partial-structure ID and exact field-owner list; support is lost/restored with member eligibility; malformed completeness tokens and unsafe claims reject before append; proof alternatives stay outside partial identity. Cross-subject membership without a route remains invalid. |
| LAYOUT-01 | F05 three-function field collection through the project publisher | A complete pinned `struct_fields` query creates one aggregate on the fixed root; exact fields and route recipes are persisted; query fingerprint is exposed diagnostically but does not claim completeness. |
| LAYOUT-02 | Equal aggregate payload via independent relation recipes | One aggregate ID, multiple sufficient recipes from distinct exact SameType routes; repeated publication adds no events; losing one proof may retain it; no component ID or proof-sensitive fingerprint in the aggregate key. |
| LAYOUT-03 | Add a field while all previous fields remain supported; publish an unrelated SameType edge; publish a new route and field together; attempt to replay the old complete candidate; reopen the project | A disconnected edge in the same resource scope leaves unrelated complete candidates current; a new exact route to a newly eligible field stales and withdraws the affected complete claim in the same commit; the stale record cannot be reactivated against a changed fingerprint; a refreshed complete candidate gets a new ID; the old partial candidate remains eligible and replay preserves the current/stale split. |
| LAYOUT-03-support-loss | Withdraw one field support while an independent field assertion remains, then withdraw the final field assertion; withdraw the final exact SameType route for a cross-subject member; withdraw an upstream required owner that supports a field through dependent premises; reopen the project | Alternate field support preserves enumeration. Loss of final direct field, exact route, or transitive producer owner changes membership and durably withdraws each affected complete aggregate in the same commit; pinned readers keep their old view and replay preserves stale/ineligible state. |
| LAYOUT-RPC-01 | Nominate a stable type from an eligible field; request a partial/complete proposal with and without the expected revision; submit an unsupported completeness mode; query invalid currentness; request an aggregate from overlapping native fields; select a supported field subset in the Hypothesis List | RPC contracts reject malformed/stale writes, empty or duplicate subsets, subsets on complete claims, and unknown IDs. Collect-all overlap fails without revision change, while a selected supported subset publishes through real RPC and replays idempotently. Project tests prove chosen alternatives create distinct aggregate identities without withdrawing unselected field propositions; Webview tests verify exact selected IDs are sent for partial claims only. |
| LAYOUT-RPC-02 | Analyze the no-PDB native fixture function with four-byte and eight-byte reads at one offset; submit the exact partial selection and the complete enumeration without a group, then retry both with one explicit group | Both width-specific field propositions remain distinct and cite the same native DFG. Ungrouped overlap rejects without revision change in partial and complete modes. The partial request publishes its exact two-field candidate; the complete request retains all four fields, groups the +0x50 alternatives, and reports currentness as current. Exact retries are idempotent in both modes. |
| LAYOUT-04 | Conflicting widths/types, vector span and explicit union; choose a coherent field alternative or explicitly group same-offset overlap members | Conflicting fields remain separate hypotheses. An exact selected subset can produce a partial structure candidate. Overlap is admitted only when every colliding member is explicitly listed in one group and all members share a starting offset; incomplete or cross-group overlap rejects. The group becomes immutable candidate identity and the UI states that it is caller-declared, never inferred. Complete groups are checked against the full pinned enumeration, enter immutable identity and support recipes with the membership fingerprint, and become stale when a new field changes that enumeration. Selected DataTypeDescriptor rendering still requires an explicit consumer-capability path. Vector span continues to retain alternatives rather than forcing a single vector member. |
| LAYOUT-05 | Positive F12 discriminator and default route | Conditional variants with provable disjointness and partial tag coverage; common fields distinguished from variant-only evidence. |
| LAYOUT-06 | Unknown/overlapping/different-object/mutated guards | No proven discriminated union/inheritance; keep conditional/may alternatives and explanation. |
| LAYOUT-07 | Extent/alignment/negative offset/bitfield representation errors | Candidate diagnostics and coherent selected hole/alternative; no invalid DataTypeDescriptor or silently padded illegal layout. |
| LAYOUT-08 | Deterministic selected C/header, recursive references and field order | Same resolution as type query; padding only presentation; unsupported type renders explicit unknown/diagnostic rather than guessed source type. |

Implementation checkpoint (2026-10-07): `LAYOUT-00` has focused core codec/identity tests, event admission coverage, registry support/withdrawal coverage, and project pre-append/replay coverage. The current payload remains partial, exact-field-set, same-scope, unconditional, and non-overlapping; cross-subject fields require exact, unconditional pointee SameType routes in each sufficient recipe. The new `ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays` exercises one complete pinned three-subject query, independent route recipes, forged-route rejection, idempotent repeat publication, and reopen replay. `ProjectRuntimeTest.PartialAggregatePublisherCollectsAllFieldPages` verifies collection across the 256-row page boundary. These are partial `LAYOUT-01/02` implementations only. Enumeration-only freshness, stale-layout invalidation, durable deltas, aggregate RPC/UI, variants, and selected declaration remain open.

Implementation checkpoint (2026-10-07): `LAYOUT-03` has a typed complete-enumeration payload token separate from the proof-sensitive read-set fingerprint, a project currentness query, pre-append exact-membership validation, and active recipe withdrawal when field membership changes. Exact unconditional pointee SameType edges are evaluated against the aggregate root's reachable subjects, including chains staged in the same batch; a disconnected edge leaves the claim current, while an edge reaching an eligible or same-batch field stales the claim atomically. A copy-on-write preview resolves withdrawn activation tags to their recipe, detects direct field or exact route membership loss against the staged query, preserves a candidate while another support keeps the field or route eligible, and durably withdraws aggregate support when the final member or route support disappears. The staged edge traversal is bounded at 4,096 relation records; overflow conservatively retires potentially affected candidates. Focused project regressions cover unrelated-edge retention, reverse-ordered chain-plus-field invalidation, stale reactivation rejection, old partial-candidate retention, refreshed identity, direct field and route support loss, alternate assertion preservation, and replay. Transitive owner/producer replacement deltas, scheduled refresh, and broader RPC/UI lifecycle remain open; this is not completion of all layout lifecycle requirements.

Focused validation passed: `build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport` built the affected project target and passed its selected CTest entry (0.43 seconds test time, 0.61 seconds CTest time; about 50.8 seconds including the first dependency rebuild). The follow-up three-case filter covering this regression, field addition, and SameType reachability passed (0.96 seconds test time, 1.07 seconds CTest time). The final four-case filter added `ProjectRuntimeTest.CompleteAggregateWithdrawsWhenSameTypeRouteLosesSupport` and passed in 1/1 CTest entry (1.10 seconds test time, 1.26 seconds CTest time; 33.8 seconds command duration including dependency scanning and rebuild). `format.bat core` and `format.bat runtime`, `tidy.bat runtime --check`, and backend `git diff --check` passed. `tidy.bat core --check` remains limited by clang-tidy's inability to parse the MSVC `.ifc` module imports in the two changed core translation units. This checkpoint did not run the full backend/frontend suites or full-project build.

Implementation checkpoint (2026-10-07): Explicit LAYOUT-04 field alternatives are selectable through the Hypothesis List. Partial aggregate RPC accepts a bounded exact ID subset and the project revalidates every selected candidate against the same pinned field query; identity depends on the chosen exact field set, so choosing a different width yields a different immutable aggregate while all field propositions remain available. A caller may opt into grouping selected alternatives by their shared starting offsets; the UI emits one group for each offset with at least two selected fields, while selected singleton fields remain ordinary structure members. Every actual overlap must be covered by exactly one group, and an ungrouped conflict still rejects. Core and project tests verify the group codec, identity, support rule, overlap validation, and preservation of the source alternatives; RPC and Webview tests cover bounded/malformed group requests, explicit opt-in, multiple groups, and ordinary members in the same proposal. The no-PDB RPC fixture now proves partial and complete group handling: ungrouped overlap rejects without revision growth, grouped candidates publish, complete currentness is current, and both retries are idempotent. Project coverage adds a same-offset alternative, changes enumeration membership, verifies stale withdrawal and refresh with the expanded group, and preserves the earlier partial candidate. Selected-layout conversion/capabilities, vector-span consumers, and remaining LAYOUT-04 cases are still pending.

### 6.9 CALL — Interprocedural contexts, targets and lazy graphs

Owner: interprocedural graph/summary analyzers; F10/F11/F14/F23–F25.

| ID | Input/action | Expected report contract |
|---|---|---|
| CALL-01 | F10 argument/return traversal forward and backward | Exact callsite/target/endpoint mapping, matched context and independent per-function graphs; no prototype prerequisite. |
| CALL-02 | F14 callers A/B or two callsites in one caller | Tagged A cannot return into B; static callee endpoint has separate occurrences. |
| CALL-03 | F23 target alternatives, unknown remainder and target growth | Separate scoped flow; must-properties require all feasible alternatives; negative/enumeration dependency invalidates old complete summary. |
| CALL-04 | F11 inherited guard before/after known/unknown mutation | Exact object binding and effects determine predicate validity; entry-context retained separately. |
| CALL-05 | Missing/unloaded callee graph, external unresolved target | Endpoint is loadable or explicitly unresolved; no silent empty/no-effect/no-argument result. |
| CALL-06 | F24 tail and no-return interpretations | Supported tail summary or explicit conservative unresolved result; no fabricated normal-return path. |
| CALL-07 | F25 recursion/mutual recursion, depth 0/1/N and budgets | Bounded finite summary, explicit widening precision; no cross-return contamination or graph recursion blowup. |
| CALL-08 | Target/ABI/effect/owner withdrawal and graph replacement | Only affected link/summary/context invalidated; stale link cannot resolve by entry; independent links survive. |

### 6.10 ABI — Machine evidence, inferred parameters and prototype assumptions

Owner: endpoint capture/prototype inference plus portable parameter tests; F10/F14/F22/F26.

Partial capture coverage now records the exact prototype-provider outcomes queried during native decompilation, including explicit misses, ordered parameters, scalar or split return/parameter storage, no-return, inline and variadic flags, and native fixup fields. The adapter preserves every storage piece represented by `FunctionSignature` and carries inline/variadic/indirect-storage flags into the native prototype model. Independently, [`core/domain/abi_register_evidence.cppm`](../../core/domain/abi_register_evidence.cppm) recognizes only byte-addressable register spaces; the project publisher supplements PE metadata only after exact raw storage ranges resolve to named registers through the active Sleigh translator and retains raw input occurrences whose bytes may still originate at function entry. It accounts for exact raw operation/input ordinals, split ranges after partial writes, known path joins, unresolved-branch widening, call/opaque clobbers, cross-address-space target isolation, and missing body instruction capture. Bounds cap candidate instructions/CFG blocks/register ranges at 100,000, CFG edges at 2,000,000, transfer visits at 4,000,000, range-merge elements at 1,000,000, and interval scans at 16,000,000; exceeding a bound discards all partial observations. Core, real-backend RPC, and frontend tests verify typed pages and that changing only P0 does not change this raw-derived evidence. The real PE RPC case also verifies that an exact Sleigh-named register space is retained despite the PE loader not declaring processor spaces. This is partial coverage of ABI-01 and the raw-evidence/acyclic-input boundary of ABI-06 only. ABI-01 positional convention mapping and unused-register reasoning plus the full ABI-06 P0→P1→DFG1 independent proof chain remain pending. ABI-02..05 and ABI-07..08 remain pending for stack/return/hidden-return endpoints, competing conventions, prototype resolution, ownership and endpoint-backed field queries. The DFG export fingerprint changes when supplied prototype assumptions change; typed pages retain both those conditional inputs and separate raw may-evidence. `FunctionParameter.indirect` reaches native storage flags and persisted assumptions. Lower-level providers and persisted assumptions support hidden-return storage and native call-fixup identity, but project-backed core signatures still do not expose those fields.

Implementation update (2026-10-05): ABI-01 now has an initial compiler-specific positional mapping slice. The loaded x86-64 Windows Sleigh language resolves a complete profile; raw input and call-boundary evidence maps to exact overlapping argument-slot bytes, and GP/SIMD alternatives share the convention ordinal. Core round-trip/page tests, a real PE RPC test, and frontend page validation cover this contract. The real fixture exposed that the PE adapter had compared the human-readable `AMD64 / x86-64` machine label with the canonical `x86-64` token and consequently emitted `unknown:LE:default`; language selection now uses the COFF machine enum, and the RPC test verifies a complete Microsoft x64 profile reaches the published graph. This does not complete ABI-01 unused-register/endpoint reasoning or ABI-02 varargs mirror/return behavior; ABI-03..08 and the independent P0→P1→DFG1 proof chain remain pending.

Implementation update (2026-10-05): the next ABI-01 slice now tests same-instruction convention-slot-to-High-value candidates, including multiple High values over split slot bytes, repeated ordered-use identity, CALL target exclusion for call-argument rows, exact RPC/frontend schemas, codec validation against altered ordinals/storage, legacy payloads without the pass version, and all-or-nothing comparison-budget exhaustion. An empty or unmatched candidate collection is an inconclusive graph association result, never a proof that a source or call parameter is absent. This remains storage/SSA-use correlation only; caller/callee endpoint matching and F10 inference remain pending.

Implementation update (2026-10-05): ABI-HIGH-TARGET-01 adds direct and indirect call target cases. The tests require raw CALL/CALLIND to retain its kind, pair only with the same-instruction High operation kind, identify High input ordinal zero, and preserve the exact raw/High target storage intersection through validation, codec, page, RPC, and frontend. Mutations to raw operation index, target value, or bytes are rejected. Separate ambiguity, no-match, comparison and row budget, legacy-version, decimal-safe RPC ID, CandidateGet summary, real PE page-count, and malformed frontend response cases are present. Focused core tests pass; the RPC serializer and real PE integration pass with all 3 RPC-mode CTest targets; frontend tests pass 26/26 and contract build, typecheck, ESLint, and Prettier pass. Broader final validation remains pending.

| ID | Input/action | Expected report contract |
|---|---|---|
| ABI-01 | RCX/RDX/R8/R9 positional raw inputs, unused registers | Endpoint evidence before prototype; register observation alone is not a named/known parameter. |
| ABI-02 | Windows x64 mixed float/integer positions, XMM returns and varargs duplication | Exact convention candidate, position-aware mapping; no extra independent parameter from mirrored floating evidence. |
| ABI-03 | Shadow space, fifth stack argument, entry-SP-relative offsets and SP adjustment | Correct endpoint offsets under supplied convention/stack evidence; ambiguous delta stays unknown. |
| ABI-04 | Hidden return pointer, split storage/bit ranges, indirect-storage and endian joins | Ordered pieces and ownership exact; indirect storage is preserved; hidden ABI role is not mistaken for an ordinary receiver/source parameter. Endpoint binding and inference remain pending. |
| ABI-05 | Competing convention/no-return/variadic interpretations | Alternative prototype/endpoint hypotheses; incompatible assumptions produce resolver diagnostics, not blended signature. |
| ABI-06 | Seed P0 suppresses raw input; infer P1 then build DFG1 | Raw evidence preserved/unknown; P1 has independent proof, DFG1 cites P1; no P0 self-validation cycle. |
| ABI-07 | F26 exact parameter owner and name/type alternatives | P1 invalid with F1; P2 unaffected; separate NameHypothesis does not replace body; membership assessment distinct from selected preference. |
| ABI-08 | Fields query from endpoint, ParameterHypothesis and prototype view | Same underlying scoped recovery subject; no prototype prerequisite or whole-binary scan; stale owner request fails explicitly. |

### 6.11 TAG — Semantic rules, must/may, seed lifetime and promotion

Owner: tag materializer/index; F04/F08/F13–F15/F19.

| ID | Input/action | Expected report contract |
|---|---|---|
| TAG-01 | F13 COPY/ADD constant with explicit quantity rule | Definite quantity on justified routes; rule/build/width/overflow assumptions recorded. |
| TAG-02 | Comparison/mask/cast/truncation/unit conversion/mixed-tag arithmetic | Stop/weaken/change under explicit rules; no indiscriminate propagation or SameType inference. |
| TAG-03 | F04 phi with one/all/no feasible tagged origins | May versus definite under route coverage; infeasible origins excluded using real proof. |
| TAG-04 | F08 STORE/LOAD and alias/range/barrier variants | Definite only with full memory proof; tag on address/object distinct from tag on contents. |
| TAG-05 | F14 matched call/return and F23 alternative targets | Scoped occurrences; no B contamination or definite result from one possible target alone. |
| TAG-06 | F19 last seed removed, second seed survives, cyclic region | No self-sustaining derived tags; surviving external seed's covered outputs retained. |
| TAG-07 | Display-only materialization, then durable edit/pin of derived target | Display adds no path-per-event explosion; promotion retains exact hypothesis/support/blob closure before reference. |
| TAG-08 | Evict materializer, unavailable old rule and orphaned seed graph | Promoted result/history recoverable; unpromoted regeneration only with exact available inputs/rule; orphan intent preserved, no guessed remap. |
| TAG-09 | Tag search direct/derived/current/stale, partial cold partitions | Snapshot/precision/completeness and lazy explain explicit; sparse postings, repeat query/rerun no semantic-event growth. |

### 6.12 LIFE — Selection, withdrawal, exclusion, history and retention

Owner: runtime/project/replay; F06/F18/F19. These are separate operations, not interchangeable names for deletion.

| ID | Input/action | Expected report contract |
|---|---|---|
| LIFE-01 | Select F2 instead of F1 | F1/owned graphs still supported/queryable; selected aliases/caches/resolution switch atomically. |
| LIFE-02 | Publish another tool/body candidate without replacement | Old supported candidate remains; version change alone causes no support cascade. |
| LIFE-03 | Withdraw one versus last function support F06 | Exact graph required-reference closure; independently supported abstract fields survive as specified. |
| LIFE-04 | Exclude/pin/unpin unsupported versus supported candidate | Knowledge retained; pin never resurrects missing owner; explicit coherent hole if infeasible. |
| LIFE-05 | Lose required field/relation versus only one aggregate recipe | Exact membership requirement enforced; alternate valid recipe retained; new reduced aggregate has new ID. |
| LIFE-06 | Large cascade paused/cancelled at staging hook | Readers see old consistent head with catching-up status; no new parent withdrawal paired with current old descendants. |
| LIFE-07 | Reactivation new tag versus retransmit old tag | New support may restore same semantic IDs; replayed withdrawn tag does not restore. |
| LIFE-08 | Evict hot graph/index/source pages with active leases | Semantics unchanged; readers safe; retained authoritative payload untouched; reload exact IDs. |
| LIFE-09 | BEFORE historical snapshot after withdrawal/eviction/reopen | Exact old graph/NodeRefs/support/selection accessible from retained bytes, no current decompiler substitution. |
| LIFE-10 | Annotation target disappears or ambiguous remap | User intent preserved as orphaned; propagation/selection not current; explicit checked remap required. |

### 6.13 INC — Read sets, replacement publications and scheduling

Owner: real coordinator/scheduler publication seam; controlled workers and deterministic barriers, no timing sleeps. F05/F06/F19/F23/F25 provide semantic inputs.

| ID | Input/action | Expected report contract |
|---|---|---|
| INC-01 | New H40 added to known T while H20/H30 remain live | Field-partition subscription fires; old complete-layout recipe stale; new aggregate contains all fields; unrelated subjects not scheduled. |
| INC-02 | New SameType/target/body candidate affects an enumeration or inferred absence | Relevant content fingerprint changes; selection/complete summary reruns even with all old positive parents valid. |
| INC-03 | Two workers read same relevant partition; one changes it before other commits | Stale proposal rejected/retried for that work; no outdated complete result published. |
| INC-04 | Unrelated project partition changes while worker computes | Relevant read-set valid; commit accepted without global-revision retry. |
| INC-05 | Completed producer run outputs {A,B}, next outputs {A,C} | Retire only old producer/scope activation for B; C added, equal A not duplicated; user/other-producer support for B survives. |
| INC-06 | Cancel/fail/budget-incomplete replacement at several work stages | Prior completed publication set retained; read-set staleness still explicit; partial append never claims completed scope. |
| INC-07 | Producer scope changes, empty completed output, concurrent producers | Explicit scope boundaries; empty completed set legitimately retires that scope; no cross-scope/user deletion. |
| INC-08 | No-op rerun/duplicate WorkKey and feedback fixed point | Work coalesced, finite convergence, no new durable semantic events/assessments from equal inputs. |
| INC-09 | Backpressure/cancellation and dependency prerequisite failure | Bounded queue, clear outcome/remediation, no orphan jobs/half-publications; active context propagated. |
| INC-10 | Replay committed analysis outputs with analyzer spy that fails if invoked | Replay reconstructs deterministic materializations only; no fresh analysis/decompiler calls or new events. |

**Implementation checkpoint (2026-10-07):** `CoreEventTest.ProducerPublicationSetRoundTripsCanonicalOutputAndRejectsDuplicates` covers canonical encoding, content-derived idempotency, and duplicate-output rejection. `ProjectRuntimeTest.ProducerPublicationSetReplacementIsScopedAndReplayable` covers the completed `{A,B} → {A,C}` replacement, retaining the same `A` activation, retiring only this producer's `B` tag, preserving user and second-producer `B` support, isolating a second scope, accepting an empty completed set, rejecting a cross-scope derivation before append, exact no-op retransmission, and reopen replay. `ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` now removes the last root support through a producer-set replacement and verifies that alternate support preserves membership first, then the final replacement withdraws the complete-aggregate activation in the same commit and replay. These checks cover lifecycle integration at the durable event/registry boundary, not scheduler completion. INC-06 failure/cancel/budget-stage integration, stale relevant read-set retry, concurrent writers, queue/work-key behavior, and replay-with-analyzer-spy remain pending because the scheduler/coordinator has not yet adopted producer-set output contracts.

### 6.14 RES — Coherent resolution, assessment and preference semantics

Owner: runtime resolver; small reference solver exhaustive on finite fixtures, F05/F09/F18/F26.

| ID | Input/action | Expected report contract |
|---|---|---|
| RES-01 | Highest-scored candidates mutually incompatible | Coherent admissible subset, not independent max(score); required references and selected assumptions satisfied. |
| RES-02 | H has recipe using incompatible F2 and independent recipe compatible with F1 | Resolver chooses compatible sufficient recipe; H can survive through latter, cannot cite incompatible recipe silently. |
| RES-03 | Competing overlapping bodies with declared shared-tail/overlap policy | Policy-specific legal result, stable tie-break and explanation; no universal overlap ban. |
| RES-04 | Conflicting hard pins in one type/function component | Explicit local hole/conflict; unrelated components/query navigation remain usable. |
| RES-05 | Soft preference, exclusion, unscored/correlated evidence, contradictory assessments | Belief/ranking/support/preference axes separate; repeat correlated observation not probability inflation; selected not confidence=1. |
| RES-06 | Same inputs repeated; unrelated global event or component-label change | Same resolution ID/content/read-set; no event per query; own output excluded from dependency fingerprint. |
| RES-07 | Select P1 while graph assumed incompatible P0 | Old DFG remains supported alternative; selected decompile requests compatible graph/rebuild or explicit unavailable result. |
| RES-08 | Change policy/version or candidate set/required recipe | New resolution where meaning/read-set changes; selected C/header/query references consistent; partial hole explicit. |

### 6.15 STORE — Handles, compact storage, leases and concurrency safety

Owner: runtime store tests; F06 and constructed small registry. No raw use-after-free test should deliberately dereference freed memory; use validated APIs plus available memory instrumentation.

| ID | Input/action | Expected report contract |
|---|---|---|
| STORE-01 | Reuse slot after generation change, replace store epoch | Stale handle rejected; stable ID lookup still correct; no handle serialized as semantic ID. |
| STORE-02 | Compact while old SnapshotLease/ArtifactLease pins pages | Old readers see their immutable mapping; new readers new epoch; no page reuse under lease. |
| STORE-03 | Release leases, evict and reload | Physical caches reclaimed when permitted; retained payload/IDs/current eligibility unchanged. |
| STORE-04 | Writer applies staged cascade while readers pin snapshots | Each read wholly old or new; no mixed support/component/selection; deterministic barrier trace. |
| STORE-05 | Branch overlays and multiple active snapshots share one immutable H | No mutable branch/selected flags on shared row; isolated activation/applicability state. |
| STORE-06 | Append deltas/compaction and bidirectional CSR reference scan | Correct forward/reverse edges/counts through compaction; no rebuild/copy of every map for each append. |
| STORE-07 | Lease pressure/backpressure/expired page cursor | Explicit bounded resource behavior and refresh error; no unbounded pinned-history memory growth. |

### 6.16 INDEX — Complete query coverage and cache parity

Owner: runtime typed query/index tests. Parameterize every §15 index against an independent bounded scan of the same small fixture ledger.

| ID | Input/action | Expected report contract |
|---|---|---|
| INDEX-01 | Kind/subject/address/body candidates and owned children F18 | All matching alternatives, proper resource/space/owner scope; selected view remains singular independently. |
| INDEX-02 | Mandatory users, recipe premises/dependents and producer sets F06 | Both directions exact including alternate recipes and disappeared output; no flattened universal parent list. |
| INDEX-03 | NodeRef fields/tags/source-address postings F01/F14/F17 | Graph version scoped, original provenance retained; sparse empty case works without per-node allocations. |
| INDEX-04 | Scoped SameType/field query before/after split/addition | Correct sorted fields/routes/precision/read fingerprint; stale component cache detected, no prototype prerequisite. |
| INDEX-05 | Hot/cold/lazy/rebuilt index parity including SQLite rebuild | Identical semantic membership/order/cursors within same snapshot; cold missing data not disguised as complete empty result. |
| INDEX-06 | Paginate 0/1/N limit, byte cap, snapshot change and deleted target | No duplicate/omitted results; deterministic cursor validation, explicit expiry/completeness and empty-page semantics. |

### 6.17 HIST — Log, retained blobs, transactions and replay

Owner: [runtime tests](../../runtime/tests/runtime_tests.cppm), [replay tests](../../tests/replay/replay_tests.cppm), project persistence tests. Use F06/F09/F18/F19; parameterize fault boundaries in section 8.

| ID | Input/action | Expected report contract |
|---|---|---|
| HIST-01 | Same durable scenario via live apply, fresh replay, valid checkpoint+suffix, SQLite rebuild | Exact hypotheses/recipes/activation/applicability/resolution/query output and blob digests equal; no analyzer execution during replay. |
| HIST-02 | Inject crash/failure around every blob/log/SQLite/epoch/notification boundary | Before commit none of batch visible; after durable commit whole recorded outcome recoverable; no impossible partial override/selection. |
| HIST-03 | Missing/corrupt retained committed graph/resource/condition blob | Explicit integrity failure with affected stable reference; no current-tool regeneration or silently repaired meaning. |
| HIST-04 | Partial tail, corrupt complete frame/count/digest and legacy singleton records | Uncommitted tail handled by declared policy; committed corruption error; legacy bytes decoded without reinterpretation. |
| HIST-05 | Lost ACK/projection-behind; retry same versus new command ID | Same ID returns recorded action/outcome, no duplicate activation; committed history never claimed rolled back after SQLite failure. |
| HIST-06 | Cancellation before and after durable boundary | Discard precommit staging; complete/recover postcommit outcome; no cancellation hiding a durable committed batch. |
| HIST-07 | Invalid checkpoint head/schema/reducer/materializer/blob coverage | Checkpoint rejected with reason; correct replay fallback or integrity error; no skipped events. |
| HIST-08 | Historical stale graph reopened after hot/cache deletion and unavailable current tool | Exact retained payload readable; history unaffected by current runtime configuration or decompiler availability. |
| HIST-09 | Promotion of lazy tag/resolution referenced by durable user command | Required closure in same/prior committed batch; replay after materializer removal preserves the reference. |
| HIST-10 | Prepared orphan blob, active leases and retained branch/user roots | Only unreferenced prepared/cache copies collectible; MVP never physically removes retained authoritative payload. |

### 6.18 EDIT — Durable additive user operations and source remapping

Owner: [project tests](../../runtime/project/tests/project_tests.cppm) and backend source mutation/RPC tests; F09/F18/F26.

| ID | Input/action | Expected report contract |
|---|---|---|
| EDIT-01 | F09 field+compatible aggregate+preference override | Atomic new candidates/resolution; original automatic fields/support untouched; coherent generated header/type API. |
| EDIT-02 | Function/field/parameter name or type edit, then analyzer rerun/reopen | Durable user support retained; body/type unaffected where separate NameHypothesis; new meaning-bearing candidate only where appropriate. |
| EDIT-03 | Remove preference versus exclude versus withdraw user support | Different candidate/support/selected deltas, no destructive conflation. |
| EDIT-04 | Stale source node/line/snapshot; same address now another candidate | Reject or offer checked remap; never edit replacement by entry/local ID alone. |
| EDIT-05 | Remap exact/ambiguous/unmapped/optimized-away source target | Explicit mapping and retained old intent; ambiguous requires selection, no guessed current annotation. |
| EDIT-06 | Unsupported arbitrary C text edit versus valid semantic command | Overlay retained as uninterpreted text or documented reject; no binary-semantic proof invented. |
| EDIT-07 | Durable edit of lazy derived field/tag/resolution | Promotion/closure verified before event reference; crash cannot expose only preference or dangling derived target. |
| EDIT-08 | Expected relevant read-set changes versus unrelated change | Stale relevant edit rejected; unrelated revision may succeed under declared contract; command idempotency preserved. |

### 6.19 CAND — Candidate preservation and selected compatibility

Owner: candidate discovery seam/project/decompile tests; F18.

| ID | Input/action | Expected report contract |
|---|---|---|
| CAND-01 | Two same-entry/overlapping discovery proposals before legacy carving | Both candidate bodies preserved with source provenance; post-loss map wrapper cannot claim completeness. |
| CAND-02 | Equal candidate by two independent discovery producers | One immutable F, two recipes; withdrawing one leaves other valid. |
| CAND-03 | Explicit F2 decompile while F1 selected | Exact F2 provider/assumptions/artifact identity; no cache/source-map overwrite of F1. |
| CAND-04 | Switch selected F, then withdraw old owner, replay and reopen | Selection versus lifecycle separation; candidate/selected APIs agree with each snapshot. |
| CAND-05 | Stale entity mapping, missing explicit ID or wrong resource space | Explicit diagnostic, no silent address fallback; interval lookup retains all scoped alternatives. |
| CAND-06 | Multiple graph/config/prototype versions for one F | Exact version alternatives, correct compatible selected graph and source-map request; graph IDs never alias. |

### 6.20 API — Backend RPC and visualization data contracts

Owner: [backend RPC integration tests](../../runtime/rpc/tests/backend_service_integration_tests.cppm). Names in integration-plan §20 are proposed; tests bind to actual documented API when implemented and update [API.md](../../runtime/rpc/API.md).

| ID | Input/action | Expected report contract |
|---|---|---|
| API-01 | Candidate/get/owner/premise/dependent/explain queries | Stable ID/kind/subject/owner/snapshot, support/selection axes and bounded explanation; no dense handles or bare condition pool IDs. |
| API-02 | Same-entry select and candidate-specific versus friendly source URI | Distinct exact artifacts; selected alias, map and snapshot switch together; alternatives accessible. |
| API-03 | Follow call argument/return link F14 with chosen context | Exact callee graph/node/context, matched return; unresolved/loadable endpoint explicit. |
| API-04 | Fields-for-raw-endpoint and tag locations before prototype | Actual sorted fields/routes/guards, direct/derived/precision/completeness; no prerequisite error solely for absent prototype. |
| API-05 | Graph/explain byte/item/depth limit, cold partition and empty result | Explicit partial/completeness/cursor; real encoded byte cap; no full-project graph response or silent truncation. |
| API-06 | Stale/expired/foreign snapshot/cursor, graph-local node collision F17 | Typed clear error/refresh guidance; never combine epochs or substitute graph by address. |
| API-07 | Committed-projection-behind, idempotent retry and conflict hole | Correct commit/publication state/resolution/diagnostics; client can distinguish recorded action from uncommitted failure. |
| API-08 | Existing selected query/source/type/header payloads across authority cut | Backward-compatible selected semantics or deliberate documented version change; exact candidate/resolution metadata available. |

### 6.21 MIG — Deterministic migration and one write authority

Owner: project/replay tests. Use tiny legacy event sequences plus F18; no broad analyzer run needed except an explicit seam smoke test.

| ID | Input/action | Expected report contract |
|---|---|---|
| MIG-01 | Legacy F revision 1 -> revision 2 -> rename -> type edit | Import one current interpretation per live entity at cut; previous revisions historical, not all simultaneous alternatives. |
| MIG-02 | Repeat import, permute source event order, and interrupt/resume | Deterministic migration event trace, manifest/IDs/mapping, and atomic authority exposure; no duplicate candidates or half-migrated kind. The forward/reverse current-state permutation is covered by `CurrentImportTraceIsStableAcrossSourceEventOrder`; import interruption within a commit batch remains pending. Explicit body selection now records its authority cut atomically, covered by MIG-03. |
| MIG-03 | Kind in shadow, then switched, while other kind remains legacy | Explicit per-kind authority; shadow data removable before cut; selected tables downstream after cut. Partial coverage: selecting a supported body durably switches only `function_body`; `function_at`, `function_containing`, and `functions` resolve a unique supported candidate even with no legacy function row, while an unpinned alternative set returns a compatibility hole. `function_name`, `function_prototype`, and `data_type` remain legacy, and shadow retirement is pending. |
| MIG-04 | Every legacy command/analyzer/RPC writer after cut | Translates into one hypothesis commit lane; forbidden independent canonical overwrite detected by spy/authority guard. Partial translation: `CreateFunction`, selection, rename, and signature assignment use body-free `FunctionMetadataStateChanged` plus candidate/preference events after the body cut; history-audited command coverage checks preservation, replay, and rejection without revision/event append when exact instruction bytes are missing. A real PE integration case now explicitly cuts body authority, reruns the production analyzer, and audits its event-log interval for stable candidate support/body, both run markers, body-free metadata, and no whole-body `FunctionStateChanged`. Primary-loader after-cut runtime behavior, all external RPC writers, other semantic writers, and shadow retirement remain pending. |
| MIG-05 | Existing live process-local edit versus an already lost historic edit | Translate identifiable live edit once; record inability to recover previously lost data without inventing it. |
| MIG-06 | Old reader opens new schema; supported rollback adapter | Fail clearly if incapable, never write mixed history; rollback preserves new durable bytes and user knowledge. |
| MIG-07 | Original selected/decompiler integration fixtures in shadow/cut modes | Baseline compatibility maintained or exact intentional changes reviewed; no blanket golden regeneration. |
| MIG-08 | Complete body/name-only v1 manifest with a current legacy signature and current referenced type descriptors; reopen without a new source event | Upgrade the reducer once, import the current reachable descriptor/prototype closure, retain existing body/name IDs and support, and keep repeated reopen event-stable. |
| MIG-09 | Complete v2 body/name/prototype manifest followed by a current type edit and a TypeRemoved event | Upgrade to type-aware closure, withdraw only superseded migration-owned type/prototype activations, refresh on both type-state changes and removals, retain explicit unresolved references, and keep repeated reopen event-stable. |
| MIG-10 | Recursive current structure/pointer type graph with a cycle, missing nested descriptor, later repair, and signature no longer reaching old nodes | Import each reachable descriptor once, record nested unresolved IDs explicitly, terminate on cycles, and withdraw only prior migration-owned support for types no longer reachable while preserving independent support. |

### 6.22 BRANCH — Causal histories, observed withdrawal and merge

Owner: runtime/replay, phase 10; F06/F09/F18. File-system worktree creation is not a branch-semantics test. Use in-process causal heads and explicit payload exchange.

| ID | Input/action | Expected report contract |
|---|---|---|
| BRANCH-01 | A withdraws inherited tag t1; B merely retains t1 | Merge t1 inactive; retained inherited support is not a fresh activation. |
| BRANCH-02 | A withdraws t1; B independently adds t2 | One H, t1 inactive/t2 active, applicability via t2; a branch not seeing withdrawal unchanged. |
| BRANCH-03 | Concurrent equal H/recipe actions; import same EventId twice | Semantic dedup, independent evidence preserved, event import idempotent; correlation groups retained. |
| BRANCH-04 | Competing concurrent hard pins/name/layouts | Both intents/candidates retained; explicit component conflict; no timestamp/append-order winner. |
| BRANCH-05 | Later action supersedes named observed conflicting preferences | Conflict resolved causally, losing candidates still queryable; unobserved concurrent intent not silently removed. |
| BRANCH-06 | Concurrent completed producer outputs/withdrawals | Only observed activations retired; merge does not delete unseen branch outputs; subsequent merged-scope replacement explicit. |
| BRANCH-07 | Valid topological replay order permutations and multi-parent merge | Equal scoped support/resolution/conflicts independent of unrelated append order, clocks and node scheduling. |
| BRANCH-08 | Missing transferred blob/incompatible resource-key namespace/revert | Transfer/verify closure before merge commit or reject; explicit namespace mapping; revert adds operations, no history edits. |

### 6.23 DECL — Remaining recovered declarations and common lifecycle

Owner: portable declaration contracts/semantic adapters; F27/F28.

| ID | Input/action | Expected report contract |
|---|---|---|
| DECL-01 | Global/name/type alternatives, overlapping mappings and enum evidence F27 | Common ID/support/assessment/selection/replay machinery; ordinary literal alone no enum proof. |
| DECL-02 | Variant field sets and pointer dispatch F12/F28 without OO evidence | No inheritance/class proof solely from branch layouts or indirect-load pattern. |
| DECL-03 | Later Class/Inheritance positive evidence, conflicts and withdrawal F28 | Exact subjects/base offsets/evidence; coherent partial selection, no cyclic/unsupported layout rendering; pending until extension exists. |
| DECL-04 | Every §23 kind subjected to common ID/support/required-ref/edit/retention matrix | No independent semantic island or special-case deletion bypass; deterministic local IR/pools not millions of heavyweight hypotheses. |

### 6.24 TELE — Structured telemetry and context propagation

Owner: runtime/semantic integration tests using a recording exporter instead of a real Collector. Follow [telemetry API](../../runtime/telemetry.cppm) and [observability contract](../../docs/OBSERVABILITY.md).

| ID | Input/action | Expected report contract |
|---|---|---|
| TELE-01 | Export/analyze/publish/resolve/query meaningful boundaries | Required spans and bounded producer/kind/stage/count/result attributes; report semantic span topology, excluding generated trace IDs/timing. |
| TELE-02 | Queued work, retries, RPC and cancellation | Active trace/operation context propagated; correct parent/link relationships and failure categories. |
| TELE-03 | Malformed input, support cascade, blob corruption/projection-behind | Sanitized structured diagnostics and outcome; failed RPC trace/operation correlations available without payload logging. |
| TELE-04 | 100K-node work or large cascade | Aggregate/stage telemetry, no per-item hot-loop span/log explosion; no raw binary, payload, tokens, user text secrets or indexed high-cardinality labels. |

### 6.25 PROP — Deterministic property, model and metamorphic tests

Owner: existing owning GoogleTest targets. Use fixed recorded seeds and finite generated inputs; no new external property-test dependency is required. A failure shrinks to a small reproducible fixture/report and records the generator/schema seed, not just `random test failed`.

| ID | Generated action | Independent expected relation |
|---|---|---|
| PROP-01 | Small acyclic support recipes with random activate/withdraw/new-tag actions | Reference least supported closure equals production at every step, including required refs and scope. |
| PROP-02 | Scoped equality graphs; add/remove bridges and alternate proofs | BFS reference routes/member sets with guard conjunction/alternative OR equal actual; context-insensitive cache excludes conditional relations. |
| PROP-03 | Small legal CFG/register programs with diamonds/loops | All finite bounded concrete paths versus must/may summaries; approximations sound, phi edge mapping exact. |
| PROP-04 | Affine expression reassociation/copy insertion and legal term permutations | Equal expressions/recovery outputs when transformation preserves widths/modular semantics; sign/truncation counterexamples remain different. |
| PROP-05 | Live/fresh/suffix/rebuild and valid branch replay permutations | Same semantic report projection, IDs/support/selected choices; event causality not erased by sorting. |
| PROP-06 | Small incompatible candidate sets with explicit policy | Brute-force admissible-set oracle checks closure/constraints/holes; MVP need not maximize global objective unless policy promises it. |
| PROP-07 | Evict/reload/compact/change worker order without semantic input change | Results identical, handles obey lifetime, no duplicate durable output; added independent support preserves eligibility. |
| PROP-08 | Rename display labels or use another graph with same local IDs | Semantic outputs invariant to display name but scoped to exact graph; changing owner/guard/width changes relevant identity/result. |

### 6.26 PERF — Scale, operational limits and measured process costs

Owner: opt-in GoogleTest stress/benchmark-labelled targets with separate live measurement artifacts. Deterministic correctness summaries still compare to Markdown goldens. **Do not compare wall time/RSS byte-for-byte with a golden**: measure them, evaluate configured gates and write a companion Markdown/CSV artifact. Establish hardware/build/cache baselines before making provisional numbers hard CI failures.

| ID | Dataset/work | Gate or required evidence |
|---|---|---|
| PERF-01 | H=1M, D=1.5M, P=4M, R≈0.5M with realistic keys/strings/support multiplicity | Full hot registry/index/allocator subtotal against provisional 250 MB; subsystem allocations plus total RSS/working set and disk reported. |
| PERF-02 | Claim-ID/address index construction at 1M | Provisional <10 s baseline-class gate; exact deterministic result digest; include full-key/load-factor/capacity cost. |
| PERF-03 | 10K affected recipes with small local components | Provisional warm p95 <100 ms; unaffected partitions/work untouched; atomic published closure. |
| PERF-04 | Giant SameType bridge split, many alternate routes and pinned reader | Size-sensitive latency/memory and bounded staging; no promised constant-time split or mixed state. |
| PERF-05 | 100K-node graph with declared edge/provenance/effect counts | Provisional persist/reload <2 s; slice ≤10K nodes/20K edges p95 <100 ms and actual encoded response ≤8 MiB unless approved configuration differs. |
| PERF-06 | Fields query component 10K members/1K fields; explain/tag pages | Provisional warm p95 <50 ms; bounded public queries, no full-binary scan; cardinality/index/cache statistics. |
| PERF-07 | Checkpoint +100K-event suffix, cold replay and SQLite rebuild | Provisional open <10 s baseline; full cold replay/blob validation/rebuild separately measured, progress and lazy graph loads recorded. |
| PERF-08 | No-op reruns, batched 1M appends, 10M-shaped partially resident registry | No semantic event inflation or full-map copy per item; hot/cold residency, transactions, total disk and load counts. |
| PERF-09 | Many snapshots/branches, cold graphs and backpressured workers | Peak memory and pin pressure bounded under declared policy; sparse overlays and stage telemetry, no unbounded queue/history-page retention. |

Record compiler/toolchain/build mode, declared hardware class, seed/distribution/cardinalities, warm/cold state, sample count, p50/p95/p99, maximum, allocation/capacity/RSS, disk and timeouts. Use finite command/CTest timeouts. Normal fast suite retains small correctness companions; large stress runs happen at scale milestones and final scale acceptance, not on every edit.

## 7. Worked report contract: function-support withdrawal

This is a **design illustration of required report content**, not generated native output or a checked-in golden. The implemented report adds actual stable IDs, all operation/edge tables and actual native topology. Readable aliases below are labels only. Use F05/F06 programs and these declared supports:

- F_X has root activation `t_X`; HighCFG_X/DFG_X require F_X. DFG_X also requires its exact High CFG.
- F_W independently supports the lifted unconditional H20 on fixed abstract T_ROOT. The W-to-T_ROOT binding has independent valid support and does not require F_X or DFG_X.
- H20's sufficient recipes are dX(access_X) OR dW(access_W). Its payload has no mandatory X NodeRef/guard. An exact-node Ammo seed on DFG_X does require that graph.
- Root-to-Y equality R_RY has one recipe consuming DFG_X/DFG_Y and the exact binding evidence. Y-to-Z equality R_YZ is independently supported. These are same **pointee type** relations, not same-object assertions.
- H30 on T_Y and H40 on T_Z retain their independent local source supports.
- S_full proposes the nominated-root partial layout containing H20/H30/H40. Its only sufficient recipe uses R_RY and R_YZ as joining proofs, plus field/relation enumeration fingerprints. Completeness is not asserted merely from these accesses.

### 7.1 Input CFG/DFG visual slices

For X the decoded input has one block and a return. The matching High CFG is drawn separately even if it also has one block:

```mermaid
flowchart LR
    DX["Decoded X: +0x20 read; return"] --> EX["Decoded exit"]
    HX["Matching High CFG X block"] --> EH["High exit"]
```

Its semantic DFG slice distinguishes address and loaded content:

```mermaid
flowchart LR
    P["X entry p: pointer interpretation"] -->|"input 0"| ADD{"INT_ADD"}
    C["constant +0x20, width 8"] -->|"input 1"| ADD
    ADD -->|"definition"| ADDRESS["effective address p+0x20"]
    ADDRESS -->|"LOAD address input"| LOAD{"LOAD ram, width 4"}
    LOAD -->|"definition"| VALUE["loaded scalar, type unknown"]
    VALUE --> RET["return endpoint / observed use"]
```

The report also shows any optimized forwarding/copy removal and raw-to-high map; this illustrative slice does not require a synthetic COPY or RETURN node to survive optimization. The actual extension/return width from F05 is preserved in its exact edge table.

### 7.2 BEFORE hypothesis/support graph

```mermaid
flowchart TD
    FX["F_X: supported"] ==>|"required owner"| GX["HighCFG_X: applicable"]
    FX ==>|"required owner"| DX["DFG_X: applicable"]
    GX ==>|"required High CFG"| DX
    FW["F_W: supported"] ==>|"required owner"| DW["DFG_W: applicable"]
    DX --> PX["dX: X access and binding"]
    DW --> PW["dW: W access and independent binding"]
    PX --> H20["H20 on T_ROOT: width 4, unknown type"]
    PW --> H20
    DX --> PR["dRY: exact X/Y binding evidence"]
    DY["DFG_Y: applicable"] --> PR
    PR --> RRY["R_RY: T_ROOT = T_Y, pointee level"]
    RRY --> PS["dS: AND of fields, joining proofs and read set"]
    RYZ["R_YZ: independently supported"] --> PS
    H20 --> PS
    H30["H30 on T_Y"] --> PS
    H40["H40 on T_Z"] --> PS
    PS --> SF["S_full: partial aggregate on T_ROOT"]
    DX ==>|"required exact graph target"| TAG["Ammo user seed on X value"]
```

Before query `fields(T_ROOT)` gives `{H20,H30,H40}` with relation proof routes; unconditional type component is `{T_ROOT,T_Y,T_Z}`. It says nothing about object aliasing. The report lists dX/dW separately rather than presenting both as universally required parents of H20.

### 7.3 Action and AFTER

Command `withdraw_X` withdraws the observed last activation t_X and commits support closure atomically. It does not delete F_X or its historical graph bytes.

```mermaid
flowchart TD
    FX["F_X: last activation withdrawn"] ==>|"required owner unavailable"| DX["DFG_X / HighCFG_X: inapplicable"]
    DX --> PX["dX: invalid"]
    DX --> PR["dRY: invalid"]
    PR --> RRY["R_RY: stale"]
    DW["DFG_W: still applicable"] --> PW["dW: valid"]
    PW --> H20["H20: still supported"]
    RRY --> PS["dS: invalid"]
    PS --> SF["S_full: stale current recipe"]
    H20 --> PN["new completed partial recovery recipe"]
    PN --> SP["S_partial: H20 only, new ID"]
    DX ==>|"required NodeRef unavailable"| TAG["Ammo intent retained; current target orphaned"]
    DX -.-> HIST["Exact historical graph payload retained"]
```

During staging, a reader still sees the entire BEFORE state/head with catching-up status. On publication it sees the entire AFTER closure. S_partial may be produced in a later completed analysis batch; between those batches current resolution reports a hole/stale aggregate rather than treating S_full as current. The report must show the real publication steps instead of pretending inference happened inside withdrawal replay.

### 7.4 Required DELTA tables and queries

| Object/recipe | BEFORE | AFTER withdrawal publication | AFTER completed targeted recovery |
|---|---|---|---|
| F_X / HighCFG_X / DFG_X | Supported/applicable | F_X unsupported; exact children inapplicable | Unchanged inapplicable; historical payload retained |
| dX / dW | Both valid | dX invalid; dW valid | Unchanged |
| H20 ID and payload | Supported via dX OR dW | Same ID/payload, supported via dW | Same |
| R_RY / R_YZ | Both supported | R_RY stale; R_YZ supported | Unchanged |
| Components | {T_ROOT,T_Y,T_Z} | {T_ROOT}; {T_Y,T_Z} | Unchanged |
| H30 / H40 local hypotheses | Supported | Still supported; no root joining route | Still supported outside root query |
| S_full | Applicable via dS | Sole recipe invalid; historical candidate retained | Still stale |
| S_partial | Absent | Not yet produced | New immutable H20-only partial aggregate |
| Exact-node Ammo seed | Applicable user target | Intent retained, orphaned; derived X associations inapplicable | No automatic remap |
| Selected root layout | S_full if policy allows unknown types | Explicit local hole until valid alternative/recovery | S_partial under declared policy |
| `fields(T_ROOT)` | H20/H30/H40 | H20 only, matching closure | H20 only |
| `fields(T_Y)` | H20/H30/H40 via joining routes | H30/H40 | H30/H40 |
| Historical BEFORE query | Original complete BEFORE view | Same exact BEFORE view | Same exact BEFORE view |

Follow-up separate cases withdraw dW: H20 then becomes stale and S_partial loses its constituent. A fresh t_X2 activation can restore F_X/its exact graphs and relation recipes when all inputs remain valid; restored selection/aggregate scheduling is recorded separately. Retransmitting t_X cannot do this. A pin never does it. Rebuild SQLite/fresh replay must reproduce the **recorded batches**, not secretly execute recovery analysis to create unrecorded S_partial.

## 8. Fault-injection and mutation matrix

### 8.1 Durable commit fault points

HIST-02 expands into a parameterized GoogleTest matrix. Use deterministic injected I/O failures and, for actual process-crash recovery, a bounded child-process fixture with a named fault point. Reports include the durable file/event ledger, reopened current/historical semantics, client outcome and retry outcome. Avoid wall-clock races/sleep-based crash timing.

| Fault point | Recovery/result required |
|---|---|
| Validation or projection staging | No durable action; original head unchanged; exact rejection reason. |
| Blob temp creation/write/digest verification | No committed event naming incomplete blob; cleanup/orphan policy explicit. |
| Blob flush/rename, before event batch | No action visible; any durable prepared orphan is eligible only under reference-root checks. |
| Event header, middle event, last event before terminal marker | Incomplete batch tail unexposed; old head, no partial user override. |
| Terminal marker/count/digest torn or inconsistent | Incomplete tail versus committed corruption distinguished; no permissive partial replay. |
| Complete marker written, commit flush in progress/fails, ACK absent | Durability may be outcome-unknown: recovery accepts a fully persisted valid committed batch or none; never a subset. Simulate both persisted and lost unsynced bytes. Retry consults recorded command identity. |
| Durable commit flush succeeded; SQLite transaction not started | Committed but projection behind; retain actual old read head until catch-up, then whole new batch. |
| SQLite apply/checkpoint update or commit fails | Durable history preserved; retry/catch-up/rebuild yields exact recorded batch; never report durable rollback. |
| In-memory epoch publication interrupted | Queries see only consistent epochs; reopened state reconstructed from committed history. |
| Notification/event-bus delivery fails | Commit retained; notification retriable by stable committed IDs; no duplicate hypotheses/action. |
| Client receives no ACK after successful publication | Same command retry returns recorded outcome; no new assertion tag. |
| Committed retained blob missing or checksum corrupt | Integrity error, not recomputation with today's tools or partial successful open. |

Bounded child fixtures cover true process termination; injectable failures cover precise semantic transitions cheaply. Windows flush/rename behavior must match the implementation's declared filesystem durability contract. If an OS/storage guarantee cannot be simulated or tested, document that residual limitation rather than claiming power-loss proof.

### 8.2 Representative mistakes that tests must detect

Use test-scoped fault adapters or an isolated mutation-testing build; do not leave mutations in production code or update a golden to accept one. Each mutation is expected to fail an owning report/invariant/oracle check.

| Deliberate defect | Minimum detecting cases |
|---|---|
| Flatten alternate recipes into universal AND, or treat recipe premises as OR | SUP-01, F06, PROP-01 |
| Ignore mandatory function/graph owner | SUP-03, LIFE-03, ABI-07 |
| Merge by field offset or mutable component label | ID-06, FIELD-02/04, TYPE-10/11 |
| Ignore type level/scope or treat compatibility as equality | TYPE-06/07/09, F26 |
| Swap phi inputs/predecessor mapping or dedup repeated operands | IR-02/05/09, CFG-06, F04 |
| Replace unknown/overapproximate guards with exact True | CFG-04/07, LAYOUT-06 |
| Match returns only by callee node | CALL-02, TAG-05, F14 |
| Treat equal memory expressions as a reaching write despite clobber | MEM-05/06/07, TAG-04, F08 |
| Carry stale discriminator predicate after mutation | CFG-05, CALL-04, FIELD-09, F11 |
| Keep cyclic tags alive after deleting final external seed | TAG-06, SUP-07, F19 |
| Track only positive parents or retire outputs on cancelled run | INC-01/02/06, LAYOUT-03, F23 |
| Select independent maxima without compatible recipe closure | RES-01/02/04, F09/F18 |
| Retry creates another action; SQLite failure erases durable commit | HIST-02/05, API-07 |
| Replay calls current analyzers or deletes authoritative stale blobs | INC-10, HIST-01/03/08 |
| Import every legacy revision as a candidate; permit dual writer | MIG-01/04 |
| Concurrent withdrawal loses to inherited activation or timestamp pin | BRANCH-01/04/07 |
| Friendly address source/cache key overwrites another candidate | CAND-03, API-02/06, F18 |
| Renderer omits one hypothesis/edge/error/precision column | Report infrastructure checks plus corresponding complete golden/oracle |

## 9. Implementation ownership, sequence and validation workflow

### 9.1 Keep tests with the contract they own

Use current test roots and verified repository source paths:

- **Core:** [domain](../../core/tests/domain_tests.cppm), [event codecs](../../core/tests/event_codec_tests.cppm), [low p-code](../../core/domain/low_pcode.cppm), [PcodeOp](../../core/domain/pcode.cppm), [DecodedInstruction](../../core/domain/decoded_instruction.cppm), [Decompilation](../../core/domain/decompilation.cppm). Own portable key/reference/codec/graph validation vectors.
- **Decompiler:** [tests](../../services/decompiler/tests/README.md), [integration cases](../../services/decompiler/tests/decompiler_integration_tests.cppm), [support](../../services/decompiler/tests/decompiler_test_support.cppm), [report generator](../../services/decompiler/tests/decompiler_report_generator.cppm). Own real raw-to-native graph bundle/provenance/ABI export cases.
- **Runtime:** [tests](../../runtime/tests/runtime_tests.cppm), [analysis scheduler](../../runtime/analysis/analysis_scheduler.cppm), [analysis coordinator](../../runtime/project/analysis/analysis_coordinator.cppm), [projection coordinator](../../runtime/projections/projection_coordinator.cppm), [log](../../runtime/event_store/append_only_log.cppm), [SQLite](../../runtime/storage/sqlite_projection_store.cppm). Own lifecycle/store/resolver/scheduling/history publication.
- **Project/replay:** [project tests](../../runtime/project/tests/project_tests.cppm), [replay tests](../../tests/replay/replay_tests.cppm), [ProjectSession](../../runtime/project/project_session.cppm). Own authority migration, user edits, retained project reopen and causal histories.
- **RPC:** [integration tests](../../runtime/rpc/tests/backend_service_integration_tests.cppm), [RPC rules](../../runtime/rpc/AGENTS.md), [API reference](../../runtime/rpc/API.md), [source mutation seam](../../runtime/rpc/service/source/mutations.cppm). Own serialized backend visualization/edit contracts.
- **Semantic analyzers:** place new tests beside the eventual memory/SameType/field/aggregate/tag modules. Concrete module paths are not yet fixed by the architecture proposal. Production services remain responsible for inference; runtime is responsible for committed lifecycle and read views. Reuse fixture data/report utilities without coupling unrelated production modules.
- **Existing full integration:** [reporting](../../tests/integration/README.md) and [end-to-end tests](../../tests/integration/end_to_end_tests.cppm). Keep a small candidate-preservation/write-authority smoke test, plus existing PE pipeline regressions. These do not replace isolated examples.

New C++ test/support directories require English README files with source/build/test/navigation links. New/modified modules, every helper/type/field/test and non-obvious branch need meaningful documentation per [AGENTS.md](../../AGENTS.md). A new Ghidra feature port requires module-local GHIDRA_PORT evidence; simply writing this test plan does not port a feature.

### 9.2 Implementation stages and exit gates

| Order | Deliverable | Mandatory exit evidence |
|---|---|---|
| T0: oracle and report skeleton | Ledger, fixture/provider adapter, pure report sections/escaping, reference models, invariant checker and reviewed tiny goldens | Renderer/invariant mutation checks fail as expected; no golden autoblessing; IDs/paths/navigation deterministic. |
| T1: identities/durable seam | ID/SUP/HIST foundations and F00/F18 payload vectors | Canonical vectors, collision rejection, owner/AND/OR safety, atomic commit fault matrix before new durable schema is accepted. |
| T2: registry/resolver/shadow | STORE/INDEX/RES/LIFE on tiny seeded projects | Correct closure, partial conflicts, leases, replay parity; resolver coherent before selected reads switch. |
| T3: migration/candidates/edits | MIG/CAND/EDIT/API selected seam and F18/F09 | One write authority, current-state import, durable additive edits, candidate-specific artifacts and reopen. |
| T4: native graph/memory/conditions | F00–F04/F08/F15–F22; IR/MEM/CFG/raw ABI | Actual native SSA/High CFG/phi export, explicit unknowns, no simplifier semantic loss, range/clobber correctness. |
| T5: calls and type reconstruction | F05–F07/F10–F12/F23–F26; TYPE/FIELD/LAYOUT/CALL/ABI | No prototype prerequisite, real SameType inference plus reversible components, contextual fields and targeted invalidation. |
| T6: tags and iterative semantics | F13–F15/F19; TAG/INC/PROP/TELE | Matched returns, must/may memory/phi, last-seed removal, completed publication replacement and promotion. |
| T7: variants/declarations/branches | F12/F27/F28; DECL/BRANCH | Scoped variant evidence, remaining authority cuts and causal merge; positive OO extension separately pending if deferred. |
| T8: scale/regression | PERF and full legacy/isolated/replay/RPC corpus | Measured budgets approved/met or revised with evidence; no missing ledger rows or unreported validation failures. |

The implementation agent creates a ledger in the eventual owning test module with columns `case ID`, `variant`, `GoogleTest name`, `fixture`, `architecture clause`, `source`, `golden`, `phase`, `status`, `reason if pending`. Keep unchecked pending capabilities explicit. Do not make unsupported required behavior pass by generating an empty golden. An allowed conservative unknown passes only the contract that explicitly permits it; it cannot count as completing a later exact-inference capability.

### 9.3 Verified commands for this checkout

This checkout has root [build.bat](../../build.bat), [format.bat](../../format.bat) and [tidy.bat](../../tidy.bat), with `core`, `runtime`, `project`, `decompiler`, `rpc`, `replay`, `integration` and relevant service modes. There is no `NEW/` directory here; older `NEW\\...` examples in repository rules must be mapped to these actual wrappers. The current `all` mode requires `--test` to run tests. Use CMake/Ninja/MSVC/vcpkg and the preserved build tree; no ad hoc direct compiler workflow.

Focused future implementation commands (run only modes owning changed code, and wire new targets into the appropriate wrapper):

```text
build.bat core --test --gtest_filter=HypothesisIdentity.*
build.bat runtime --test --gtest_filter=HypothesisSupport.*:HypothesisLifecycle.*
build.bat decompiler --test --gtest_filter=HypothesisGraph.*:HypothesisCfg.*
build.bat project --test --gtest_filter=HypothesisMigration.*:HypothesisUserEdits.*
build.bat rpc --test --gtest_filter=HypothesisRpc.*
build.bat replay --test --gtest_filter=HypothesisReplay.*
ctest --test-dir build -N
format.bat <owning-module-selector>
tidy.bat <owning-module-selector> --check
build.bat all --test
```

GoogleTest names above are proposed target names, not claims that they exist today. Verify the selected executable actually registered and ran them; some selected executables may match zero cases. Configure new target graph once through the wrapper as required, then iterate focused builds without ordinary clean rebuilds. Register finite CTest/process timeouts suitable for native analysis, persistence child crashes and scale tests. Preserve generated failed reports for inspection. Run narrow checks during editing, affected-family checks after semantic changes, and the full build/test integration pass at completion. Formatting/tidy are for source changes; do not invoke clang-tidy fix mode.

For each implementation task record exact commands, counts, durations, failures, wait/setup time and intentionally skipped checks in its `tasks/` report. Review golden diffs before updates; note why changed semantics are correct. Final source diff review includes comments, English content, documentation/port/API updates, hardcoded paths/variables, secrets and accidental generated artifacts. Any PyGhidra diagnostic, if later needed for a separate comparison, must use the repository wrapper; this suite's ordinary low-pcode fixtures need none.

### 9.4 Final deliverables to require from the implementation agent

1. Documented fixture/report/reference-oracle modules integrated with existing GoogleTest/CTest targets.
2. A complete case/variant ledger and per-phase pending-capability list.
3. Individually reviewed Markdown goldens for every implemented semantic/lifecycle case, with full graph/proof tables and BEFORE/AFTER deltas.
4. Deterministic property/replay/fault/mutation coverage, with minimized failure artifacts and no hidden expected failures.
5. Separate measured performance/telemetry artifacts and declared provisional-gate decisions.
6. Focused and final validation evidence; updated owning README/port/API documents where implementation changes require them.

The intended result is a backend suite that can explain **which low p-code evidence produced each hypothesis, which scoped route made it applicable, which alternative was selected, and exactly what changed when evidence was added or withdrawn**. Every attractive visualization is backed by an executable semantic contract; every expected unknown or unresolved alternative is just as visible as a successful inference.

## Implementation progress addendum — 2026-10-05

CALL-TARGET-BODY-01 covers the first durable direct-call-to-body relation. Core checks exact raw/High constant agreement, canonical payload round-trip, and dynamic-target suppression. Project integration seeds two supported body candidates at one entry without target graphs, publishes both relations atomically, confirms eligibility and ownership paging, rejects a forged High target value without revision change, checks unchanged-export idempotence, and compares the relation after event replay. It then publishes one target graph later and checks bounded reevaluation through the target body's dependent index. RPC CandidateGet summary count is checked against DFG ownership dependencies. Full F10 remains pending: no indirect points-to, automatic decompilation, matched return context, or SameType inference is claimed.

Partial F10 endpoint cases: the two core derivation tests cover same-profile ordinal/class matching, exact split-register byte intersections, caller/callee High-use alternatives, profile mismatch, legacy incompleteness, forged target identity, and all-or-nothing work caps. `AbiCallEndpointBinding.CanonicallyPersistsRequiredOwnersAndRejectsMutatedGraphUses` covers canonical encoding, stable subject/owner closure, successful exact graph re-derivation, and changed-use rejection. `ProjectRuntimeTest.AbiCallEndpointHypothesesRequireExactGraphsAndReplayWithoutPoisoningHistory` stores a complete synthetic endpoint, checks DFG ownership paging, rejects a forged callee SSA value before append without revision change, and verifies event replay. `ProjectRuntimeTest.DirectCallTargetsPreserveBodyAmbiguityAndRejectForgedGraphBindings` publishes a target DFG later and verifies missing ABI evidence remains incomplete with no endpoint. `ProjectRuntimeTest.LateCalleeGraphPublicationCreatesTheExactAbiEndpoint` loads the Windows x64 profile, publishes the caller first and callee second, verifies a supported RCX argument-position-zero to exact callee-entry endpoint, then reopens the project and checks it remains eligible with byte-identical payload. RPC CandidateGet cross-checks endpoint counts against its DFG dependency page. Still pending are return/context matching, SameType and type-preservation derivation, and the worked F10 field query.

Return-endpoint tests added (2026-10-05): `AbiCallReturnEndpointBinding.MatchesExactCallOutputToReturnUsesAndKeepsUnknownOutcomesConservative` checks exact CALL-output-to-RETURN-input mapping, raw RETURN site ownership, profile mismatch, missing CALL output, absent RETURN evidence, and all-or-nothing comparison limits. `AbiCallReturnEndpointBinding.CanonicallyPersistsAndRederivesExactReturnOwnership` checks payload round-trip, stable subject/owner closure, and rejection after the High return operand changes. `ProjectRuntimeTest.LateCalleeGraphPublicationCreatesTheExactAbiEndpoint` includes exact RAX CALL-output/RETURN-input identities, eligibility, replay, and atomic rejection of a forged return value. CandidateGet RPC cross-checks its return endpoint count against DFG ownership dependencies. This remains ABI endpoint evidence only: matched invocation context, return-type preservation, SameType, and the worked no-prototype native F10 field query remain pending.


F10 access-query tests added (2026-10-05): `ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` runs an optimized no-PDB/no-CRT PE through native decompilation, graph publication, endpoint query, and reopen. It asserts no seeded candidate prototype/SameType facts; exact direct target and RCX argument endpoint; callee LOAD at `+0x20` with width four; exact RAX return endpoint; endpoint-rooted page ownership and operation identity; terminal empty page, out-of-range rejection, wrong-kind endpoint rejection, forged endpoint value rejection, and replayed observation equality. The fixture is generated in CMake from its documented source by `build_hypothesis_f10_fixture.bat`. `AbiCallEndpointFieldAccess.MatchesExactEntryValueAndKeepsAddressUncertaintyExplicit` covers exact ABI value identity, fixed versus multi-term addresses, unresolved sites, all-or-nothing output limits, forged endpoints, and invalid bounds. RPC DTO coverage checks full-width IDs, signed fixed offset, graph scope, residual terms, and precision flags; the real service test verifies dispatcher registration and rejects unknown endpoints, malformed cursors, and out-of-range pages. Frontend contract tests accept valid fixed and ambiguous addresses while rejecting inconsistent offsets, cross-DFG identities, and impossible continuation metadata. These tests validate access observations only; source field/type, SameType, matched invocation context, indirect or stack-argument cases, and recursive type/layout inference remain pending.

F10 full-suite golden follow-up (2026-10-05): The first all-mode test run built the complete target graph and ran all 59 CTest entries; 58 passed. The sole failure was the candidate High graph Markdown golden, whose graph-derived content IDs and export fingerprint changed. Review normalized only those IDs/fingerprints and confirmed the entire remaining generated report was identical to the fixed report, so the owning golden was deliberately updated. The complete `build.bat project --test` suite then passed (CTest 54.38 seconds). A final `build.bat all --test` run after this reviewed golden refresh is still required. The result does not satisfy the later F10 positive/negative SameType inference variants or F11–F28 scenarios.

#### F10 contextual pointee relation cases (2026-10-05)

| Case ID | Test | Contract added | Status |
|---|---|---|---|
| F10-POINTEE-SAMETYPE-01 | SameType.ContextOnlyRelationRequiresMatchingCallContext; ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation | Derive pointee-level SameType only from complete pointer-width matched ABI bytes plus an exact unscaled callee address-base use. Verify the exact endpoint context returns the relation, another endpoint context and a context-insensitive query do not, ABI binding without a memory use remains unknown, a four-byte partial slot remains insufficient, a forged reserved context is rejected before event append without revision change, and replay restores support and the same route. No SameType is seeded from source metadata. | Partial F10 pass. Contextual pointee preservation is implemented; access-derived field candidates now exist for exact fixed accesses, while endpoint field pagination, dynamic invocation correlation, callers sharing a callee with different subjects, and F11+ scenarios remain pending. |

The project case mutates its local callee graph for the ABI-only negative by retaining the exact endpoint SSA row but changing its opcode to non-memory COPY; this isolates the condition being tested without letting unrelated fixture loads accidentally satisfy the address-use predicate. The reserved-context mutation uses an otherwise well-formed SameType payload and asserts that publisher validation refuses it before revision or durable event history changes.
Payload evolution note for F10-POINTEE-SAMETYPE-01: context-only applicability is encoded as SameType payload schema v2. The codec continues to round-trip unchanged v1 unguarded/global and guarded/contextual records, rejects a v1-labeled context-only row, and canonicalizes the new callsite-scoped relation as v2 before identity hashing.
The F10 integration also publishes a forged standalone DerivationRecord against the valid inferred relation, using plausible endpoint/DFG premises but a different producer key. ProjectSession must reject it before append, preserve the revision, and leave the later reopen healthy; projection-only rejection after append is a test failure.

## Cross-function scoped field recovery execution checkpoint — 2026-10-06

The implementation checkpoint below records the delivered portion of the mandatory test plan and explicitly leaves the remaining semantics open; it does not mark F01–F28 complete.

| Scenario | Executable coverage | Status and boundary |
|---|---|---|
| Cross-subject field aggregation | `HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` seeds independently supported field claims on one subject and a supported scoped SameType link to another, then queries the original type occurrence. | Passed. The API returns both subjects with route provenance and exact active recipes. The equality/field propositions are seeded to isolate aggregation and support lifecycle; this does not claim automatic SameType inference across native functions. |
| Independent support removal | The same registry test creates two source recipes for one field, withdraws only function A's activation, checks the old page remains unchanged, and verifies function B and other fields remain live. The native F10 test withdraws one of three exact memory-operation recipes. | Passed; native F10 now proves two LOADs plus one STORE can independently support one field proposition and durable replay preserves the split. |
| Scope, guards, and callers | Registry test queries foreign scope, incompatible guards in one path context, and two caller-specific contexts; native F10 uses repeated calls into one callee and queries through one endpoint and the shared callee NodeRef. Native F04 now derives two guarded fields from the exact routes of one two-input MULTIEQUAL. | Passed for exact context isolation and the bounded native F04 diamond. Multi-block joins, nested phis, loops, and general path-to-guard composition remain pending. |
| Common `type/fields` query | `IHypothesisQuery::struct_fields(TypeOccurrenceRef|HypothesisId|NodeRef, options)` returns typed supported fields, derivation premises, active activations, guard/context payload, and SameType routes. Pages and traversals are bounded and sorted. | Passed for core/runtime, project endpoint, and native exact NodeRef lookup. No RPC/frontend transport or layout selection was added in this checkpoint. |
| Decompilation lifecycle | `ProjectRuntimeTest.RealExecutableCompletesNativePipeline` exercises ordinary `decompile(FunctionKey)`; F10 covers candidate decompilation. | Passed. A unique exact body candidate, or one selected preference among exact-range matches, routes to the candidate completion hook so CFG/DFG hypotheses use the same native result. Revision races rebase only graph-hypothesis construction and never rerun decompilation. Unresolved ambiguity/no exact candidate retains the legacy compatibility path. |
| Writes | `ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` source fixture performs a STORE beside two LOADs at the same offset. | Passed for a fixed-width STORE. Writes are evidence recipes; no write-specific source type or layout is inferred. |
| Arrays/scaled indexes, nested pointer versus embedded members, bitfields, and path-dependent MULTIEQUAL fields | Array producers now cover endpoint-scoped and uncalled function-entry access, including exact bounded CBRANCH path guards (INC-41–45). INC-46 adds one-level F04 pointer-phi field splitting with exact predecessor mapping, guarded durable rows, and an incomplete-polarity negative. | The bounded producers are active and covered end to end. Nested members, bitfields, general phi/path reasoning, loops, joins, type/extent inference, and the remaining F00–F28 variants are still pending; do not flatten unsupported observations into unconditional fields. |

Reviewed goldens: [`runtime/tests/reports/cross-function-scoped-fields.md`](../../runtime/tests/reports/cross-function-scoped-fields.md) and [`runtime/project/tests/reports/f10-struct-field-hypothesis.md`](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md). Focused checks executed: `build.bat runtime --test --gtest_filter=HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext`, `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation`, and `build.bat project --test --gtest_filter=ProjectRuntimeTest.RealExecutableCompletesNativePipeline`. No final `build.bat all --test` run is claimed.

## Nonblocking generated-function materialization checkpoint — 2026-10-06

| Scenario | Executable coverage | Status and boundary |
|---|---|---|
| Prompt project/source-tree initialization | `BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization` and `BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes`. | Passed. Workspace-open uses the background source-tree callback; first response is bounded to two seconds and a concurrent workspace RPC also completes under that bound. `recode/functions` is created before the background worker finishes. |
| No hidden synchronous project-wide decompilation | The source-tree case checks the pending generation status while the generated inventory lists unmaterialized files. The backend global-symbol collector scans only cached artifacts in background mode; source artifacts use stable function IDs instead of global graph revisions. | Passed. Background work has a bounded concurrency of two, runs at low priority, and publishes each completed function pair. The source-tree handler returns before native tasks settle. |
| Eventual materialization and cache reuse | The source-tree integration test polls `source/tree/status`, verifies every `.cpp`/`.h` is physically present and marked materialized, then requests the tree again. | Passed. A source-version manifest avoids decompilation after a completed generation on reopen; one cache repair pass is bounded and subsequent failures report `partial`. |
| Client refresh | Frontend `GeneratedSourceController` polls only the lightweight status method, marks created files materialized, and refreshes once at completion. | Contracts build/typecheck, focused backend-client tests, and formatting passed. No complete VS Code host UI suite was rerun. |

Focused runtime command: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes`. The test completed in 4.37 seconds; the RPC CTest target also passed its 3 registered entries. At this earlier checkpoint, the full current-source `build.bat all --test` suite had not run. The later final run passed 58/59 entries but its RPC entry timed out; see the current identity/event-order/function-entry checkpoint at the end of this file and the progress report Section 5.

#### F10 endpoint field-candidate extension (partial F01, 2026-10-05)

The exact native no-prototype PE fixture now carries the positive path one step past the endpoint-rooted memory observation. Once complete pointer-width pointee evidence establishes the endpoint's stable pointee subject, an exact LOAD at fixed displacement `+0x20` with width four derives one `StructFieldHypothesis.v1` candidate. It keeps the type unknown, copies the exact endpoint condition context, and supports the field through a recipe naming the endpoint, exact callee DFG, scoped SameType witness, and exact LOAD operation. Candidate identity is based on the stable nominated subject and canonical typed payload; it does not use a mutable SameType component label.

`StructField.*` and `StructFieldRecord.*` verify unknown/known optional type encoding, stable context-sensitive identities, width and offset overflow, guard contracts, strict canonical decimal decoding, and typed record owner/kind validation. The no-PDB project test checks candidate query visibility, eligibility, stable rerun IDs, support paging, and replay. It submits a forged `+0x21` field payload and a recipe missing the scoped SameType premise; both must be rejected before append with no revision advance, after which project reopen must still restore the original field and exact support.

The test renders a complete deterministic BEFORE/AFTER/DELTA Markdown explanation and compares it byte-for-byte with [`runtime/project/tests/reports/f10-struct-field-hypothesis.md`](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md). This golden is the reviewed narrative contract for the fixture; it does not replace typed codec, mutation, budget, and store validation assertions.

This is one F01/F10 vertical slice, not completion of F01: arbitrary manually nominated subjects, independent access recipes across separate graph owners/callers, address-taking and array cases, field-type evidence, name hypotheses, aggregation and selected-layout rendering remain unimplemented. The system also lacks a dedicated `fields(endpoint, context)` page, general cross-caller SameType field collection, and the other F02–F28 scenarios.

#### F10 multi-access support withdrawal regression (2026-10-05)

`ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` now builds a source PE whose volatile callee performs two independent four-byte LOADs at `+0x20`. The test requires the typed endpoint-access page to preserve both distinct operation IDs and the field pass to produce one same-context proposition with two deterministic operation-specific derivations. It withdraws one derivation activation through the production project event lane and proves the candidate remains eligible through the other while an older query snapshot remains unchanged. Closing and reopening must retain both immutable recipes, the withdrawn first activation, the one active second activation, and the same eligible field record. The full deterministic report is compared with [`runtime/project/tests/reports/f10-struct-field-hypothesis.md`](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md). A failure found during this scenario also tightened ABI endpoint graph validation: a use of an entry-backed value may occur later in the function body, but must match its exact instruction-local slot and exact body range.

This closes only the repeated-access / alternate-support case within one callee DFG. It does not yet prove independent graph recipes for the same stable subject across separate DFGs, cross-caller field unification, withdrawal of one graph owner, array/nested field rules, or complete F01-F28 acceptance.

#### F01 function-entry field and graph-inventory follow-up (2026-10-06)

`ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` decompiles an exported no-PDB function that is never called and whose complete pointer-width ABI input is used by one LOAD and one STORE at `+0x18`. The test verifies the field's stable function-body/ABI-slot subject, unknown member type, empty caller context, two separately active exact-DFG recipes, and successful `type/fields(subject)` plus `type/fields(NodeRef)` queries. Its reviewed deterministic report is [`runtime/project/tests/reports/f01-function-entry-field.md`](../../runtime/project/tests/reports/f01-function-entry-field.md). This proves entry-slot fields do not depend on discovering an ABI call endpoint.

The native F10 fixture additionally verifies a direct entry field at `+0x18` and separate caller-context fields at `+0x20`; reads and writes remain independent supports. `BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts` queries the exact body-owned proposition closure after normal and candidate decompilation and requires one High CFG and one DFG, then repeats candidate retrieval and rechecks the count. `HypothesisListViewer` reports each CFG/DFG's function-entry address and shortened owner IDs, allowing reviewers to distinguish separate functions/body interpretations with equal graph sizes.

Still open from the full plan: native SameType aggregation/linking for unrelated entry slots, nested pointer versus embedded subobjects, scaled/indexed array fields, bitfield slices, path-dependent MULTIEQUAL/guard composition, and layout selection. The entry field producer fails closed outside complete, fixed-width, unscaled accesses in the function-entry CFG block until path evidence is available.

#### HYP identity, event-order, and function-entry regression checkpoint (2026-10-06 UTC)

| Case | Contract | Coverage and remaining boundary |
|---|---|---|
| HYP-ID-01 semantic graph identity | CFG proposition identity is derived from CFG content and stable function-body ownership; DFG proposition identity is derived from DFG content plus its exact CFG digest. Producer/export provenance remains on support recipes and diagnostics, so producer-only changes reuse proposition IDs while real DFG changes do not. Old graph payloads with the shared export fingerprint remain readable; tampered content fingerprints are rejected. | `HighPcodeGraph.CreatesDeterministicOwnedHypothesesForOneNativeExport` and the complete deterministic [`graph-hypothesis-identity.md`](../../core/tests/reports/graph-hypothesis-identity.md). This prevents new producer-version/configuration churn from creating same-content CFG/DFG rows. Immutable IDs already written under the previous scheme are not merged or deleted by this change; migration/rebuild behavior remains open. |
| HYP-PROJECTION-ORDER-01 mixed idempotent append | If an idempotent append returns an older projection-pending envelope beside new envelopes in caller order, projection applies every event in global-sequence order. A recipe therefore cannot overtake its proposition because a newer event advanced the projection watermark first. | `HypothesisEventProjection.AppliesMixedSequenceEventsInGlobalOrder` covers the mixed sequence and checks revision, proposition registration, and recipe replay. |
| HYP-FIELD-ENTRY-02 preserved-register field | For a complete Microsoft x64 entry pointer copied to an ABI-preserved register before a call, and a fixed-width access after the call, producer and durable rederivation must agree on the exact function-entry field. High INDIRECT alone is insufficient; the raw COPY, active convention profile, exact entry slot, and exact memory access are required. | `AbiCallEndpointStructField.RecoversEntryPointerFieldOnlyWithPreservedCopyProof` covers CALL and CALLIND and validates producer output through the durable rederivation function. The field remains type-unknown and limited to supported fixed-offset entry-block accesses. |
| HYP-RPC-FIELD-LIST-01 evidence-linked list discovery | A field justified by a function's DFG is discoverable in function scope even though that DFG is evidence rather than a mandatory owner. The response identifies the relation and source evidence without changing owner closure semantics; the Webview renders it as evidence-linked. | `BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedStructFieldEvidence`, backend-client DTO validation, and `HypothesisListViewer` Vitest coverage. The user's CFG-only filter still intentionally excludes StructField rows. |
| HYP-RPC-B00-01 end-to-end missing-field recovery | `FUN_140001B00`-shaped input (`param_1 + 0x10`, 4-byte LOAD) yields one eligible unknown-type field at offset `0x10`, with exact DFG evidence; RPC list pagination exposes the field and the deterministic report records its relationship. | `BackendServiceIntegrationTest.RuntimePatchEntryFieldAppearsInFunctionHypothesisList` and [`runtime-patch-entry-field-list.md`](../../runtime/rpc/tests/reports/runtime-patch-entry-field-list.md). It exercises backend inference, publication prevalidation, durable rederivation, list discovery, and the fixed report. |

Validation result for this checkpoint: the final clean current-source all-mode build succeeded and focused semantic, projection, B00/list, frontend, and formatting checks passed. The full CTest run passed 58/59 entries in 1813.39 seconds; the RPC test entry timed out at 1800.09 seconds after selecting 104 GoogleTests; 85 started, 81 passed, 3 generated-source rename/prototype cases failed, and one was active at timeout. The new hypothesis regression tests passed before the timeout. This checkpoint therefore remains partially validated at project level; the timeout and failures are explicit constraints, not a full backend-suite pass. The integration plan remains open for history migration, automatic cross-function SameType, arrays, nested fields, bitfields, path-sensitive fields, complete layouts, remaining F02–F28 acceptance cases, and scale measurements.

## Native graph identity and interactive list follow-up (2026-10-06 UTC)

| Case ID | Contract | Coverage and remaining boundary |
|---|---|---|
| HYP-ID-02 native pointer stability | Repeated native exports with changing `fspec`, `iop`, and LOAD/STORE memory-selector addresses retain the same semantic DFG ID and export fingerprint. The stable `iop` target remains a graph-local operation link; changing that target or a true constant changes DFG identity. Historical payloads without the new relation remain readable. | The original synthetic case used uppercase `LOAD`, which did not reproduce the native lowercase opcode spelling and therefore did not prove selector stability for actual exports. The regression now uses lowercase `load` and the B00 RPC test checks the selector value is normalized to zero while `memorySpace` remains `ram`. Existing immutable rows written with pointer-bearing IDs still require a provenance-preserving history migration or explicit grouping policy. |
| HYP-ID-03 native lowercase selector idempotency | Native High P-Code spells the opcode as lowercase `load`/`store`. Selector pointer values are process-local and must be replaced by the semantic `memorySpace` field before DFG content hashing, so repeated exports for the same body and CFG resolve to one DFG hypothesis. | `HighPcodeGraph.CreatesDeterministicOwnedHypothesesForOneNativeExport` varies selector addresses under a lowercase `load`; `BackendServiceIntegrationTest.RuntimePatchEntryFieldAppearsInFunctionHypothesisList` verifies the native B00 load still reports `ram`, its selector value offset is zero, and repeated retrieval yields one owned DFG. |
| HYP-RPC-B00-02 operation-reference page | The B00 graph's `iop` value page includes a stable `referencedOperation` ID which exists in the same DFG's operations page. A repeated exact export returns the same DFG ID and one owned DFG row. | `BackendServiceIntegrationTest.RuntimePatchEntryFieldAppearsInFunctionHypothesisList` passes against the source-built RPC test executable. The main published backend could not be replaced while the user's real backend held `recode-backend.exe` open. |
| HYP-UI-LINK-01 inspector navigation | StructField and SameType explanations expose access/endpoint context; StructField, SameType, CallTarget, and ABI argument/return inspector actions open the exact DFG with the corresponding operation/value selected. CallTarget target addresses navigate to Listing. Selection preserves the full graph. | Five Hypothesis List/viewer Vitest files (23 tests), seven extension protocol-bridge tests, typecheck, targeted ESLint, and Prettier pass. Manual interaction in a newly launched real extension remains pending until the live backend releases the published executable. |

The `+0x8`, width-one field rows are separate evidence from `FUN_140001AF0`'s byte load at `param_1 + 8`; B00 independently reads four bytes at `param_1 + 0x10`. Both may be visible in the exact B00 function scope through different ABI endpoint evidence. The broader integration plan remains open for existing-history migration, automatic cross-function SameType inference, invocation context, array/nested/bitfield semantics, layout selection, and scale checks.

## Native caller-to-callee SameType transfer checkpoint — 2026-10-07

`ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` now proves a production-derived route across the exact F10 call. The caller's complete function-entry ABI pointer is read as an address and retained unchanged in the raw pre-clobber call-boundary snapshot. Independently, the callee uses its complete entry pointer as an address. The publisher therefore creates two context-only SameType propositions with exact endpoint identity: caller entry slot to call boundary and call boundary to callee entry slot. Their required owners are separately validated from the endpoint, exact caller body/DFG, and exact callee DFG. The test queries from the caller entry and requires the callee `+0x20` field route to retain both exact relation IDs.

Negative mutations remove every caller LOAD/STORE operation while leaving the endpoint snapshot intact, then shorten the raw slot's entry-backed byte coverage. Neither case may derive a caller-side relation. The test also retains the callee-side ABI-only negative, different-context isolation, forged-context/recipe rejection, durable replay, and the updated deterministic report. The aggregate graph-publish span now emits a bounded caller-side SameType candidate count without high-cardinality IDs or payloads.

Focused validation passed: `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` (1/1) and `git diff --check`. The first run after changing the report content failed only because the checked-in golden still described the previous query; its full generated-versus-fixed diff was reviewed, and the baseline was updated only for the new caller-read description and the verified two-proof route.

This is one no-prototype direct-call route, not the full F05/F10 acceptance grid. Three-function SameType bridge aggregation, multiple/unrelated callers, independent graph-owner withdrawal, general stable subject nomination, runtime invocation correlation, and array/nested/bitfield/path-sensitive layout evidence remain pending.

## Optional DFG operation-reference identity checkpoint — 2026-10-07

The additive `referencedOperation` link is now omitted from the canonical value row when absent. This keeps DFG bytes and proposition IDs stable for payloads with no internal `iop` relation, instead of hashing a new null field into every graph. A present target is still encoded and remains part of DFG identity. `HighPcodeGraph.CreatesDeterministicOwnedHypothesesForOneNativeExport` asserts both properties, while the existing exact NodeRef report also verifies the old no-reference DFG ID remains unchanged. The preserved-entry fixture now explicitly binds its `iop` pseudo-value to the exact CALL operation it represents.

Focused validation passed: 14 core graph/ABI tests, two runtime SameType and field-query tests, and the native project F10 test. The first runtime run showed an ID-only golden delta; inspection traced it to canonical JSON compatibility, so the source codec was fixed and the unchanged baseline then passed. Existing immutable rows created with the null-field encoding still need a migration/grouping policy.

## F05 query-level context-composition checkpoint — 2026-10-07

SameType and field-query options now support explicit composition across distinct contextual relations in a static call chain. The strict default remains unchanged. A specified starting context must match the first contextual edge; later edges keep their own context, relation ID, guard and precision in the proof route. A context-specific field is returned only when its context matches the query root or one edge context in that exact retained route. Scope filtering still applies at every edge and field.

Coverage added in `SameType.ComposesSequentialCallContextsAndRetainsEachRelationContext` and `HypothesisStore.StructFieldQueryComposesCallContextsAcrossThreeFunctionSubjects`, with deterministic reports at [`core/tests/reports/same-type-query.md`](../../core/tests/reports/same-type-query.md) for existing traversal rows and [`runtime/tests/reports/f05-call-context-composition.md`](../../runtime/tests/reports/f05-call-context-composition.md) for the new field path. The new case checks strict-mode exclusion, a valid A→B→C route with two different endpoint contexts, exact first-context selection, guard/precision preservation, unrelated context exclusion, and wrong-scope exclusion.

This is seeded query-contract coverage only. F05 remains incomplete until a native three-function fixture derives the route from independent endpoint/DFG evidence, tests multiple or unrelated callers, and verifies field support withdrawal across graph owners.

## F05 native call-chain context-composition checkpoint — 2026-10-07

The registry component collector previously discarded every SameType edge whose context differed from the requested root context before it reached the route evaluator. When `allow_context_composition` is enabled, it now gathers all active context-distinct edges in the exact requested scope; the route evaluator still requires the first contextual edge to match the requested starting context and preserves the ordered relation IDs, per-edge contexts, guards, and precision. The default strict mode continues to filter at both stages. The SameType query span records whether composition was requested as a bounded boolean attribute.

The source-built F10 PE fixture now also exports two native root callers that share one middle function and one leaf. Each function reads a distinct byte offset before forwarding the unchanged pointer; the leaf reads `+0x40`. The project regression decompiles the functions, validates one exact pointer endpoint per static call, checks all four endpoint-derived relation edges on each route, reaches the leaf's contextual field from both roots using their separate first contexts, and rejects cross-caller starting-context substitution. A strict query cannot cross the second call context. The complete fixed output is [`runtime/project/tests/reports/f05-native-call-context-composition.md`](../../runtime/project/tests/reports/f05-native-call-context-composition.md).

Validation passed: `build.bat core --test --gtest_filter=SameType.*`; `build.bat runtime --test --gtest_filter=HypothesisStore.StructFieldQueryComposesCallContextsAcrossThreeFunctionSubjects:HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext:HypothesisStore.SameTypeBridgeWithdrawalPreservesAlternateAndUnrelatedRoutes`; `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF05ComposesCallContextsAcrossThreeFunctions`; and the F01/F10 native fixture regressions. The initial report-only failure was resolved by reviewing and checking in the generated native report. This closes native three-function inference, two-caller context isolation, and strict-mode preservation; alternate F05 proofs, withdrawal on the native chain, owner invalidation, large-component budgets, and nominated aggregate semantics remain pending.

### F05 native caller-specific relation withdrawal checkpoint — 2026-10-07

The native F05 regression now withdraws the durable activation for root A's first caller-side SameType proposition after proving both root routes reach the leaf field. The current snapshot must lose root A's composed field route while root B retains the route and the leaf field remains eligible from its independent native access evidence. The pre-withdrawal pinned snapshot must still return the original field result. Closing and reopening the project verifies the withdrawn route remains absent and root B's independent route remains visible.

The deterministic report adds the withdrawal, pinned-snapshot, surviving-caller, and replay results to [`runtime/project/tests/reports/f05-native-call-context-composition.md`](../../runtime/project/tests/reports/f05-native-call-context-composition.md). Validation passed with `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF05ComposesCallContextsAcrossThreeFunctions`. This covers one caller-side bridge withdrawal with independent caller evidence; at that checkpoint alternate equality paths that keep the same component connected, callee-side graph-owner withdrawal, large component bounds, stable subject nomination, and aggregate enumeration/read-set invalidation remained pending.

### F05 native DFG-owner invalidation checkpoint — 2026-10-07

The native F05 regression now withdraws the last export support activation for the exact leaf DFG after root A's caller relation has already been withdrawn and replayed. The leaf DFG, its `+0x40` field, the middle-to-leaf ABI endpoint, and its callee-side SameType proposition remain as immutable records but are removed from the eligible closure. A query pinned before this owner withdrawal still sees the original field; a fresh root B query does not. Closing and reopening the project reproduces the same ineligible graph/field/endpoint/relation state and an empty leaf-field result.

The complete generated output is fixed in [`runtime/project/tests/reports/f05-native-call-context-composition.md`](../../runtime/project/tests/reports/f05-native-call-context-composition.md). The focused F05 project regression passed after deliberate baseline refresh. This covers last-support withdrawal for one graph owner and downstream invalidation; it does not yet prove that one equal field survives through an independent graph owner or that alternate SameType recipes preserve reachability.

## F06 native independent field-lift checkpoint — 2026-10-07 UTC

`ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` decompiles two different functions from the source-built no-PDB PE: the uncalled F01 pointer-input function and the F10 callee. Both production graph publishers derive an unconditional four-byte `+0x18` field on different function-entry subjects and exact DFG owners. The test supplies two explicit, scoped, unguarded pointee SameType bindings to one fixed root; this is declared binding evidence and does not claim the native producer inferred equality from ABI overlap.

`ProjectFacade::derive_and_publish_struct_field_lifts` enumerates only the supported direct field candidates for the requested source subject and exact relation scope using bounded subject-index pages. It ignores conditional/contextual candidates, caps one publication at 4,096 lifted fields, rederives each destination, and atomically appends one independent source-field/relation recipe. A repeated request with active identical proofs is a no-op. Reactivation after withdrawal receives a new revision-scoped activation tag. Core validation rejects a reflexive lift so a field cannot create a self-support cycle.

The test confirms X and W converge on one immutable `+0x18` field ID with two AND recipes; withdrawing every X field-access activation keeps the field supported through W; withdrawing W makes it ineligible; a new X activation restores eligibility; and reopen replays the exact ID and new tag. It also pins the pre-withdrawal view and checks an idempotent repeat. The complete generated report is [`runtime/project/tests/reports/f06-native-independent-field-lift.md`](../../runtime/project/tests/reports/f06-native-independent-field-lift.md).

This closes the explicit project-side nomination/independent-native-field proof slice. It does not add RPC or frontend nomination, infer SameType automatically, rerun lifts when a later source field appears, withdraw full body/DFG owners in this scenario, or cover node tags, aggregate deltas, graph eviction/reload, or historical branch selection. Those F06 variants remain acceptance work.

### F06 native DFG-owner withdrawal and support restoration — 2026-10-07 UTC

The native independent-field project test now withdraws every active export activation of source X's exact DFG after W's independent field support has been removed. The graph row remains in immutable history, while its native field, exact-source SameType binding, and nominated field become ineligible through the required-owner closure; the function body remains eligible. A view pinned before withdrawal retains its original result. The test uses a complete bounded support-recipe page and fails explicitly if the scenario exceeds that test budget.

The same graph export recipe is then activated with a fresh support tag. The exact DFG ID and dependent field/binding/lift hypotheses become eligible again, the lift publisher remains idempotent, and close/reopen replay preserves the recovered support and destination field ID. This covers owner loss and causal support restoration for an unchanged semantic graph. A content-changing graph/body replacement, eviction/reload, node tags, aggregate deltas, historical branch selection, native SameType nomination, and the RPC/frontend flow remain pending.

The updated generated report is checked in at [`runtime/project/tests/reports/f06-native-independent-field-lift.md`](../../runtime/project/tests/reports/f06-native-independent-field-lift.md). `format.bat runtime` passed twice (9.19 and 9.15 seconds). The first focused project run passed the scenario assertions but correctly failed the golden comparison; after inspecting the full generated/fixed report diff and updating the baseline, the focused project test passed twice, including after adding explicit bounded-page coverage (`build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject`, CTest 9.90 and 10.02 seconds). The final diff check and links introduced by this checkpoint passed. The broader F06 acceptance cases listed above remain open.

## F06 stable nominated-field proof checkpoint — 2026-10-07 UTC

The core now exposes a narrow deterministic lift from one unguarded field on X to an explicitly supplied stable subject `T_ROOT`, guarded by an exact, unconditional pointee-level SameType proposition in the same resource scope. Its destination payload reuses the field meaning and replaces only the subject. The destination proposition has no mandatory source-graph owner; each independent source/binding pair is a separate sufficient proof recipe for that same identity.

`HypothesisStore.SameTypeLiftKeepsOneFieldAcrossIndependentDfgWithdrawal` covers equal X/W accesses, one H20 field ID, distinct dX/dW AND recipes, rejection of a mismatched field/binding pair and a forged registry recipe, preservation after one then both X graph-export activations are withdrawn, and staleness only after W is also withdrawn. `ProjectRuntimeTest.SameTypeFieldLiftRejectsForgedConclusionAndReplays` exercises project pre-append rederivation, atomic rejection of a changed destination offset, and exact accepted-proof replay. Core logic was moved out of the exported interface and into the existing implementation unit after MSVC ICEs on inline C++ module consumers.

Focused checks passed: `build.bat core`; `build.bat runtime --test --gtest_filter=HypothesisStore.SameTypeLiftKeepsOneFieldAcrossIndependentDfgWithdrawal`; and `build.bat project --test --gtest_filter=ProjectRuntimeTest.SameTypeFieldLiftRejectsForgedConclusionAndReplays`. The existing native F05/F10 pair passed in the same integration checkpoint. These are contract tests with synthetic X/W and T_ROOT evidence. They do not yet satisfy F06's native producer, general stable-subject nomination, exact new-tag reactivation, graph eviction/reload and replacement, node tags, aggregate deltas, or full historical BEFORE checks; the planned F06 acceptance remains open.

### F06 explicit stable-type nomination RPC/UI checkpoint — 2026-10-07 UTC

`BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` uses the production no-PDB field candidate, names a stable type explicitly, and verifies that one field is lifted in the same revision batch as the user SameType assertion. An identical operation retry returns `alreadyApplied` and adds no revision; a distinct command with the stale list revision is rejected and the post-error query confirms the project revision did not advance. The named-subject field appears in the production list. Core coverage verifies deterministic length-framed subject identity and rejects empty, untrimmed, overlong, and control-byte names.

The VS Code Hypothesis List exposes an explicit type-name entry and action for a selected eligible StructField. The request uses the shared write-operation ID when available, validates its bounded response in both extension and Webview clients, reports the outcome, and refreshes the list. Focused Webview tests check the action/request/result, and frontend typechecks and backend-client/write-notification tests cover the transport contract. This remains explicitly user-driven; there is no automatic equality claim based on matching registers or offsets.

This checkpoint does not complete F06: it does not yet test two unrelated native source DFGs nominated from the UI into one shared subject, incremental lifting when a later field appears, withdrawn-command replay, graph eviction/reload, node tags, aggregate deltas, or historical branches. Those variants remain acceptance work.

### F06 atomic incremental lift for later field evidence — 2026-10-07 UTC

`ProjectRuntimeTest.NewlyPublishedFieldIsLiftedThroughExistingUserNomination` publishes an initial unconditional source field, explicitly nominates its stable type name, then publishes a distinct unconditional field on the same source subject. The project event lane must append the destination field and its exact source-field/SameType recipe to the same ordered batch; the test checks offset, width, named subject, and both AND premises. Existing proposition identities with added operation support need no redundant lift recipe. Guarded, contextual, approximate, transitive-only, and wrong-scope relations must not create direct lifts; the current implementation rejects a bounded query that cannot enumerate the complete component.

Focused validation passed: `build.bat project --test --gtest_filter=ProjectRuntimeTest.NewlyPublishedFieldIsLiftedThroughExistingUserNomination`, followed by `build.bat project --test --gtest_filter=ProjectRuntimeTest.NewlyPublishedFieldIsLiftedThroughExistingUserNomination:ProjectRuntimeTest.SameTypeFieldLiftRejectsForgedConclusionAndReplays:ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject`. The test uses a synthetic field event to isolate the publication trigger; the production native graph producers publish through the same event lane. Multi-source user convergence, changed graph/body replacement, node tags, aggregate deltas, graph eviction/reload, and historical branch selection remain open.

### F06 sequential multi-source user nomination through the Hypothesis List

`BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` now decompiles two distinct native functions from the no-PDB fixture and pages each production function-scoped list. It checks that the F01 and F10 unconditional `+0x18`, width-four source fields have distinct proposition IDs and subjects, then calls the production nomination RPC separately for each field using one stable user name. The subject-scoped list must return one `+0x18` destination ID with two support recipes, and `hypothesis/explain` must show each exact native source field in one independent AND recipe. The separately observed F10 `+0x20` field is preserved as its own destination; the context-specific F10 `+0x18` field is not eligible for nomination.

The Webview test `joins multiple native field rows onto the same explicitly named stable type` performs the equivalent two-row interaction and verifies that the second request uses the refreshed list revision and a distinct action ID. Focused validation passed: `$env:RECODE_BUILD_DIR=$env:TEMP\recode-hypothesis-multisource; .\build.bat rpc_debugger --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` (1/1 CTest) and `pnpm --filter @recode/webview test -- tests/hypothesisListViewer.test.tsx` (7/7). This is sequential per-row user nomination, not automatic SameType inference or a bulk-select workflow. Other F06 requirements remain pending.

### F06 native independent field survives full alternate DFG-owner withdrawal

Extend `ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` with the exact F06 owner-loss sequence. After withdrawing all X source-field activation tags, W alone keeps the shared nominated `+0x18` field eligible. Next withdraw every active export activation for X's DFG. Expected: X's DFG, its native source field, and its exact X-to-root binding become ineligible, while the root field remains eligible through its W recipe; an earlier pinned snapshot still reports the original X graph. Restore the exact graph recipe using a fresh causal tag and require the same graph ID to become eligible without reviving X's withdrawn field observation. Then withdraw W's field support and verify the root field becomes ineligible until X gets a new field activation. The existing final X DFG-owner withdrawal and fresh-tag recovery must continue to work, and reopen must replay the final eligible state and exact activation tags.

The complete generated report is [`runtime/project/tests/reports/f06-native-independent-field-lift.md`](../../runtime/project/tests/reports/f06-native-independent-field-lift.md). Validation: `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject`; the fixed Markdown is updated only after reviewing the entire generated-versus-fixed diff. This closes one native independent-proof/owner-loss case. It does not cover graph content replacement, node tags, aggregate read-set deltas, graph eviction/reload, branches, or automatic SameType inference.

## F06 complete field-query read-set and enumeration fingerprints - 2026-10-07 UTC

`HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` now asserts that complete pages for different offsets share both fingerprints; different scopes and caller contexts produce different fingerprints; a new supported field changes both; an alternate active SameType proof changes only the proof-sensitive read-set fingerprint; withdrawing that alternate proof restores it; withdrawing one live field derivation changes the read-set token while a remaining support keeps the enumeration token stable; and removing the last support for the test-only new field, then querying again in the same context, restores the earlier enumeration token. A state-budget-truncated query is incomplete and has neither reusable fingerprint.

Validation passed with `$env:RECODE_BUILD_DIR = Join-Path $env:TEMP 'recode-hypothesis-multisource'; .\build.bat runtime --test --gtest_filter=HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` (1/1 CTest entry, 0.12 seconds GoogleTest time and 0.20 seconds CTest time on the final run after adding the last-support removal assertion). The project publisher integration also passed with `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays:ProjectRuntimeTest.PartialAggregatePublisherCollectsAllFieldPages` (1/1 CTest entry containing both selected cases, 10.15 seconds CTest time). These builds compile the updated query page and its runtime/project consumers. This implements the separate registry token only: aggregate hypothesis currentness, delta event publication, automatic invalidation, explicit byte-budget exhaustion coverage, graph replacement/eviction, and historical branches remain pending.

## LAYOUT-03 transitive producer-owner loss invalidates complete layouts - 2026-10-07 UTC

`ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` constructs a mixed dependency chain: a producer hypothesis supports an owned child through a required-reference edge, the child supports a StructField through a proof premise, and the complete aggregate consumes that field. The producer has two independent root recipes: withdrawing one preserves every descendant and the current complete layout, while withdrawing the final activation makes the child, field, and aggregate ineligible and withdraws the aggregate's own active support tag in the same commit. Immutable records remain in history, a query pinned before the loss remains unchanged, and close/reopen replay preserves the stale aggregate and withdrawn tag.

`ProjectSession::publish_hypothesis_events` now discovers candidate complete aggregates by bounded traversal of both ownership and premise-dependent indexes, then uses the isolated projected event preview and membership fingerprint to decide whether each candidate actually became stale. Alternate support therefore retains membership and does not cause a withdrawal. The traversal rejects before append if its 8,192-proposition or dependency-reference limit is exceeded. The focused command `build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` passed (1/1 CTest entry; 0.35 seconds GoogleTest, 0.64 seconds CTest). After extending the walk through aggregate descendants, a focused group passed all six cases: `CompleteAggregateWithdrawsAfterTransitiveOwnerLoss`, `CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport`, `CompleteAggregateWithdrawsWhenSameTypeRouteLosesSupport`, `CompleteAggregateBecomesStaleWhenNewFieldAppears`, `CompleteAggregateInvalidationTracksNewTypeReachability`, and `NativeIndependentEntryFieldsLiftToOneNominatedSubject` (1/1 CTest entry; 11.63 seconds GoogleTest, 11.76 seconds CTest). After strengthening the new regression to check alternate producer support before final loss, its standalone rerun also passed (1/1 CTest entry; 0.36 seconds GoogleTest, 0.53 seconds CTest). An initial test run exposed a fixture omission (no activation for its derived field recipe); the fixture was corrected and all reruns passed. Producer replacement deltas, scheduled refresh, graph content replacement, branch history, dependency-budget exhaustion, and full-plan acceptance remain open.

## Completed legacy candidate publication checkpoint

### INC-11: Completed legacy candidate publication

`ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically` exercises completed producer replacement through the production candidate converter and project mixed-batch preflight. It verifies `{alpha,beta} → {alpha,gamma}`, stable activation for unchanged `alpha`, independent nonproducer support for omitted `beta`, rejection of a malformed new `gamma` output without appending the ordinary analysis marker, operation correlation, and exact producer-set replay. `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` verifies that a real completed default legacy analysis publishes a nonempty candidate set and a later selected partial profile does not change that set.

The mixed-batch preflight/replacement and real complete-versus-partial-profile cases passed together in the focused project test command recorded in the task report. This is partial INC-05/07 integration: analyzer-owned output is gated by the existing complete default-profile checks and goes into one artifact-scoped set. Direct scheduler cancellation/failure injection, per-analyzer relevant read-set validation, stale retries, WorkKey coalescing/backpressure, and concurrent completion ordering remain untested and unimplemented; this does not complete the full INC acceptance contract.

### INC-12: Native scheduler typed output and pinned result guard

The runtime scheduler must pass typed immutable hypothesis events from each successful `AnalyzerResult` into its report without writing history or projection state. It must reject an invalid task, task exception, parent/task cancellation, and a result whose revision differs from the exact input snapshot. If one later analyzer fails, the scheduler returns no report, so earlier collected producer publication sets cannot be committed. The project coordinator then combines successful native typed events with legacy typed output in the same existing mixed result batch.

Coverage: `RuntimeInfrastructureTest.AnalysisSchedulerCarriesTypedHypothesisPublication`; `AnalysisSchedulerRejectsStaleAnalyzerRevision`; `AnalysisSchedulerDiscardsOutputWhenCancelled`; `AnalysisSchedulerRejectsInvalidTask`; `AnalysisSchedulerContainsTaskException`; `AnalysisSchedulerContainsAnalyzerException`; `AnalysisSchedulerFailureDiscardsEarlierPublicationResults`. The focused runtime group and the project complete/partial profile integration group passed; exact commands and durations are recorded in the [scheduler contract task report](../../tasks/2026-10-07_11-56-16_analyzer-scheduler-output-contract.md).

This closes typed-event transport and a conservative pinned-revision guard only. It does not cover precise relevant-index read-set validation, stale partition retry, producer descriptor/input types, completion/budget statuses, partial-delta rules, WorkKey coalescing/backpressure, or externally requested cancellation through the project API.

### INC-13: Native producer identity and read-set binding

When a native analyzer emits a completed `HypothesisProducerPublicationSet`, its immutable `AnalyzerDescriptor` must declare a nonempty producer namespace and semantic version. Both values must match the event. `AnalyzerResult.input_read_set` must contain at least one complete, unique typed partition; exact hypothesis identities may supplement those partition reads. The scheduler must recompute the canonical fingerprint and require the event's `read_set_fingerprint` to match. Registry registration rejects a descriptor that declares only one part of the producer namespace/version pair. A malformed or mismatched read set fails closed before any `SchedulerReport` is returned, so the coordinator cannot publish or retire prior producer outputs.

Coverage: `RuntimeInfrastructureTest.AnalyzerReadSetFingerprintIsCanonicalAndComplete`, `AnalysisSchedulerCarriesTypedHypothesisPublication`, `AnalysisSchedulerUsesRegisteredProducerDescriptorSnapshot`, `AnalysisSchedulerRejectsForeignProducerPublication`, `AnalysisSchedulerRejectsProducerVersionMismatch`, `AnalysisSchedulerRejectsUnboundProducerReadSet`, `AnalysisSchedulerRequiresPartitionForCompletedProducerSet`, and `RuntimeInfrastructureTest.AnalyzerRegistryValidatesGraph` (the latter also checks incomplete producer metadata rejection). The focused runtime command and result are recorded in the [analyzer partition read-set task report](../../tasks/2026-10-07_12-37-26_analyzer-partition-readset.md).

The scheduler recomputes the aggregate digest from typed partition entries and rejects duplicate or incomplete declarations. It still trusts each partition's content token; provider-backed recomputation against the commit-time view, currentness checks, and stale retries remain unimplemented.

### INC-14: Analyzer completion and budget-incomplete output gate

`AnalyzerResult` must distinguish a complete output from a partial result and a run stopped by a resource budget. The scheduler may expose commands, affected entities, and typed hypothesis proposals only for complete results. Partial and budget-incomplete results must produce a diagnostic and must not expose a completed producer set, since omission from an incomplete scope cannot justify retiring the prior complete output. Cancellation remains an operation failure and is handled by the existing cancellation contract.

Coverage: `RuntimeInfrastructureTest.AnalysisSchedulerDiscardsIncompleteProducerOutputs` runs both partial and budget-incomplete scenarios and verifies ordinary commands and producer-set events are discarded. The focused runtime filter and result are recorded in the [partition freshness task report](../../tasks/2026-10-07_12-22-33_analyzer-partition-currentness.md).

This is a conservative all-output gate. It does not yet support marked monotonic partial deltas, report numeric budget counters, or validate typed read sets against current partitions and retry stale work.

### INC-15: Revision-pinned project query snapshots

Before analyzers start, the coordinator must capture one project query whose
ordinary model rows and hypothesis registry represent the same event revision.
Later projection commits must not change reads through that captured query. The
coordinator must reject a snapshot whose revision does not match the project
lifecycle revision instead of running against a mixed view.

Coverage: `RuntimeInfrastructureTest.ProjectQuerySnapshotPinsAllModelReadsToOneRevision`
captures a query after one listing event, commits a second instruction, and
checks that the captured query retains its original revision, instruction set,
and matching hypothesis-query revision while the live projection advances.

This pins the project query only. PE memory, Sleigh decoder state, commit-time
partition currentness, stale retries, and releasing the project mutation lock
remain pending. Typed partition tokens are covered by INC-16.

### INC-16: Canonical typed analyzer read sets

`AnalyzerResult` must declare exact immutable hypothesis identities and the
semantic partitions it read, using a stable partition kind, key, content token,
and completeness bit. A completed producer set must include at least one fully
enumerated partition; exact hypothesis identities may supplement that
collection dependency. The scheduler sorts hypothesis IDs and partition
entries into canonical order, rejects duplicate IDs/keys and incomplete
entries, and recomputes the versioned aggregate digest before it accepts the
producer-set event. Reordering the same reads must keep the digest stable;
changing a token or exact identity must change the digest. Any output also
needs at least one exact identity or partition read.

Coverage: `RuntimeInfrastructureTest.AnalyzerReadSetFingerprintIsCanonicalAndComplete`
checks partition and hypothesis ordering, content sensitivity, duplicates, and
incomplete reads; `AnalysisSchedulerRejectsUnboundProducerReadSet` verifies a
forged event token fails, while
`AnalysisSchedulerRequiresPartitionForCompletedProducerSet` ensures exact IDs
cannot stand in for a complete collection dependency.

This closes typed declaration and aggregate-digest consistency only. Providers
still supply their partition content tokens; comparison against the current
partition at commit time and a stale-work retry are separate pending cases.

### INC-17: Project-backed analyzer read-set currentness

Before publishing native scheduler output, the coordinator must re-resolve every
exact hypothesis identity and recompute supported partition tokens from one
fresh immutable hypothesis query at the project revision used for analysis.
Currentness must cover general subject membership and eligibility, plus the
complete function-body candidate set for one canonical resource/space/entry
subject. A missing identity or changed partition rejects the output as stale;
partition families without a provider-backed resolver fail closed. The
project mutation lock must remain held until memory, decoder, and all other
providers have snapshot/currentness semantics.

Coverage: `RuntimeInfrastructureTest.AnalyzerSubjectPartitionCurrentnessTracksMembershipAndEligibility`
checks added candidates and support changes;
`RuntimeInfrastructureTest.FunctionCandidatePartitionCurrentnessTracksCandidateMembership`
checks a newly added body alternative;
`RuntimeInfrastructureTest.AnalyzerReadSetCurrentnessRejectsUnsupportedPartitionFamily`
checks fail-closed provider behavior; and
`RuntimeInfrastructureTest.AnalysisSchedulerRejectsOutputWithoutTypedReadSet`
protects the scheduler boundary. `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField`
also verifies the built-in read-only entry check does not misreport unchanged
input entities as scheduler output.

This closes only currentness for hypothesis subjects and function-candidate
sets, plus exact identity existence checks. Struct-field, SameType, call-target,
project-model, artifact-memory, and decoder partitions still require provider
adapters. Stale work is rejected without automatic retry, and the project lock
is intentionally retained. Exact commands and results are in the
[currentness task report](../../tasks/2026-10-07_12-50-09_analyzer-readset-currentness.md).

### INC-18: Exact project-model row currentness

For bounded model reads, the analyzer must identify the exact function entry or
instruction address it queried. The stable key must be versioned, canonical,
space-aware, and length-framed. At publication, the coordinator must recompute a
content-derived token from the same fresh pinned project query used to validate
hypothesis reads. The token must distinguish an absent row from a present row,
include all query-visible row fields, and remain unchanged after unrelated model
commits. A malformed key, mismatched provider row, oversized row, or provider
without an exact-row implementation must reject currentness. The project
mutation lock remains held until external memory and decoder providers also
have currentness/snapshot semantics.

Coverage: `RuntimeInfrastructureTest.ProjectModelFunctionPartitionTracksExactRowAndIgnoresUnrelatedRows`
checks absent-to-present and function-content staleness, unrelated instruction
changes, and pinned-query stability;
`RuntimeInfrastructureTest.ProjectModelInstructionPartitionTracksExactRowContent`
checks exact-address negative reads, unrelated address isolation, and content
changes; `RuntimeInfrastructureTest.ProjectModelPartitionKeysAreVersionedAndCanonical`
checks round-trip and malformed non-canonical keys. The same focused runtime
filter reruns hypothesis-subject, function-candidate, and unsupported-family
currentness regressions. The complete row serialization is bounded to 256 KiB.

This supports only exact function-entry and exact instruction-address rows.
Whole-project/range enumeration, struct-field, SameType, call-target,
artifact-memory, and decoder partitions remain fail-closed. Automatic stale
retry, unlock/relock, and per-analyzer input materialization remain open; see
[progress checkpoint 51](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#51-exact-project-model-row-currentness-2026-10-07).

### INC-19: Struct-field read currentness

The analyzer must declare StructField reads with a canonical, versioned key
that preserves the exact type occurrence, ABI endpoint, or graph-local DFG
value; requested scope and context; context-composition flag; and traversal
budgets. Page offset and size must not change the logical partition identity.
At publication, currentness must rerun the bounded query against the same pinned
hypothesis view used for other hypothesis dependencies.

Two token contracts are supported. A `struct_field_enumeration` partition
uses the membership-only enumeration fingerprint: support recipe or route
changes do not stale it, while eligible field addition/removal does. A
`struct_field_query` partition uses the full read-set fingerprint and must
also stale when active field supports or SameType proof routes change. Missing
tokens, malformed/non-canonical keys, mismatched query pages, or incomplete
and over-budget traversals must fail closed.

Coverage:

- `RuntimeInfrastructureTest.StructFieldPartitionKeysRoundTripTargetsAndIgnorePagination` checks all target variants, exact query options, canonical decoding, and page independence.
- `RuntimeInfrastructureTest.StructFieldPartitionCurrentnessTracksMembershipAndProofChanges` checks support-only changes, field membership changes, and both fingerprint modes.
- `RuntimeInfrastructureTest.StructFieldPartitionCurrentnessRejectsIncompleteTraversal` checks that a SameType traversal stopped by its state budget cannot provide currentness.

This closes StructField currentness only. SameType component, call-target,
artifact memory, decoder configuration, broad model enumeration, stale retry,
per-analyzer input materialization, and project-lock release remain separate
acceptance work. See [progress checkpoint 52](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#52-struct-field-read-currentness-2026-10-07).

### INC-20: SameType component read currentness

An analyzer reading a SameType component must declare a canonical, versioned
partition key containing the exact source type occurrence and interpretation
level, requested scope/context, context-composition mode, and traversal state
and route budgets. At publication, the coordinator must rerun the same query
from the same pinned hypothesis view and hash the deterministic reachable
occurrences plus each ordered proof route, including relation identities,
relation contexts, guards, and precision. A redundant support recipe for an
already supported relation does not change the semantic component token; a new
reachable route or lost final support does. Malformed results and incomplete
or over-budget traversals fail closed.

Coverage:

- `RuntimeInfrastructureTest.SameTypePartitionKeysRoundTripExactQueryInputs` checks canonical encoding and retention of every query option.
- `RuntimeInfrastructureTest.SameTypePartitionCurrentnessTracksComponentRoutesAndSupport` verifies alternate support for an existing proposition preserves currentness, added/removed routes invalidate the prior read set, and withdrawing final support removes the reachable relation.
- `RuntimeInfrastructureTest.SameTypePartitionCurrentnessRejectsIncompleteTraversal` verifies state-limited traversal cannot produce a token.

This closes SameType component currentness only. Call-target, artifact-memory,
decoder, broad model enumeration, stale retry, per-analyzer input
materialization, WorkKey scheduling, and project-lock release remain open. See
[progress checkpoint 53](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#53-same-type-component-read-currentness-2026-10-07).

### INC-21: Call-target set currentness

An analyzer that reads all direct target interpretations for one callsite must
declare a canonical, versioned partition key containing the exact shared
callsite subject and non-empty applicability scope. At publication, currentness
must enumerate the complete exact-kind/exact-scope candidate set on the same
pinned query, across bounded pages, and hash each immutable identity and
grounded eligibility. Extra proof recipes for a candidate that stays eligible
must preserve the token; target addition, support loss, or reactivation must
invalidate the old token. Scope and kind filters must remain identical across
every page. Missing keys/tokens, malformed page shape/order, changed totals,
and incomplete or over-budget traversal fail closed.

Coverage:

- `RuntimeInfrastructureTest.CallTargetPartitionKeysRoundTripExactSubjectAndScope` checks canonical key round-trip, exact scope isolation, malformed keys, and required fields.
- `RuntimeInfrastructureTest.CallTargetPartitionCurrentnessRetainsScopeAcrossPages` returns 65 requested-scope candidates and one same-subject out-of-scope candidate; it requires the resolver to retain the exact scope on page two.
- `ProjectRuntimeTest.DirectCallTargetsPreserveBodyAmbiguityAndRejectForgedGraphBindings` publishes 65 same-entry target alternatives, forcing a second page; verifies replay stability, a distinct token for another scope, stability after an independent proof recipe, currentness loss after one target's final support is withdrawn, eligibility recovery under a fresh support activation, and set growth after a new body candidate is published.

This closes CallTarget set currentness only. Broad project-model enumeration,
artifact-memory and decoder providers, stale retry, per-analyzer input
materialization, WorkKey scheduling, and safe project-lock release remain open.

### INC-22: Whole project-model collection currentness

An analyzer that reads a complete query collection must declare a canonical,
versioned collection key. Currentness must recompute the complete normalized
collection from the same pinned project query and hash both membership and all
query-visible row fields. Supported collections are functions, instructions,
data objects, symbols, memory regions, data types, and generated type-file
bindings. Tokens must not include the global project revision, so an unrelated
collection update preserves currentness. Empty or duplicate row identities,
malformed keys, rows above 256 KiB, more than 4,096 rows, or more than 16 MiB of
canonical collection bytes fail closed. Range-scoped instruction/reference
reads remain a separate partition contract.

Coverage:

- `RuntimeInfrastructureTest.ProjectModelEnumerationKeysAreVersionedAndCanonical` checks every supported collection kind and rejects malformed, non-canonical, and unsupported keys.
- `RuntimeInfrastructureTest.ProjectModelEnumerationTracksMembershipAndScopedRowChanges` checks collection additions, stable pinned empty snapshots, unrelated collection isolation, function and symbol edits, and type removal cascading into generated-file membership.
- `RuntimeInfrastructureTest.ProjectModelEnumerationRejectsOverBudgetCollectionsAndRows` checks the 4,096-row, 256 KiB row, and 16 MiB aggregate limits.
- `RuntimeInfrastructureTest.ProjectModelEnumerationPagesAreStableAndBounded` checks a 130-row collection across 64-row pages and verifies the fingerprint consumes every page.
- `RuntimeInfrastructureTest.ProjectModelEnumerationPageValidatorRejectsMalformedResponses` checks page kind, offset, stable total, row variant, completeness, and page-limit validation.

The software-model provider returns stable 64-row pages and copies only the
requested slice for map-backed collections. Function-body overlay paging uses
a bounded registry-work estimate and fails closed when it exceeds 4,096 items.
The fingerprint validates page metadata and enforces the existing row/count/
aggregate-byte limits. `pinned_snapshot()` still clones the full model and
registry, so paging removes per-fingerprint whole-collection vector copies but
does not make snapshot capture lazy. Range-specific `instructions_in` or
`references_from` keys, artifact-memory/decoder snapshots, stale retries,
per-analyzer input materialization, WorkKey scheduling, and safe lock release
remain open.

### INC-23: Range-scoped project-model currentness

Analyzer reads through `instructions_in(ranges)` and `references_from(address)`
need their own canonical partition keys. Range keys preserve the normalized
address-space-aware inclusive ranges; reference keys preserve one exact source
address. The pinned project-query provider exposes bounded 64-row pages with a
4,096-row cap. Fingerprints include the full query key and every query-visible
row field, reject changing totals, wrong row variants, out-of-scope rows,
duplicate identities, oversized rows, and aggregate byte overflow, and remain
stable after unrelated model updates.

Coverage:

- `RuntimeInfrastructureTest.ProjectModelScopedPartitionKeysRoundTripAndRejectAliases` checks exact normalized range/source keys and malformed aliases.
- `RuntimeInfrastructureTest.ProjectModelInstructionRangeTracksMembershipContentAndIsolation` checks negative-read invalidation, instruction additions/edits, unrelated-address stability, and that an empty-range page/fingerprint remains empty after an unrelated listing update.
- `RuntimeInfrastructureTest.ProjectModelInstructionRangePagesAreBoundedAndValidated` crosses the 64-row boundary and rejects changed totals.
- `RuntimeInfrastructureTest.ProjectModelScopedPartitionPagesRejectOversizedQueries` verifies that both instruction-range and reference-source providers reject 4,097 matching rows before returning a partial page.
- `RuntimeInfrastructureTest.ProjectModelReferencesFromCurrentnessIsAddressScoped` checks exact-source keys, empty negative currentness, malformed row variants, and populated page slicing through a synthetic `QueryContext`.

The production software-model reducer currently has no reference-state event
writer; therefore, populated reference currentness is not yet verifiable via
committed events. Its read contract and provider/fingerprint path are in place,
but this specific producer-side integration remains open. Artifact-memory and
decoder providers, stale retry, per-analyzer `AnalyzerInput`, WorkKey
scheduling, and safe project-lock release also remain open.

Final validation for this checkpoint: the five range-scoped GoogleTests pass,
including empty-range page/fingerprint coverage, and `build.bat runtime --test`
passes the complete runtime test suite. `clang-tidy` remains unable to parse two
unrelated MSVC module/map files in each of the core and runtime wrappers; see
the execution report for exact diagnostics.

The broader `build.bat all --test` build completed on an incremental retry, but
CTest reported 57/59 targets passing. The failures were `core_domain_tests`
(one stale HYP-GRAPH-ID-01 golden-report expectation) and
`recode_runtime_rpc_tests` (eight source-map, prototype, type-rendering, and
analyzer-fixture failures). These are outside INC-23 and were not changed while
the user has asked to pause before the next integration-plan item. Exact test
names and evidence are in the [checkpoint execution report](../../tasks/2026-10-07_15-15-09_range-read-currentness.md). Focused reruns of the one
core failure and eight RPC failures reproduced all nine; the RPC filter took
941 seconds. No full test suite was rerun after the user's instruction.

## Native input-currentness integration checkpoints (2026-10-09)

### INC-24: Artifact and decoder input partitions

Bind artifact-content currentness to the exact source-byte SHA-256 and bounded
loader/mapping metadata. Bind decoder configuration to language/compiler
selection, exact compiled SLA bytes, and a versioned adapter identity. These
providers must fail closed when their content identity cannot be established.
The service obtains its token from the loaded runtime, whose shared-cache key
includes the exact SLA digest. A same-size rewrite with a restored timestamp
must not reuse prior decoder tables.

Coverage:

- `RuntimeExternalInputCurrentnessTest.ArtifactAndDecoderChangesInvalidateAnalyzerOutput` verifies content and rule changes invalidate output.
- `RuntimeExternalInputCurrentnessTest.CaptureRequiresVerifiedResourceAndRejectsMalformedScope` verifies missing digest and malformed key rejection.
- `PeLoaderServiceMemoryIdentity.FingerprintsSourceBytesAndMappingDeterministically` checks deterministic artifact identity.
- `SleighServiceConfiguration.FingerprintTracksCompiledLanguageBytesWithoutUsingPath` distinguishes x86-64 and ARM compiled specifications.
- `SleighServiceConfiguration.RuntimeCacheRejectsChangedBytesWithRestoredTimestamp` verifies the native runtime cache cannot alias changed SLA bytes by path/size/timestamp metadata.

Focused validation passed with `build.bat core --test
--gtest_filter=HypothesisIdentity.Sha256DigestMatchesKnownVectors`,
`build.bat pe --test --gtest_filter=PeLoaderServiceMemoryIdentity.*`,
`build.bat sleigh --test --gtest_filter=SleighServiceConfiguration.*`, and
`build.bat runtime --test
--gtest_filter=RuntimeExternalInputCurrentnessTest.*`. No full suite was run for
this checkpoint.

### INC-25: Owning AnalyzerInput and reusable WorkKey

Materialize each descriptor's complete declared partition before invoking its
analyzer. Whole project-model collections are provided as validated owned pages
within the shared row/byte caps. WorkKey binds analyzer identity and semantic
version, exact project/entity/range scope, project identity, and complete input
fingerprints. It excludes trigger payloads and global revision because those
select scheduling but are not semantic inputs for opted-in reusable analyzers.
Only complete, output-free, diagnostic-free results with no dynamic or
unkeyed dependencies enter the 256-entry in-memory cache. Mutation commands,
typed hypothesis proposals, and partial results are never reused.

`AnalysisSchedulerInputContract.MaterializesAndReusesExactReadOnlyWorkKeys`
checks owned function/instruction pages, cache reuse across a changed trigger,
and a cache miss after the declared function collection changes. The focused
`build.bat runtime --test
--gtest_filter=AnalysisSchedulerInputContract.*` passed.

### INC-26: Unlocked scheduler execution and stale-input retry

The project commit lane is released only while native scheduler work runs.
After reacquisition, the coordinator validates complete output read sets
against a fresh pinned query and retries the full native scheduler pass at most
twice with refreshed event history when a declared partition changed. The
project integration case
`AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges`
injects a committed function addition in the unlocked callback, verifies the
first attempt sees zero functions, and verifies the retry sees the new row
before publication. The focused `build.bat project --test
--gtest_filter=AnalysisCoordinatorRetry.*` passed.

Current limitations: stale retry reruns the complete native scheduler pass,
not only the affected work item; the compatibility legacy profile still runs
under the commit lane; durable result caching and general output-bearing
WorkKey coalescing are not implemented. A subsequent INC-27 checkpoint adds
bounded in-flight coalescing only for explicitly reusable read-only work. The
end-of-slice `build.bat all --test` passed 59/59 targets before that subsequent
change; the overall task still reserves another full pass until its remaining
implementation work is complete.

### INC-27: In-flight coalescing for reusable read-only work

Concurrent scheduler invocations that materialize the same versioned WorkKey
may share one active execution only when the descriptor explicitly opts into
the complete pure read-only contract. A follower reuses the result only after
the leader returns a complete result with the exact declared read set and no
outputs or diagnostics. Cancellation belongs to each caller: cancelling a
follower abandons its wait without cancelling the leader. If the leader fails,
is cancelled, or returns an ineligible result, its slot is removed and a
follower retries independently. The active-key table has a fixed 256-key cap;
existing bounded worker submission remains responsible for queue backpressure.
Output-producing analyzers are not coalesced.

`AnalysisSchedulerInputContract.CoalescesConcurrentIdenticalReadOnlyWork`
holds one result pending while a second scheduler runs, then verifies one
underlying analyzer invocation, one coalesced report, and no completed-cache
hit. `RetriesAfterFailedInFlightReadOnlyWork` verifies a failed leader does
not become a cache entry and a follower runs again. The cancellation case
verifies that a follower exits its wait while the independent leader remains
active. `cmd /c build.bat runtime --test
--gtest_filter=AnalysisSchedulerInputContract.*` passed all four selected
GoogleTests in the runtime CTest target. Diagnostics/output rejection and
leader-side cancellation still lack a focused regression.

### INC-28: Listing-derived reference materialization

The projection must populate direct call/jump and fallthrough references from committed listing events, replace only the generated control-flow rows for an edited source, and reconstruct the same query result and content token during replay. Analyzer-discovered data/scalar references remain a separate producer contract.

Coverage:

- SoftwareModelReferenceProjection.ListingFlowReferencesUpdateAndReplayDeterministically checks conditional and unconditional branch/call mappings, fallthrough address calculation, source-local replacement, unaffected references from another source, duplicate event replay, changed populated references_from currentness, and an identical fingerprint after rebuild.
- cmd /c build.bat project --clean --test --gtest_filter=SoftwareModelReferenceProjection.* passed the new case after the project-test target graph changed. The incremental rerun after adding reference-fingerprint assertions also passed.

This checkpoint closes listing-derived control-flow references only. Data/scalar operand references still have no committed producer path; generated-reference coverage is therefore partial.
### INC-29: Unlocked legacy compatibility analysis

Legacy compatibility analysis must run outside the ProjectSession commit lane while retaining the immutable hypothesis view selected for that run. Since legacy producers do not yet declare typed read sets, the coordinator must capture the input revision and reject combined results if any project commit changes the global revision before legacy analysis returns. It must also discard results after project close or operation cancellation, contain adapter exceptions, and leave the project retryable. Concurrent analyze calls through ProjectSession must not overlap.

Coverage:

- AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges verifies native stale-input retry, a commit in the compatibility unlocked window, exact-revision rejection, and that the stale second run does not call the publication callback.
- cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.* passed; CTest reported 1/1 target and 8.99 seconds total test time.

This is a conservative global-revision fence. It does not yet allow unrelated commits through typed partition currentness or retry only the stale legacy analyzer. The ProjectSession overlapping-analyze guard is not yet covered by a session-level concurrency test.

### INC-30: Native scheduler producer-set publication through the coordinator

A native analyzer may emit completed producer output only after it finishes a complete scope. Its result must carry the canonical fingerprint of its complete typed read set. Scheduler validation binds that output to the descriptor's producer namespace/version, the coordinator rechecks the partitions after the commit lane is reacquired, and only then may the typed records and producer set enter the mixed durable publication. The completed set itself activates its output tags; the batch must not separately activate a new producer-owned tag.

Coverage:

- `AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges` emits a record, recipe, and producer set from a descriptor-aware native analyzer. A concurrent native-window function change forces retry; only the retried set publishes. A second result becomes stale during legacy work and is discarded. A later current run replaces the same producer/scope, then replay reconstructs one active output.
- `cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.*` passed; one project CTest target completed in 8.54 seconds.

This closes a tested scheduler-to-coordinator typed publication path. It does not make any production native analyzer produce semantic hypothesis sets, schedule work after arbitrary post-commit deltas, or resolve the session-level overlapping-analyze test gap.

### INC-31: Selected aggregate materialization into canonical types

An explicitly grouped aggregate candidate must materialize through the existing canonical type and generated-source services. The caller supplies object size/alignment and an explicit strategy for unknown meanings. Immediately before publication the service rechecks every selected member against current producer support; complete candidates additionally retain known-field enumeration freshness. Materialization uses the latest pinned project revision after successful revalidation, and a stale selected member rejects the request.

Coverage:

- `TypeAggregateMaterializer.*` covers explicit layouts, byte-storage fallback, union construction, invalid extents/alignment, ungrouped overlap, and unsupported or ambiguous type selection.
- `ProjectRuntimeTest.SelectedAggregateMaterializesAtomicCanonicalTypesAndReplays` covers safe materialization after an unrelated intervening type commit, currentness loss after selected support withdrawal, conflict on stale retry, and reconstruction of the canonical type graph after event replay.
- `BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` carries a real same-offset native union candidate across currentness and materialization RPCs. It verifies canonical struct/union reads, the generated C++ header and size assertion, byte storage for unbound meanings, and an idempotent retry.
- `HypothesisListViewer` exposes the user size/alignment, type-choice/byte-fallback, and explicit union-group selections. The viewer obtains fresh aggregate currentness inside the same operation immediately before the write RPC.
- Focused validation passed: `cmd /c build.bat core --test --gtest_filter=TypeAggregateMaterializer.*`; `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.SelectedAggregateMaterializesAtomicCanonicalTypesAndReplays`; the RPC filter above; contract/webview/extension typechecks and focused client/viewer tests.

The first RPC rerun with generated-header assertions failed because the test kept its `ifstream` open while the idempotent retry attempted to replace a read-only header on Windows. The test now closes the stream before retrying; the same focused RPC command then passed. No source publication change was needed.

This makes explicit aggregate materialization usable end to end, but still does not derive trustworthy extent/alignment or infer vector-span semantics. Current project-wide field revalidation is bounded and can report unavailable when its 4,096-candidate cap is exceeded. Production semantic analyzer output, post-commit scheduling, remaining F00-F28 acceptance, broad replay/frontend/scale validation, and the final full suite remain open.

### INC-32: Typed input currentness for promoted legacy profiles

Promoted compatibility work must identify the exact PE and compiled SLA bytes it used, express those dependencies with the canonical analyzer read-set fingerprint, and validate them against a fresh project query plus the immutable session providers before any legacy output is merged for publication. Candidate producer semantics must change when the effective analyzer options, completed analyzer registry, or loaded decoder semantics change. Replacing the on-disk PE after the session has loaded it must fail closed without publishing a candidate set.

Coverage:

- `AnalysisContextDecoderIdentity.UsesLoadedSpecificationFingerprint` verifies the context provenance equals the exact compiled-byte fingerprint retained by its loaded Sleigh runtime.
- `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` checks the durable completed set uses `analyzer-readset-sha256-v1` and `legacy-candidate-profile.v2` after successful complete analysis.
- `ProjectRuntimeTest.LegacyCandidatePromotionRejectsReplacedPrimaryArtifact` replaces the path contents after project load and expects a conflict with no producer activation.
- `cmd /c build.bat analyzer --test --gtest_filter=AnalysisContextDecoderIdentity.*` passed; CTest reported 31/31 analyzer targets under the GoogleTest filter, with the focused case selected.
- `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` passed after temporarily normalizing only its CRLF golden to LF; the original golden bytes were restored and verified exactly afterward. `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.LegacyCandidatePromotionRejectsReplacedPrimaryArtifact` passed without golden handling.

The adapter currently declares primary PE and Sleigh decoder partitions for a whole promoted profile. Optional PDB/data-archive contents are not separate typed partitions, analyzers do not yet declare individual read sets, and the whole-revision fence remains. Therefore this does not close complete external-input closure or selective legacy retry. Record the narrower scope in the integration plan and progress report; do not describe it as per-analyzer currentness.

### INC-33: Post-commit native delta scheduling

**Contract.** After project recovery and compatibility migration, the session subscribes to project events through a stable trigger index built from registered analyzer descriptors. Matching committed envelopes enter a bounded mailbox and schedule at most one native-only drain. Unrelated events and automatic run-state events do not start analysis. Deltas are coalesced in causal order, retried by the coordinator when declared inputs become stale, and drained through at most eight waves per worker task. Queue pressure must not block the project commit lane; the worker pool accepts one bounded deferred lane and promotes accepted work as main-queue capacity opens. Failed wave causes remain queued for an external trigger/manual retry, and a failed wave is not spun again unless a newer matching trigger arrived during execution.

**Coverage.** `ProjectRuntimeTest.CommittedTriggerEventsScheduleNativeDeltaAnalysisOnly` verifies unrelated-event filtering, automatic launch after PE load, paired run-state events, and no self-trigger loop. `RuntimeInfrastructureTest.WorkerPoolPromotesDeferredSubmissionWhenQueueCapacityOpens` verifies deferred submission under a saturated primary queue. `RuntimeInfrastructureTest.EventLogTailReadReturnsOnlyTheRequestedProjectSuffix` verifies sequence-indexed tail reads still project-filter interleaved global history. `AnalysisCoordinatorRetry.*` preserves the manual full-history legacy path and native stale-input retry behavior.

**Limits.** The current production descriptor is read-only entry materialization; semantic graph/field producers still run through the explicit native graph-publisher hook, and legacy compatibility output is excluded from automatic deltas. If both bounded worker lanes are saturated, matching work remains retained in session memory and retries on a later matching commit or successful manual full run. This checkpoint does not satisfy production native producer-set migration or the broader F00-F28 acceptance catalogue.

### INC-34: Durable analyzer-reference set publication

A successful complete promoted legacy profile publishes one bounded event
containing the complete analyzer-owned reference output for one resource and
producer. The payload preserves stable row IDs/provenance, kind, access
direction, operand/stack/flow metadata, semantic profile version, and the
fingerprint of exact PE/Sleigh input bytes. A complete empty set replaces only
that scope with zero rows. Failed, incomplete, or caller-selected profiles
must not claim a complete replacement.

**Coverage.**

- `SoftwareModelReferenceProjection.AnalyzerReferenceSetsReplaceReplayAndFingerprintExactRows` verifies two resource scopes, data/scalar facts, access direction, preservation of listing rows, exact owner replacement, empty-set withdrawal, currentness change, replay stability, duplicate application, and malformed-payload fail-closed behavior.
- `RuntimeInfrastructureTest.AnalyzerReferenceSetsMigrateAndMaterializeInSqlite` creates the legacy four-column table, checks additive migration, bounded history presentation, materialized rows, atomic replacement, and empty-scope deletion.
- `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` verifies that a real complete no-PDB PE profile emits query-visible data/scalar references with typed input identity and that a selected partial profile leaves that completed set unchanged.

The focused `runtime` and two `project` filters passed. Native scheduler-owned
reference producers, PDB/data-archive input partitions, per-analyzer legacy
read sets, and selective stale retries remain separate work.

### INC-35: Optional external-file currentness for legacy profiles

An external file explicitly consumed by promoted compatibility analysis must
enter its typed read set using a stable artifact-relative identity, exact byte
count, and full SHA-256. The default profile captures an adjacent PDB when it
enables PDB Universal; selected profiles capture their configured PDB and
explicit data archives only when the consuming analyzer is enabled. The
machine-specific path is runtime-only. The adapter must run against a private
copy matching the captured hash, and publication-time currentness must reject
when the source file disappears or changes while work is in flight.

Coverage:

- `RuntimeExternalInputCurrentnessTest.ExternalFileCurrentnessTracksExactBytesAndAvailability` verifies the captured resource is current, that a same-size byte rewrite conflicts, and that a missing file conflicts.
- `ProjectRuntimeTest.OptionalPdbBytesChangeDurableLegacyReadSetAndCleanupStaging` runs one complete profile without a PDB, adds a valid fixture PDB beside a copied PE, runs the profile again, checks the durable reference-set read fingerprint changes, and verifies the copied input was not altered and the temporary staged copy was removed.
- `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` remains a no-PDB regression proving the ordinary complete profile and later selected subset still publish/preserve candidate and reference sets.
- Focused checks passed: `cmd /c build.bat runtime --test --gtest_filter=RuntimeExternalInputCurrentnessTest.*`, `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField`, and `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.OptionalPdbBytesChangeDurableLegacyReadSetAndCleanupStaging`.

This closes content binding for enabled adjacent/configured PDB inputs and
caller-configured data-archive files. It does not establish that PDB CodeView
GUID/signature/age matches the PE, track installed/default FID databases,
pattern/model/no-return files, or source-language archive discovery, split the
combined legacy run into per-analyzer read sets, selectively retry stale
legacy work, or schedule legacy refreshes automatically. Those remain explicit
limitations rather than equivalent coverage.

### INC-36: Bounded full-profile restart after stale compatibility inputs

If compatibility analysis returns after the project revision changes, or its
typed artifact/decoder read set no longer matches current inputs, mark the
incomplete run `superseded` and restart native plus compatibility analysis
from a fresh full-history snapshot. Do not combine native output from an older
trigger epoch with refreshed legacy output. Adapter-reported conflicts use the
same path. Permit at most two restarts; after that return a conflict and leave
the stale run explicitly superseded. Cancellation, closure, and malformed
read-set errors continue to fail without retry.

**Coverage.** `AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges`
injects a function commit in the native window to prove typed native stale
retry, then injects another function during unlocked compatibility analysis.
The second case now restarts the whole profile, reruns the native analyzer
with both functions, publishes once from the fresh run, and replays the final
producer set. A third call injects a new function during every legacy attempt,
checks that exactly two full retries occur, and verifies the third stale output
is rejected without changing the completed publication count. The final
`cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.*`
passed (one project CTest target, 8.31 seconds).

This checkpoint implements a bounded complete-profile retry, not selective
per-analyzer compatibility scheduling. It may repeat the full profile up to
two times when inputs churn; installed/default analyzer resource tracking and
the wider F00-F28, API, replay, frontend, and scale acceptance remain open.

### INC-37: Bind PDB application to the loaded PE CodeView identity

Before applying PDB names, functions, data, or bookmarks, require the selected
PDB to match a valid CodeView identity from the exact loaded PE. PDB Universal
compares RSDS GUID and age or NB10 timestamp signature and age against parsed
PDB identity. PDB MSDIA passes that PE identity to DIA's validated-load API and
must not create a session or enumerate symbols when validation fails. Missing,
malformed, unsupported, or mismatched identities fail closed because the
native flow has no interactive mismatch override.

Coverage:

- `PdbUniversal.RequiresExactRsdsGuidAndAgeMatch`, `PdbUniversal.RequiresExactNb10SignatureAndAgeMatch`, `PdbUniversal.RejectsMalformedAndUnsupportedCodeViewIdentity`, and `PdbUniversal.RejectsMismatchedPeCodeViewIdentityBeforeApplyingRecords` cover exact identity tuples, malformed/unsupported evidence, rejection, and no pre-validation mutation using the portable provider.
- `PdbMsdia.OpensThroughDiaProvider` checks a matching Windows PE/PDB fixture; `PdbMsdia.RejectsPdbForDifferentPeIdentity` checks rejection before enumeration. Each reports a skip only when the DIA COM class is not registered.
- Focused Universal validation passed all 10 selected GoogleTests. Focused MSDIA validation passed the platform-boundary case and skipped the matching/mismatch provider cases because this host returned `0x80040154` (DIA COM class not registered): `cmd /c services\analyzers\pdb_universal\build.bat --test --gtest_filter=PdbUniversal.*` and `cmd /c services\analyzers\pdb_msdia\build.bat --test --gtest_filter=PdbMsdia.*`.

The native mismatch behavior is intentionally stricter than Ghidra's legacy
interactive prompt. The raw PDB reader still does not apply general type,
signature, parameter, line, or local-variable records. This checkpoint also
does not track installed analyzer databases or split the compatibility run
into per-analyzer resources. Remaining F00-F28 behavior and broad replay,
RPC, frontend, and scale acceptance remain open.

### INC-38: Close durable analysis runs on post-start exits

Once `AnalysisRunStateChanged(started)` commits, every subsequent coordinator
exit must leave a terminal lifecycle event. `completed` and `superseded` are
written by normal paths; an RAII guard writes `failed` for other failures and
`cancelled` for cooperative cancellation or project closure. A fallback commit
failure is logged without replacing the original run error.

Coverage: `AnalysisCoordinatorRetry.FailedCompletionMarkerClosesStartedRun`
injects a conflict on the normal `completed` commit, then verifies the same
run's durable sequence is `started` then `failed`, the coordinator preserves
the injected conflict, and the project returns to `ready`.
`AnalysisCoordinatorRetry.ClosingProjectClosesStartedRunAsCancelled` requests
cancellation while the commit lane is unlocked and verifies the same run ends
in `cancelled` while the session retains its `closing` state. `ProjectSession::close`
now waits for the active coordinator before closing the journal and allows only
the cancelled terminal marker through its closing commit gate.
`cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.FailedCompletionMarkerClosesStartedRun`
passed during the first implementation pass. The final focused
`cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.*`
passed all selected cases; direct execution of the two new cases passed 2/2.

The test targets the completion-commit failure branch; a terminal-event store
failure is only logged because no durable fallback can be guaranteed when all
commits fail. A threaded session-close race test and the final all-mode suite
remain open.

### INC-39: Bind project analysis to exact primary PE bytes

Public project descriptors provide a PE path and may omit a source digest. The
PE loader must derive SHA-256 and byte size from the exact parser-owned bytes,
reject caller-supplied identity that disagrees, and return those facts in
`PeLoadResult.artifact`. Project loading must verify the second image-provider
open has the same identity before committing PE facts, then carry that identity
into the project input event and compatibility analysis.

Coverage: `PeLoaderServiceIdentity.DerivesMissingSourceIdentityFromExactPeBytes`
checks digest/size completion; `PeLoaderServiceIdentity.RejectsMismatchedCallerSuppliedSourceIdentity`
checks fail-closed caller metadata; and
`ProjectRuntimeTest.MissingPrimaryArtifactDigestIsBoundBeforeLegacyPromotion`
checks a path-only input reaches a successful complete profile and emits
candidate outputs under the content-addressed resource. The focused PE loader
identity filter and project test passed. A post-fix
`dev:extension:real:ready` run reached `analysisStatus=ready`; RPC confirmed the
project open and complete, and Tempo showed the initialize operation complete
before the project was closed. The selected operation's Loki query returned no
matching log rows.

This closes primary-file byte identity for normal path-only project opening. It
does not implement the remaining F00-F28 semantics, production native producer
migration, branch/history policy, or the final broad validation suite.

### INC-40: Resolve bounded constant indirect call targets end to end

For an exact same-site raw/High `CALLIND`, a bounded evaluator may resolve one
unique constant from supported High SSA expressions. The graph row keeps this
as `highConstantValue` evidence with no storage pieces and a decimal-safe
`resolvedConstantValue`; the frontend requires that value for this evidence
kind. A separate `CallTargetHypothesis.v1` relation is eligible only when the
raw call, validated graph summary, exact constant, and an already known
same-resource body candidate all agree. Unsupported or dynamic expressions,
ambiguity, graph mutation, and missing body candidates remain unresolved.

Coverage: `CallTargetHypothesis.ResolvesAndPersistsExactIndirectConstantTarget`
checks expression evaluation, DFG summary revalidation, codec round trip,
indirect payload validation, and conflicting-phi rejection.
`ProjectRuntimeTest.LateCalleeGraphPublicationCreatesTheExactAbiEndpoint`
exercises an indirect constant target through body publication, argument and
return endpoints, and replay eligibility. The RPC serializer case
`RuntimeRpcHighPcode.AbiHighCallTargetSerializerPreservesTargetOperandIdentity`
checks the decimal string and disjoint evidence/payload shapes. The production
graph-page integration
`BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts`
also passed after the shared broad-profile fixture excluded optional
`pdb-msdia`, whose DIA COM registration is covered by dedicated provider tests.
The integration test pins follow-up reads to the returned snapshot because a
post-publication project delta may advance the live revision without changing
graph identity. The frontend client contract test passed 36/36, its TypeScript
typecheck passed, and the focused late-callee project test passed. Core focused
tests passed. Full suites remain deferred to the final integration gate.

### INC-41: Durable endpoint-scoped array-member candidates

For a complete, exact ABI argument endpoint and a callee LOAD/STORE address
with an unscaled endpoint base plus one or more value-index terms, publish a
durable `ArrayFieldHypothesis.v1` on the stable pointee subject. Preserve the
exact endpoint context, pointer and access widths, nonnegative base byte
displacement, canonical signed strides, and unknown extents. Every access is
an independent support recipe. Candidate and recipe payloads must be
re-derived from the exact endpoint and retained DFG before append, store
insertion, and replay. Invalid offsets and missing SameType premises must not
advance the project revision; withdrawing one support must retain eligibility
while another remains, and reopen must restore support state.

Coverage: `ArrayFieldHypothesis.*` exercises the codec, signed and
multi-dimensional normalization, unknown extents, record identity and forged
subject rejection, plus graph-based candidate/recipe validation. The focused
project regression `ProjectRuntimeTest.LateCalleeGraphPublicationCreatesTheExactAbiEndpoint`
now uses two LOADs at `p + 0x20 + i * 4`, verifies one candidate with two
independent recipes, rejects a forged byte offset and missing SameType premise
before append, withdraws each support independently, confirms another caller
gets a distinct call context, and reopens the project to verify replay.
`cmd /c build.bat core --test
--gtest_filter=ArrayFieldHypothesis.*:AbiCallEndpointArrayField.*` and
`cmd /c build.bat project --test
--gtest_filter=ProjectRuntimeTest.LateCalleeGraphPublicationCreatesTheExactAbiEndpoint`
passed after two stale-count assertion corrections.

The durable rows are queryable by the existing generic candidate API, but the
Hypothesis List has not yet loaded or rendered those rows. Function-entry-only
array producers, scale-one and pointer-width mismatch cases, path-sensitive
index evidence, guarded branches, and independently justified extents remain
open. This checkpoint adds endpoint-scoped durability; it does not treat an
unknown extent as an inferred array bound or materialize an aggregate layout.

### INC-42: Query and display durable endpoint array candidates

Once an endpoint candidate and its support recipes are durably published,
`hypothesis/endpoint/array-fields` must rederive only candidates matching the
requested endpoint and DFG, return them on a bounded pinned page, and preserve
full-width signed offsets/strides through decimal strings. The Hypothesis List
must load those pages from the same snapshot as access evidence, show eligible
and inactive candidates with dimensions and unknown extents, and navigate to
the exact support operations. A truncated page/scan must not be presented as a
complete list or as a complete empty result.

Coverage added: the route rejects malformed endpoint IDs and out-of-range page
arguments in `BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts`. The production
`BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` fixture
also returns its persisted array row from the positive RPC route and verifies
two exact endpoint-rooted LOAD/STORE sites, residual SSA index terms with an
exact coefficient of four, pointer/access widths, unknown extent, and two
independent support recipes. The core/project tests cover forged-record
rejection and replay. Frontend `hypothesisListNavigation`, `hypothesisListViewer`,
and `rpcClient` focused tests passed 47/47; contracts build and webview
typecheck passed.

### INC-43: Preserve exact strides through opaque widened SSA indexes

An affine address may contain a `residual` SSA atom when High P-Code has a
width-changing cast or another unsupported index producer. If the address
normalizer still proves the outer modular coefficient, retain that coefficient
as a possible byte stride while keeping the atom meaning and any displacement
inside it unknown. Continue to require one exact unscaled endpoint base,
complete endpoint/access evidence, matching pointer width, and the pointee
SameType premise. Do not recover a byte offset from a constant folded into an
opaque term or infer an extent or element type.

`AbiCallEndpointArrayField.DerivesSingleAndMultipleIndexCandidates` constructs
an `INT_SEXT`-defined index that remains residual under the current address
normalizer, then verifies a stride-four candidate and graph-rederived recipe.
The focused real RPC fixture produces the same residual shape from the native
compiler, persists the candidate, and returns it through
`hypothesis/endpoint/array-fields`. The safe displacement remains zero because
the source-level `+8` is inside the opaque index expression. Focused core and
RPC filters passed. Function-entry-only array publication, branch guards,
independently justified extents, and broader F00-F28 acceptance remain open.

### INC-44: Durable function-entry array candidates

For an uncalled function, a complete pointer-width ABI entry slot may be the
unscaled base of an indexed LOAD/STORE only when the exact access belongs to
the function-entry CFG block and the instruction lies in the retained body.
Persist the type-unknown candidate with exact body/DFG context, byte offset,
pointer/access widths, signed strides, and unknown extents. Give every access
an independent body+DFG recipe. Repeated raw-use rows for the same logical
profile/ordinal/value-class/storage slot must not erase a candidate; distinct
ABI profiles remain distinct alternatives. An unresolved rooted access,
incomplete evidence, forged subject or owner, or non-entry CFG operation must
not yield an unconditional partial candidate.

`FunctionEntryArrayField.DerivesAndRevalidatesAnExactEntrySlotCandidate`
checks the core rule, including exact entry-block restriction and alternate
ABI-profile interpretations. `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField`
decompiles an uncalled source-built F04 function, verifies durable publication,
independent LOAD/STORE support, and close/reopen replay. The production RPC
case `BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination`
checks that the function-scoped Hypothesis List returns the persisted row.
Focused frontend navigation, presentation, and viewer tests verify that the UI
shows the candidate's offset, widths, strides, unknown extent/type, eligibility,
and exact supporting operations; webview typecheck also passes.

Focused core, project, RPC, frontend, and typecheck runs passed. The first
project attempts produced no candidate because repeated raw-use observations
for one logical ABI slot were treated as distinct roots; grouping by the full
logical slot fixed it while retaining profile alternatives. The first frontend
test and typecheck runs exposed a summary variable placed inside an unrelated
effect; moving it into the component body fixed both. Branch/path guards beyond
the entry block, independently justified extents and element types, broader
F00-F28 acceptance, and the final full suite remain open.

### INC-45: Retain exact branch-path guards for function-entry arrays

An uncalled function's complete pointer-width ABI entry slot may support an
indexed LOAD/STORE outside the exact entry block when every relevant entry-to-
access route is fully enumerated and bounded, acyclic, and guarded only by
complete exact CBRANCH edges. Preserve each edge's normalized Boolean polarity
and combine edge conditions as AND along a route and OR across complete routes.
Store the canonical guard in version-2 `ArrayFieldHypothesis.v1` payloads;
keep the version-1 bytes and identity recipe unchanged for unguarded
entry-block rows. Each access still needs its own body+DFG recipe, and the
guard is an exact applicability condition rather than an inferred extent or
element type.

The producer fails closed for relevant unconditional/unknown edges, missing
or widened branch conditions, unsupported switch/goto/loop-exit edges,
reachable cycles/backedges, unreachable access blocks, or CFG/path/guard
resource limits; a partial inventory is never published. This deliberately
does not yet support path reasoning through unconditional transfers, joins
whose routes cannot be enumerated within the bound, loops, switches, or
independently justified extents/types.

`FunctionEntryArrayField.DerivesAndRevalidatesAnExactEntrySlotCandidate`
checks exact positive and inverse CBRANCH guards, recipe revalidation, and
unknown-polarity rejection. The source-built uncalled F04 project fixture now
performs indexed accesses under `index != 0U`; its focused project test checks
the persisted guarded payload and replay. The positive function-scoped RPC
case returns the candidate, while focused frontend presentation/viewer tests
disclose the exact captured-path applicability and retain operation
navigation. Core, project, RPC, frontend, and webview typecheck filters passed.

### INC-46: Exact native phi-origin struct fields

For one bounded function-entry diamond, derive a type-unknown fixed-width
`StructFieldHypothesis.v1` for each complete ABI pointer input to a native
two-input `MULTIEQUAL`. Keep the ordered phi operands, exact High-CFG
predecessor slots, ABI subjects, and exact CBRANCH guard paired; publish each
field only under its exact DFG-scoped condition context. The common field query
must return a guarded row only when that context is supplied, while the default
query excludes it. Publication, recipe validation, and replay must rederive the
same evidence. The RPC function list and Hypothesis List must retain and render
the guard and condition-context identities.

`AbiCallEndpointStructField.PreservesExactPhiOriginGuardsForEntryPointers`
checks real native-style `MULTIEQUAL` evidence, distinct subjects/inverse
guards, recipe revalidation, and a paired-graph mutation with missing branch
polarity that must produce no fields. The no-PDB F04 source-built project case
asserts the native DFG access is the exact phi output, records CFG/DFG route
correspondence in
[`runtime/project/tests/reports/f04-native-phi-field-origins.md`](../../runtime/project/tests/reports/f04-native-phi-field-origins.md),
queries with/without context, and verifies durable replay. The production RPC
list must return both guarded field rows with separate stable ABI subjects; the
viewer discloses exact applicability, guard ID, and context ID.

Focused validation passed: the core phi filter (1 CTest target, 0.19 seconds),
project publisher/replay filter (1 target, 16.93 seconds), RPC function-list
integration (3 selected CTest entries, 27.62 seconds total), 23 focused Webview
tests, and Webview typecheck. Full CFG/DFG integration outside this one-level
two-input phi shape remains open: nested phis, multi-block ambiguous routes,
loops, aliases, source type inference, and aggregate layout are not implied.

### INC-47: Public pinned common struct-field query

Expose the shared `IHypothesisQuery::struct_fields` path as a read-only
`hypothesis/struct-fields` RPC for stable type occurrences, supported ABI
endpoints, and exact DFG-local values. Preserve exact scope/context filters,
explicit context composition, bounded SameType traversal and result paging,
the snapshot lease, both independent completeness states/fingerprints, active
support recipes, and every ordered proof route with per-edge contexts and
guards. Keep full-width member offsets as decimal text and cap encoded pages at
1 MiB. The Hypothesis List may initiate and page this query from a selected
field's exact subject while retaining its guard and DFG context.

The native F04 integration must show a snapshot-sharing contextual RPC query
returns each guarded phi-origin field with its active recipe and route, and a
context-free query excludes those identities. Frontend extension/Webview DTO
validators must reject misaligned route contexts; the viewer must display the
query's fields and applicability facts. Existing core/runtime coverage remains
the source of bounded traversal, target validation, scope/context isolation,
route composition, read-set/enumeration fingerprint, and pagination semantics.

Focused validation passed. The production F04 RPC test queries both guarded
phi-origin rows by exact type occurrence on the function-list snapshot, checks
revision, snapshot ID, independent completeness flags/fingerprints, exact field
identity/guard/context, active support premises, and route, then verifies the
context-free query excludes each row. It also queries by the exact ABI endpoint
and by matching DFG nodes, and rejects a DFG target without `valueId` and a
page size above the public bound. The method metadata test confirms direct
dispatch registration and that the method remains read-only. The Webview
pagination test requests 33 rows in two pages and verifies snapshot continuity;
its RPC DTO test rejects misaligned route contexts. Focused results were 3/3
selected CTest entries (32.94 seconds CTest time), 43/43 Webview tests,
37/37 extension backend-client tests, contracts build, and both frontend
typechecks.

`BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination`
also decompiles the production F05 root/middle/leaf call chain. Strict RPC
querying excludes the leaf field across its second callsite; setting
`allowContextComposition=true` returns it on the same snapshot, with all four
relation IDs and their two ordered call contexts. The F05 body discovery uses
exact published endpoint evidence because workspace display names are missing
for two PE exports in this fixture.

The same production F05 RPC test also fetches its persisted field candidates
one per page across all offsets, requiring a stable snapshot ID and identical
page-independent read-set and enumeration fingerprints. This focused rerun
passed all three selected CTest entries (27.96 seconds total; the RPC
integration entry took 27.72 seconds; the wrapper took about 83.8 seconds).
`RuntimeRpcHypothesis.StructFieldPageRejectsEncodedResponseAboveOneMiB` seeds
256 supported persisted field rows sharing a valid 4096-byte type subject and
calls the production RPC service. The encoded response crosses the 1 MiB cap;
the handler must reject it with `-32002` and the byte-limit diagnostic. The
focused RPC build/test passed: the RPC CTest entry ran one GoogleTest case in
6.86 seconds; the three selected CTest entries took 7.27 seconds total, with
the two adjacent targets correctly running zero cases under the filter. The
wrapper took about 72.4 seconds including incremental build and setup. Broader
F00-F28 producer/UI integration remains outside this checkpoint.

### INC-48: Factor SameType routes before aggregate publication

The partial/complete aggregate publisher must preserve exact root/member
SameType proofs without multiplying one aggregate recipe by every combination
of per-member paths. A canonical unconditional pointee SameType certificate
represents each missing root/member proposition. Every independently
supported exact path is a separate sufficient derivation for that relation;
the aggregate recipe cites the relation once. Reuse already-supported direct
root/member propositions as bases to prevent cyclic certificates from the
symmetric SameType relation. Store and project publication preflight must
rederive the route certificate from its immutable premises and reject
disconnected endpoints, extra disconnected components, self edges,
duplicate edges, context guards, level mismatches, and scope mismatches.

Focused coverage passed:

- `ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays`
  retains two `root→Y` routes, rejects an aggregate recipe without route
  support, rejects a disconnected forged route without revision advance, and
  verifies idempotent publication plus replay. It withdraws one exact route
  activation and checks that the other keeps the aggregate eligible, while an
  older pinned view retains the activation it captured. After reopen it
  withdraws the final route, verifies the relation and aggregate become
  ineligible in current state, and checks the pinned reopened view remains
  eligible.
- `ProjectRuntimeTest.AggregateRouteProofsScaleWithoutRouteProductEnumeration`
  gives each of nine members two independent paths (512 possible combinations)
  and verifies two route derivations per relation but one aggregate recipe.
- `ProjectRuntimeTest.PartialAggregatePublisherCollectsAllFieldPages` verifies
  all 257 fields across the 256-row page boundary.
- `ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears` and
  `ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss`
  preserve enumeration freshness and final-support withdrawal behavior under
  the factored proof graph.

The combined focused command
`cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays:ProjectRuntimeTest.AggregateRouteProofsScaleWithoutRouteProductEnumeration:ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss:ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears:ProjectRuntimeTest.PartialAggregatePublisherCollectsAllFieldPages`
passed all five selected GoogleTests in one CTest target. F05 still needs a
native multi-caller aggregate fixture, incremental arrival/refresh coverage,
and explicit large-component bounds; this checkpoint does not close F05 as a
whole or claim full plan completion.

### INC-49: Native constructor aggregation through scaled High Pcode and omitted call arguments

Analyze the supplied stripped PE bytes without a PDB. At `0x140001FA0`, the
High `CALL` into `0x140001EB0` exposes only its target operand; recover the
complete Microsoft x64 raw call-boundary slot, relate the unchanged caller
formal to the call endpoint, and compose that caller-side SameType proof with
the callee-side pointer-use proof. Normalize `PTRADD(base, 1, 8)` and
`PTRADD(base, 2, 8)` to fixed byte fields at `+0x8` and `+0x10`, independently
of array-like rendering. Query those fields together with caller stores at
`+0x0` and `+0x18`, then publish one partial aggregate on the caller's stable
subject. Preserve exact member guards and contexts; never promote a guarded
member to unconditional membership.

`ProjectRuntimeTest.NativeConstructorsAggregateScaledFieldsWithoutPdb` checks
the no-PDB binary, missing High call arguments, endpoint evidence, both
SameType edges, all four exact field widths, ordered contextual routes, partial
aggregate publication, and currentness. `TypeAggregate.PartialLayoutPreservesExactGuardsAndRejectsUnsafeApplicability`,
`ProjectRuntimeTest.PartialAggregatePreservesExactGuardContext`, and the
Webview C-style preview test check that exact guard/context identities remain
visible and complete aggregates reject conditional fields. These tests do not
close `LAYOUT-05/06`: same-object discriminator identity, guard disjointness,
default routes, stale-load effects, and full conditional variants remain open.

Focused validation passed with the project filter selecting the constructor,
native F05/F10, guarded partial, and routed aggregate cases (one CTest target;
26.67 seconds); the eight-case core hypothesis/DFG filter (one CTest target;
0.08 seconds); the F01/F10 aggregate RPC integration filter (three CTest
entries; 5.39 seconds); 18/18 Hypothesis List Webview tests; and Webview
typecheck. This covers the native two-constructor route only. Multi-caller
aggregate collection/refresh, general guarded variant reasoning, and wider
F00-F28 plan acceptance remain open.
