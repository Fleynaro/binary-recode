# Global DFG Class Recovery

This document describes a test-only class-like layout recovery example built on the standalone Global DFG service. It follows the example implementation and its checked-in integration reports; it does not describe a production Global DFG feature, a source decompiler, or a promise of source-language class reconstruction.

## What the analyzer recovers

`GlobalDfgClassRecoveryAnalyzer` turns pointer-based Low P-code memory accesses into generic byte-range layouts. It can retain field offsets and widths, exact logical bit ranges inside wider memory containers, read/write counts, array strides, discriminator values, pointer paths, and provenance. It can group exact discriminator variants and link some nested pointer targets.

It does not infer names such as `Vehicle`, bit-field member names, source types, or C++ inheritance. Those names appear only in the integration test's independent source-model oracle. The analyzer receives caller-selected candidate roots and opaque family IDs; it does not search the whole program to discover object candidates by itself.

This is a test-only applied example. Its implementation is [`class_recovery.cppm`](class_recovery.cppm#L478), and its local request/result records live in [`class_recovery_contracts.cppm`](class_recovery_contracts.cppm#L14), outside the Core contract aggregate. It consumes the discriminator and caller-context query from the production Global DFG contract in [`global_dfg.cppm`](../../../../core/contracts/global_dfg.cppm#L707).

## Analysis flow

The recovery call has a deliberate two-pass shape. It first establishes discriminator facts for all candidates so candidate order cannot change constructor tagging. It then scans memory accesses and aggregates the resulting evidence.

```mermaid
flowchart TD
    A["Caller supplies function, base storage, byte range, and family ID"]
    B["Load immutable local graph revision"]
    C["Query local and caller discriminator evidence"]
    D["Collect discriminator facts across all candidates"]
    E["Scan candidate graph LOAD and STORE accesses"]
    F["Resolve address expression to root, offset, pointer path, or array stride"]
    G["Query transparent value flow from each rooted LOAD result"]
    H["Compose only exact payload bit-range mappings"]
    I["Attach local guard, tag, and operation provenance"]
    J["Rebase reads through proven self pointers"]
    K["Aggregate byte fields, packed ranges, and tag variants"]
    L["Group nested layouts by pointer path and identity evidence"]
    M["Return layouts, raw evidence, revisions, and incompleteness"]
    A --> B --> C --> D --> E --> F --> G --> H --> I --> J --> K --> L --> M
```

The candidate prepass and field scan live in [`recover`](class_recovery.cppm#L491). Discriminator facts are gathered before scanning candidate fields at [`class_recovery.cppm`](class_recovery.cppm#L582) and [`class_recovery.cppm`](class_recovery.cppm#L611). This pins each query to the loaded graph revision and checks that candidates use one call-target snapshot; a changed target snapshot is retained as incompleteness.

### Candidate input

Each [`GlobalDfgClassRecoveryCandidate`](class_recovery_contracts.cppm#L14) names:

- `family_id`: an opaque grouping key selected by the caller. Candidates with the same key contribute to one root family; the key itself has no source-language meaning.
- `function`: the function graph to inspect.
- `base_storage`: the exact machine storage slice representing the candidate object pointer in that graph.
- `first_field_offset` and `end_field_offset`: a signed, half-open byte range relative to that pointer.
- `graph_version`: optional revision pin that rejects stale graph identity.

For example, the integration fixture supplies several graph roots under `family-entity`, each using the receiver pointer and a range beginning at `0` and ending at `0x80`. It separately supplies `family-actor`, `family-camera`, and other candidate keys. The analyzer does not decide that two differently keyed roots are one object family.

The request policy bounds candidate count, retained/scanned memory evidence, pointer-load depth, and transparent value-flow query count. Its nested `GlobalDfgQueryPolicy` bounds each contextual and value-flow traversal. The contract defaults are documented in [`class_recovery_contracts.cppm`](class_recovery_contracts.cppm#L30).

### Turning a memory address into a field path

For each graph memory access, the analyzer tries to derive a candidate-relative address from its SSA definition tree. It follows exact `COPY`, constant `INT_ADD` and `INT_SUB`, a positive constant-scaled index, and pointer-valued `LOAD` operations. Constant displacements are sign-extended according to their Low P-code width and combined with overflow checks. Pointer loads consume the configured pointer-depth budget. The implementation is in [`resolve_address`](class_recovery.cppm#L307), with scaled-index recognition in [`scaled_index`](class_recovery.cppm#L232).

These shapes produce the following evidence:

| Low P-code address shape | Recovered evidence |
|---|---|
| `p + 0x20` | Root field at offset `0x20` |
| `LOAD(p + 0x10) + 0x20` | Field at offset `0x20` through pointer chain `[0x10]` |
| `p + 0x40 + index * 4` | Indexed field base offset `0x40`, index storage, and stride `4` |

The last form describes an element access. It does not prove the array length, source element type, or the name `samples`; those are oracle facts in the test report. A field range is retained only when its resolved offset is within the candidate's half-open scan interval. If a candidate-derived address depends on an unsupported expression, the result records incompleteness instead of inventing an offset. If the expression is unrelated to the candidate, it is skipped.

For a nested access such as `p->field_0x10->field_0x20`, the memory access belongs to the nested pointee, so the report represents it as pointer path `[0x10]` plus inner offset `0x20`. A deeper chain records each crossed pointer-field offset in order. The example contract exposes this path on each [`GlobalDfgClassFieldEvidence`](class_recovery_contracts.cppm#L42).

## Guards and discriminator variants

The example first asks `IGlobalDataFlowService::analyze_discriminator` for accesses whose guards identify a discriminator on the same machine-derived object. The query contract returns the guarded field access, discriminator offset/value, guard expression, same-object proof, whether evidence came from caller context, and operation/call-site provenance ([`global_dfg.cppm`](../../../../core/contracts/global_dfg.cppm#L707)). The production service handles local guards and supported incoming-call contexts in [`global_dfg_service.cppm`](../../src/global_dfg_service.cppm#L1683), including caller-to-callee object binding and guard compatibility ([`global_dfg_service.cppm`](../../src/global_dfg_service.cppm#L1821)).

For local evidence, an exact positive equality such as `p->type == 1` can tie a guarded access to discriminator offset `0x8`, value `1`. A branch sequence such as `p->type != 1` followed by `p->type == 2` is interpreted as a complete path predicate so the failed first test is not mistaken for the selected value. Stale tag loads, unsupported predicates, unresolved object bindings, residual call targets, and incomplete guards remain incomplete or unclassified rather than becoming a proof.

For a caller-context observation, the service must map the callee's object base back to the same caller storage that supplied the tag load. It considers the call guard, the target relation, tag memory access before the call, and compatibility with the callee-local guard. Definite contradictions are filtered; unresolved comparisons and incomplete target/context facts remain uncertain. The service-level discriminator result is evidence about shared machine layout and explicitly does not prove inheritance.

There is a precision caveat at this boundary: the discriminator contract retains the rendered guard and constant value but has no normalized comparison-kind field. The caller-context implementation scans equality, inequality, and signed/unsigned less-than comparisons, while class recovery later collects the returned same-object `discriminator_value` as a variant tag. The large fixture uses exact equality guards; callers handling `!=` or range predicates should inspect the guard and provenance rather than treating the constant alone as an exact variant identity. This is a current modeling limitation, not a general predicate solver.

The example prepass collects same-object discriminator offsets and values under each family key. During the memory scan, an access can receive those per-access contextual tags. A limited local constructor rule also carries a just-written tag forward: the write must target the established discriminator offset, store an exact-width constant already observed for that family, and occur with a complete guard in a complete, modeled CFG. This local fact is cleared at a basic-block change or a call, because an intervening branch or call may change the object's state. The relevant reset and classification logic is in [`class_recovery.cppm`](class_recovery.cppm#L695) and [`class_recovery.cppm`](class_recovery.cppm#L803).

The root layout is split into variants only when the family has at least two observed tag values and one consistent discriminator offset. The discriminator field remains on the base layout. A non-discriminator field moves to a variant only when all retained uses identify exactly one tag and there is no untagged use. Fields observed for multiple tags or with an untagged use remain visible on the base layout. Different discriminator offsets make the result incomplete.

This yields useful type-like relationships, not a declaration of C++ inheritance. A recovered base may have `parent_type_id` relationships for variants, but those relationships mean only that the analyzer grouped machine fields under a discriminator family. Semantic claims such as “Vehicle derives from Entity” remain outside this layer.

### Example: `Entity` tag 1 and tag 2

The test's `entity_access_X` graph reads `type` at `+0x8`, reads `+0x20` under tag `1`, and reads `+0x24` under tag `2`. The independently authored oracle calls those layouts `Vehicle` and `Ped`, but recovery emits generic IDs:

```mermaid
flowchart LR
    E["recovered:family-entity"]
    B["Common fields at 0x0, 0x8, and 0x10"]
    V["recovered:family-entity:variant:1"]
    P["recovered:family-entity:variant:2"]
    E -->|"base layout"| B
    E -->|"tag value 1"| V
    E -->|"tag value 2"| P
```

In the checked-in report, the base carries the fields at `0x0`, `0x8`, and `0x10`; variant `1` carries the eight-byte field at `0x20`; variant `2` carries the four-byte field at `0x24`. The fixture's source names are compared afterward by the oracle table; they are not inputs to the analysis. See [the field layouts and oracle comparison](reports/class_recovery/InterproceduralClassRecovery.md#recovered-field-layouts) and the fixture assertions in [`class_recovery_integration_tests.cppm`](class_recovery_integration_tests.cppm#L1460).

## Field aggregation

Raw observations are retained individually with function and graph revision, memory-access and operation IDs, root-relative offset, width, read/write kind, pointer chain, local guard, tags, index/stride, and provenance. The example result deliberately returns both these rows and aggregate layouts so its reports can audit why a layout exists ([`GlobalDfgClassRecoveryResult`](class_recovery_contracts.cppm#L120)).

Byte-field aggregation groups only exact `(offset, width, indexed, stride)` tuples. It counts reads and writes and unions observed discriminator values. Thus accesses at the same offset but different widths stay separate. It does not infer signedness, semantic type, or a source member name. The exact grouping is implemented in [`aggregate_fields`](class_recovery.cppm#L442); root and variant assignment starts in [`class_recovery.cppm`](class_recovery.cppm#L877).

### Packed fields through Transparent bit-range value flow

For each candidate-rooted `LOAD` with a materialized content value, recovery asks `IGlobalDataFlowService::forward_value_flow` for the whole loaded value. It does not decode `SUBPIECE`, shifts, masks, `PIECE`, lane operations, or other transformation opcodes to guess member boundaries. Instead, it follows the service's returned semantic transitions, composes their half-open source/destination ranges, and retains a candidate only when a complete path from the load to a selected value consists of exact payload mappings. Computed dependencies, conservative support, address/selector/control edges, and unresolved mappings cannot prove a logical field range.

The output distinguishes the physical byte access from its inferred logical members. For example, [`PackedStructBitFieldClassRecovery.md`](reports/class_recovery/PackedStructBitFieldClassRecovery.md) shows one two-byte access at object offset `0x20` containing `[0,3)`, `[3,10)`, and `[10,16)`. The seven-bit middle field starts at bit 3 and crosses the byte boundary. The exact routes retain `INT_RIGHT` and `INT_AND` as transformation witnesses. The analyzer names fields generically; `enabled`, `mode`, and `generation` appear only in the independent oracle column.

Values that are directly stored as a full container are not themselves treated as terminal logical fields. A range becomes a logical member only when an exact extraction route reaches a selected value; merely preserving bits through a full-container recomposition is insufficient. The fixture reads and increments all three logical ranges, and the recovery report compares the complete `[0,16)` partition against the independent oracle. The ordinary DFG report still shows the complete store and backward value-flow routes. If traversal reaches an unsupported relation, exact fields already proven by returned transitions are retained, while the result separately marks packed-field analysis partial with its reason (`unmodeled_dependency_relation` in this fixture). The byte-layout completeness flag stays independent because that frontier limits only the optional bitfield pass. Partial bit evidence is not a claim that every path was analyzed.

The collection, exact range composition, and aggregate records are implemented in [`class_recovery.cppm`](class_recovery.cppm#L474), and their test-only contracts are in [`class_recovery_contracts.cppm`](class_recovery_contracts.cppm#L90). The focused integration test asserts all three recovered ranges, the two-byte physical accesses, the `INT_RIGHT` mappings, conservative arithmetic boundaries, telemetry, and both reports in [`class_recovery_integration_tests.cppm`](class_recovery_integration_tests.cppm#L2746).

## Nested pointers and object identity

The analyzer groups nested observations by their pointer-field path and a nested-layout identity. By default, that identity is a structural shape consisting of observed field offsets, widths, array-ness, and strides. Matching shape at the same pointer path can merge nested observations from different candidate families.

There is one stronger identity route for partially observed nested layouts: a pointer field may be written with the result of a direct call to one common constructor target. The example links through that constructor only when the call result is complete and non-unknown, the callee returns one exact register/stack input unchanged, and the matching call input is fully bound to a caller value. A shared allocator target by itself is not enough. See [`direct_call_source_for_value`](class_recovery.cppm#L64), [`direct_call_forwards_bound_pointer_input`](class_recovery.cppm#L146), and nested grouping in [`class_recovery.cppm`](class_recovery.cppm#L946).

For example, the integration fixture assigns the result of the same return-only `xxx_constructor` to `Entity.field_0x10` and `Actor.field_0x10`. Both paths then reveal nested fields at `0x20` and `0x24`, so the report links both parent layouts to one generic `recovered:shared-pointer-target:1`. The oracle identifies that target as `XXX`; the analyzer does not.

```mermaid
flowchart LR
    E["recovered:family-entity"]
    A["recovered:family-actor"]
    X["recovered:shared-pointer-target:1"]
    E -->|"field 0x10"| X
    A -->|"field 0x10"| X
    X -->|"observed ranges 0x20 and 0x24"| F["generic nested fields"]
```

Self pointers receive a separate identity check. If a full pointer-width field store resolves exactly to the candidate root, it can link to the untagged base or to the one tag variant established for that store. Aggregation may rebase reads through a proven self pointer to the current object, but only when the later access has matching variant evidence and there was no conflicting non-self pointer store to that field. The raw evidence rows keep the originally observed pointer path for audit. This prevents an earlier self-link from incorrectly claiming a later overwritten pointer. The boundary fixture [`OverwrittenSelfLinkKeepsDistinctObjectProvenance`](class_recovery_boundary_integration_tests.cppm#L230) verifies that the dereference after overwrite remains a distinct nested object path. The common-allocator boundary verifies that different nested widths stay in separate layouts ([test](class_recovery_boundary_integration_tests.cppm#L454), [report](reports/class_recovery/CommonAllocatorDoesNotEstablishNestedTypeIdentityClassRecovery.md)).

## Concrete fixture walkthrough

The large integration fixture builds only portable Low P-code inputs and Global DFG graphs. Its source sketch is explanatory; it is never parsed. The report's `Entity`/`Actor` example exercises several different evidence routes:

1. The candidate's base pointer and field scan range select memory accesses in the relevant function graphs.
2. Guarded accesses and their call contexts establish discriminator offsets and observed values.
3. `type` at `+0x8` separates variants. `id` at `+0x0` and pointer field `+0x10` remain common fields.
4. The shared direct `XXX` constructor proves a common nested pointer target at `+0x10`.
5. Nested reads and writes at `XXX+0x20` and `XXX+0x24` populate that target's generic layout.
6. The Camera access `base + 0x40 + index * 4` records an indexed field base and four-byte element stride.
7. The fifth Microsoft x64 argument demonstrates that a pointer may arrive in the callee's incoming stack slot and still be used as a candidate root after the caller's STORE and callee's LOAD are resolved.
8. The packed-flags method loads a 16-bit object container, reads adjacent 3-bit and unaligned 7-bit ranges, updates the latter, and stores the recomposed word. Recovery asks Transparent value flow to prove the subranges without hand-decoding mask/shift operators.
9. Parameter relays, return relays, and a bounded recursive call cycle appear in the companion DFG/traversal report. Those query checks validate interprocedural Global DFG behavior; class recovery performs bounded value-flow queries only for candidate-rooted loads rather than searching every program value.

The class test compares every required source-model range and checks that there are no extra recovered ranges. It writes two distinct views: the ordinary CFG/DFG report through `verify_function_report`, and the class-specific layouts/evidence report through `render_class_recovery_report` ([generation and assertions](class_recovery_integration_tests.cppm#L958), [fixture and report verification](class_recovery_integration_tests.cppm#L2326)). The checked-in [class recovery report](reports/class_recovery/InterproceduralClassRecovery.md) includes the oracle, recovered relationship diagram, layouts, raw accesses, array equations, interprocedural contexts, stack argument binding, traversal paths, and match results. The ordinary graph report is [`InterproceduralClassRecoveryGlobalDfg.md`](reports/class_recovery/InterproceduralClassRecoveryGlobalDfg.md).

## Incompleteness, limits, and observability

The example rejects malformed candidates and nonpositive/oversized work policies with a typed error. For valid requests it returns partial results when it can preserve useful evidence but cannot prove that the scan is complete. Reasons include evidence budget exhaustion, unsupported candidate-derived address expressions, incomplete discriminator context, conflicting discriminator offsets, a changed call-target snapshot between candidate queries, and incompleteness returned by the context query. A requested graph revision that cannot be loaded is returned as an error. The result carries `incomplete`, stable reason strings, visited-state count, and the coherent target-snapshot version ([example result record](class_recovery_contracts.cppm#L120)).

Current analysis boundaries follow directly from the implementation:

- Candidate discovery and candidate family selection are caller responsibilities.
- Address interpretation is a bounded subset of Low P-code; dynamic aliases, arbitrary arithmetic, unsupported pointer expressions, and cycles do not become guessed fields.
- Discriminator recognition depends on the service's supported guard and object-binding logic. It is not a general Boolean solver or SMT engine.
- The constructor identity shortcut covers an exact direct call returning a must-bound pointer argument unchanged; it is not general points-to analysis.
- Array evidence records a base displacement and constant stride, but not array bounds or source element declarations.
- Recovered variant/base relationships are layout hypotheses, not source-language inheritance proofs.
- The self-pointer rule is local, exact, and evidence-dependent; a conflicting non-self store blocks self rebasing.
- The test oracle proves fixture coverage only. It does not establish accuracy on arbitrary compiler output or binaries.

The example creates `global_dfg.class_recovery.run`, per-candidate, per-field-candidate, and aggregate spans. They record bounded counts and outcome attributes including candidate ordinal, graph revision, memory access count, discriminator evidence count, collected evidence, output type/evidence counts, linked nested targets, visited states, target snapshot, and incomplete status. Completion is logged at INFO; incomplete retained evidence produces a structured warning. The relevant instrumentation appears in [`class_recovery.cppm`](class_recovery.cppm#L511), [`class_recovery.cppm`](class_recovery.cppm#L611), and [`class_recovery.cppm`](class_recovery.cppm#L872). The integration test captures and asserts successful and partial spans plus the partial warning ([telemetry assertions](class_recovery_integration_tests.cppm#L2378)).

## Reading the generated reports

Use the reports together:

- [`InterproceduralClassRecoveryGlobalDfg.md`](reports/class_recovery/InterproceduralClassRecoveryGlobalDfg.md) shows local graph construction, CFG/DFG and call relationships, selected query traces, and traversal graphs.
- [`InterproceduralClassRecovery.md`](reports/class_recovery/InterproceduralClassRecovery.md) focuses on generic recovered layouts, machine evidence, discriminator contexts, nested pointer links, and comparison with the independent source-model oracle.
- [`PackedStructBitFieldClassRecoveryGlobalDfg.md`](reports/class_recovery/PackedStructBitFieldClassRecoveryGlobalDfg.md) visualizes the packed container's forward and backward transparent bit-range routes, including the computed update boundary.
- [`PackedStructBitFieldClassRecovery.md`](reports/class_recovery/PackedStructBitFieldClassRecovery.md) compares the generic recovered bit ranges with the independent packed-layout oracle and draws each exact field route.
- The two class-recovery boundary reports show cases where an intuitive link would be unsound: an overwritten self pointer and one allocator target feeding incompatible nested layouts.

The class-specific report is therefore the best place to inspect *which* byte ranges recovery found and *why* they were grouped. The Global DFG report is the best place to inspect the local and interprocedural graph facts behind those observations.

## Source map

- [Analyzer and address/evidence aggregation](class_recovery.cppm)
- [Example-only request, evidence, and result records](class_recovery_contracts.cppm)
- [Global DFG discriminator contract](../../../../core/contracts/global_dfg.cppm#L707)
- [Discriminator and caller-context implementation](../../src/global_dfg_service.cppm#L1683)
- [Large class-recovery integration fixture and report renderer](class_recovery_integration_tests.cppm)
- [Self-pointer overwrite and opaque-allocator boundary tests](class_recovery_boundary_integration_tests.cppm)
- [Class-recovery design and test overview](../README.md)
- [Current checked-in class-recovery report](reports/class_recovery/InterproceduralClassRecovery.md)
