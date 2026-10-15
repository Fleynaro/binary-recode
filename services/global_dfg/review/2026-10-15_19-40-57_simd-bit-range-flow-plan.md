# SIMD Structure Copies and Packed Bit Flow: Design and Integration Test Plan

**Status:** proposal only; no implementation or new tests in this task.  
**Date:** 2026-10-16 (Asia/Yekaterinburg); investigation started 2026-10-15 19:40:57 UTC.  
**Reviewer:** Codex.  
**Reviewed revision:** 8f9d464438c4b2567c562a154294879a0b6a83d9, branch re/global-isolated-dfg.

## 1. Requested outcome and recommendation

Global DFG should explain how selected values move through wide memory copies, narrower reads, SIMD registers, packed fields, arithmetic, and calls. A consumer should not need to recognize SUBPIECE, shifts, masks, or source-language bit fields itself.

**Keep the original P-code operations in the canonical DFG. Add sparse, bit-range transfer relations and a range-aware value-flow traversal.** Normalize transparent extraction and composition in the resolved view, while retaining their original operations as witnesses. Arithmetic remains an explicit transformation.

This gives a useful answer to both of these questions:

- "Where did these four bytes, or these seven bits, come from?"
- "Which later values may depend on these bits, including across calls?"

A correct canonical DFG may contain SUBPIECE. The useful abstraction is a query that understands its mapping automatically. Deleting extraction operations without retaining their ranges would make the graph less accurate. Replacing every value with individual bit nodes would make it unnecessarily large.

The proposed implementation has four connected parts:

1. An explicit machine layout describing byte order and register views.
2. Sparse local storage views and operation transfer descriptors.
3. Demand-driven, range-aware memory resolution at exact program points.
4. Forward/backward value-flow queries carrying selected ranges, guards, and matched call contexts.

The core does not infer structs, C++ bit-field declarations, or type names. Class recovery can later consume the same evidence.

## 2. Scope, assumptions, and inspected evidence

The scope is the standalone Global DFG service and its portable contracts. Runtime registration, RPC, UI implementation, full points-to analysis, concurrency analysis, and a replacement decompiler are outside this proposal.

Assumptions:

- The input is machine-derived Low P-code, instruction flow, and explicit machine/ABI facts.
- The initial precise memory scope is byte-addressed spaces, constant addresses, and proven same-base affine ranges. Unsupported address units remain explicit.
- Sequential P-code execution determines the memory ordering. A masked update is not assumed atomic.
- Unknown addresses may alias. Different pointer argument names or source types do not prove disjointness.
- Symbolic input values are valid origins; an unknown numeric value does not by itself mean its provenance is unknown.
- Tests must not add prototype operands to CALL/RETURN or artificial register self-copies to make transit visible.

Inspected sources:

| Area | Evidence |
|---|---|
| Original design | [storage and memory resolution requirements](../../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md), especially sections 7 and 7.1 |
| Values, register compositions, ordered uses | [global_dfg.cppm](../../../core/contracts/global_dfg.cppm#L115), lines 115-292 |
| Memory components and query contracts | [global_dfg.cppm](../../../core/contracts/global_dfg.cppm#L346), lines 346-390 and 505-649 |
| Local SSA and overlapping storage | [global_dfg_builder.cppm](../src/global_dfg_builder.cppm#L1064), lines 1064-1212 |
| Memory index | [global_dfg_builder.cppm](../src/global_dfg_builder.cppm#L1337), lines 1337-1404 |
| Memory fragment probe and fallback | [global_dfg_service.cppm](../src/global_dfg_service.cppm#L3091), lines 3091-3259 and 3268-3840 |
| Current traversal state and operand expansion | [global_dfg_service.cppm](../src/global_dfg_service.cppm#L5445), lines 5445-5483, 6323-6333, and 6829-6851 |
| Existing SIMD fixture | [XmmSecondFloatLaneMemoryRoundTrip](../tests/global_dfg_integration_tests.cppm#L2768) |
| Existing byte composition tests | [OverlappingFieldStoresComposeAddressOrderedBytes](../tests/global_dfg_tests.cppm#L2050) and the following caller/callee composition case |
| Existing boundary coverage | [boundary integration tests](../tests/global_dfg_boundary_integration_tests.cppm) and [earlier test proposal](../tests/BOUNDARY_INTEGRATION_TEST_PLAN.md) |
| Reports and traversal placement | [global_dfg_report_generator.cppm](../tests/global_dfg_report_generator.cppm), especially the graph-only traversal checks near lines 1835-1841 |
| Class recovery evidence widths | [global_dfg_class_recovery.cppm](../../../core/contracts/global_dfg_class_recovery.cppm#L41) |
| Snapshot schema | [global_dfg_snapshot_codec.cppm](../src/global_dfg_snapshot_codec.cppm#L438) |

Original Ghidra sources were inspected through GHIDRA_SOURCE_DIR, at revision 752c760dd0bf94b1e87379500b9111c02f6b6fc5:

- [opbehavior.cc](https://github.com/NationalSecurityAgency/ghidra/blob/752c760dd0bf94b1e87379500b9111c02f6b6fc5/Ghidra/Features/Decompiler/src/decompile/cpp/opbehavior.cc): PIECE/SUBPIECE near lines 753-766 and arithmetic right shift near lines 455-472.
- [x86 ia.sinc](https://github.com/NationalSecurityAgency/ghidra/blob/752c760dd0bf94b1e87379500b9111c02f6b6fc5/Ghidra/Processors/x86/data/languages/ia.sinc): MOVAPS near lines 7521-7546 and MOVDQU near lines 7637-7640.
- The [official P-code operation reference](https://ghidra.re/ghidra_docs/languages/html/pcodedescription.html) was checked for operation and memory-space semantics.

An important concrete observation: the inspected MOVAPS load uses a 16-byte temporary followed by four 32-bit part assignments. MOVDQU has a whole-register assignment form. The new tests must cover the decoder-emitted shapes, including reads from subranges of a wide unique temporary.

## 3. Current behavior and relevant gaps

These are static, source-supported scope/precision gaps. No new failing test was executed in this investigation. The previous task's passing suite is not evidence that the proposed cases already work.

### High priority

- [ ] **SIMD-01 — 10/10: a narrower read from one containing STORE has no exact projection result.** The fragment probe discards a fully covered result with fewer than two components (service line 3235). The ordinary resolver then requires equal addresses and equal widths for an exact STORE match (around lines 3697-3766). For STORE16 at D followed by LOAD4 at D+4, the current path cannot express the single source fragment as the requested four-byte value. Expected: one exact range mapping from the wider STORE source. Impact: ordinary wide structure copies lose field provenance. Proposed regression: S02. Resolution risk: introducing projections must preserve alias, ordering, byte-order, and guard checks.

- [ ] **SIMD-02 — 10/10: contained storage reads are routed through a partial-write rule.** The builder accepts equal storage directly; any overlap is sent to partial_register_value. That helper needs an exact effect-profile rule for the demanded/written storage pair (builder lines 1069-1085, 1127-1131, and 1198-1202). A 16-byte unique definition followed by a read of its four bytes at offset +4 needs a storage view, rather than an architectural narrow-write composition. Expected: generic contained-read extraction when the space layout proves the mapping. Impact: realistic SIMD lowering can reach Unknown before memory traversal is involved. Proposed regression: S03. Resolution risk: generic subviews must not invent EAX/RAX preservation rules.

- [ ] **SIMD-03 — 9/10: traversal does not preserve selected-bit meaning.** Slice origins, edges, and internal states carry node identities and context, but no bit selection. Backward operation visits enqueue all input operands; PHIs and register compositions visit whole inputs. This is a useful coarse dependency graph, but it cannot exclude unrelated lanes or masked-out fields. Expected: range-aware transfer and separate payload/address/selector/control roles. Proposed regressions: B01-B05 and S05. Resolution risk: changing old traversal semantics silently would break consumers; add an explicit value-flow contract.

- [ ] **SIMD-04 — 9/10: scalar bit mapping lacks explicit layout metadata.** Function inputs do not supply byte order, while memory components deliberately describe address-ordered bytes without scalar endianness. That is honest and useful, but insufficient to map a memory fragment to SUBPIECE value bits across targets. Expected: explicit memory and register-view layouts, with Unknown for an unproved interpretation. Proposed regression: the byte-order variants described below. Resolution risk: defaulting to host or x86 byte order would create false exact answers.

### Medium priority

- [ ] **SIMD-05 — 8/10: query-created views need a separate identity and precision contract.** GlobalDfgNodeRef identifies persistent operation/value nodes; GlobalDfgSliceEdge cannot represent source/destination bit intervals, a constant fill, or a computed relation. Reusing fake persistent IDs would make reports and caches ambiguous. Expected: typed derived flow references plus explicit semantic precision. Proposed validation: contract, determinism, and snapshot/cache tests in section 10.

### Critical and low findings

No critical correctness regression or separate low-severity issue was established by this design investigation. The items above describe what is missing for the newly requested use cases.

### Verified strengths to retain

- Immutable function graphs, ordered uses, and explicit CFG-edge PHI slots already provide a suitable substrate.
- Explicit processor write rules distinguish preservation from architectural zero extension.
- GlobalDfgMemoryComponent already preserves source graph revision and source/destination byte coordinates.
- Memory queries retain Unknown for aliasing, volatile access, unsupported calls, and budget boundaries.
- Traversal already carries call-site routes and matched entry/return contexts.
- Existing reports contain raw input, CFG/DFG, and a final graph-only traversal section.

## 4. Graph model: canonical operations plus sparse semantic relations

~~~mermaid
flowchart TD
    P["Low P-code + flow + machine layout"] --> G["Immutable operation/value DFG"]
    G --> T["Local transfer descriptors"]
    G --> M["Memory access and reaching-state indexes"]
    T --> Q["Range-aware value-flow worklist"]
    M --> Q
    C["Existing call resolver + target snapshot"] --> Q
    Q --> R["Selected ranges, typed relations, guards, witnesses"]
    R --> A["Value analysis / class recovery / reports"]
~~~

This is one service with shared indexes and resolution rules. The range layer should not become a second independent DFG builder with different call or memory semantics.

### 4.1 Bit coordinates and machine layout

Use half-open ranges: [lo, hi), with width hi-lo. Value bit zero is the least significant bit. A range set is sorted, disjoint, and coalesced.

Keep StorageLocation.size in bytes. A three-bit field is a range view into a byte-sized P-code value, not a fabricated three-bit varnode. Use distinct byte-offset/width and bit-offset/width types with explicit conversions.

Keep these coordinate systems explicit:

| Coordinates | Meaning |
|---|---|
| Value bits | LSB-first bits of a fixed-width P-code value |
| Storage bytes | Addresses within register/unique/stack storage |
| Memory bytes | Increasing addresses in one memory space |
| Register views | Explicit mapping of an alias into its containing register |

For an N-byte scalar, an n-byte memory fragment beginning at byte i maps to:

- Little endian: value bits [8*i, 8*(i+n)).
- Big endian: value bits [8*(N-i-n), 8*(N-i)).

For example, LOAD4 at D+4 after STORE16 at D selects bits [32,64) of the STORE value on a little-endian space and [64,96) on a big-endian space. SUBPIECE(V,4), by contrast, selects value bits beginning at 32 in either case. Its operand counts least significant bytes. PIECE places its first operand in the more significant portion. These operation meanings are documented in the [P-code reference](https://ghidra.re/ghidra_docs/languages/html/pcodedescription.html).

Supply layout as portable machine facts, separately from calling convention and source types. At minimum: memory-space byte order and address-unit size, plus storage/register-view mapping. Do not infer a register's LSB from its printed name or numeric offset.

Missing byte order need not destroy an opaque equal-width LOAD/STORE byte-copy proof when both sides use the same space/layout: the inverse mappings can cancel. It does prevent claiming a particular scalar SUBPIECE-to-address mapping without proof.

### 4.2 Relations attached to ranges

The conceptual contract should carry:

| Item | Required information |
|---|---|
| Bit selection | Owning value reference and normalized selected ranges |
| Transfer | Ordered input ordinal, source ranges, destination ranges, relation kind |
| Relation kind | Identity, inversion, sign replication, known constant, or computed dependence |
| Dependency role | Payload, address, selector, control, or unknown effect |
| Witnesses | Original P-code operations, memory operations, and call-site route |
| Semantic precision | Exact mapping, sound overapproximation, or unresolved mapping |
| Path certainty | Existing May/Must/Unknown meaning under the recorded guard |
| Completeness | Unexplored/unmodeled frontier and stable reason code |

An exact identity relation means the selected bits are equal. A computed relation means the output is produced using the selected inputs; it does not mean their bits are equal. Existing edge certainty must not be overloaded to imply equality or bit-level precision.

Use intervals and small piece lists, not one persistent node per bit. A fully copied 128-bit value can have one descriptor. An update of bits [3,10) normally needs three segments: preserved prefix, updated field, preserved suffix.

Compose the transfer descriptors for masks, shifts, and OR operations to obtain the smaller flows automatically. Recognizing a source-language "bit field" pattern is not a correctness prerequisite; pattern recognition can later simplify presentation.

### 4.3 Derived nodes

Prefer endpoint ranges on edges. Create a derived extract/insert/join view only when composition needs an explicit endpoint.

A derived reference must be distinguishable from a persistent local node. Its deterministic identity includes its owning graph revision, original value or memory point, normalized ranges, and relevant semantic kind/context. A memory view also identifies its address space, proven base, displacement, and state point.

Never allocate a fabricated V-number and expose it as if it belonged to graph.values. Keep derived nodes out of the canonical Low P-code snapshot; rebuild them from versioned inputs.

### 4.4 Traversal contracts

Retain existing backward_slice/forward_slice as machine dependency queries. Add an explicit range-aware value-flow query contract, provisionally backward_value_flow/forward_value_flow, using the same call/memory machinery.

The origin selects a data value and optional bit ranges; absence means the whole value. A memory origin additionally needs a program point and memory location. Operation origins, if supported, must state whether the selection refers to the output or a particular input.

The new queries follow arithmetic as computed dependence and distinguish it from copied content. Address, selector, and control edges are separately selectable. This lets a user inspect "where this value flows" without every pointer or constant shift count appearing as payload.

A simplified report may collapse transparent COPY/SUBPIECE/PIECE routes into range-labelled edges. Their complete witness chain remains available. ADD, FLOAT_MULT, and unknown user operations remain visible transformations.

## 5. Local construction and transfer semantics

### 5.1 Storage views before architecture effects

Local SSA must first distinguish these cases:

1. Same storage: connect the latest definition normally.
2. A read contained in a wider defined storage interval: create/reuse an exact read view when storage layout proves its bit coordinates.
3. A wider read after several explicit subrange writes: compose last definitions for the demanded intervals and retain earlier origins only for uncovered intervals.
4. A real machine-register write with extra ISA effects: apply the supplied write rule, including upper-bit zeroing or preservation.
5. Unsupported or ambiguous mapping: retain a range-labelled Unknown.

Unique temporaries need ordinary subrange storage semantics. A missing register profile must not prevent reading a known subrange of a unique definition. Conversely, writing EAX must not be treated as merely preserving the other half of RAX.

Register aliases still require machine facts. Legacy scalar SSE writes, VEX/EVEX upper-lane effects, and other ISA behavior must come from decoded semantics or an explicit profile. A generic bit-field mask recognizer cannot supply those facts.

### 5.2 Initial transfer set

These are proposed query rules over fixed-width values, not a request to rewrite Low P-code.

| Operation | Range transfer and limits |
|---|---|
| COPY | Equal-width identity mapping |
| SUBPIECE | Output [l,h) maps to input [l+8*k,h+8*k); k is the constant byte count |
| PIECE(high,low) | Low output portion maps to low; remaining portion maps to high with the appropriate offset |
| INT_ZEXT | Low bits are identity; new high bits are known zero |
| INT_SEXT | Low bits are identity; new high bits replicate the input sign bit |
| AND with constant mask | One-mask bits retain input identity; zero-mask bits are known zero |
| OR with constant mask | Zero-mask bits retain input identity; one-mask bits are known one |
| XOR with constant mask | Per-bit identity or inversion; inversion is not copied content |
| Two-variable AND/OR/XOR | Same-position computed dependencies, refined by known bits where possible |
| Bitwise complement | Per-bit inversion |
| Constant logical shifts | Translate selected bit positions; vacated/out-of-width positions are known zero |
| Constant arithmetic right shift | Translate low positions and replicate the sign where required |
| Dynamic shifts | Retain selector dependence; use a bounded union or symbolic mapping, otherwise a sound wider support set |
| ADD/SUB/two's-complement negation | Carry/borrow-aware computed support; selected output [l,h) may depend on operand bits below h |
| Integer multiply/divide and floating operations | Keep computed transformations; use a documented sound support set, refining only proven special cases |
| PHI | Map the selected output range through every relevant input with its exact incoming CFG edge/guard |
| Register composition | Map the replaced range to the new value, preserved ranges to the prior value, and architectural zeros to constants |
| LOAD/STORE | Join with program-point-specific memory ranges, keeping addresses separate from payload |
| Unsupported opcode/userop | Preserve the operation and conservative dependencies; identify the missing model |

For ADD/SUB, lower-prefix support is an overapproximation unless more is proved. Do not label it an exact copied-bit mapping. FLOAT_MULT by 2.0 is not an integer bit shift, including in the existing XMM lane test.

Use a small known-zero/known-one abstraction to prune masked-away dependencies and identify constant filler ranges. It is not a general algebra solver. Wide masks and selected ranges must work above 64 bits: avoid storing a 128-bit state in uint64_t or using host shifts by 64/128. Existing constant varnodes have a uint64_t offset; larger constants can be represented by explicit pieces in fixtures and by width-aware internal known-bit vectors.

Validate widths, range endpoints, and selector constants with checked arithmetic. Malformed operation shapes must produce a clear diagnostic rather than a clamped or out-of-bounds "exact" map.

### 5.3 Packed-field update example

The fixture uses explicit masks, avoiding C/C++ implementation-defined bit-field layout:

~~~c
// Machine container: A = bits [0,3), B = bits [3,10), P = bits [10,16).
uint16_t pack(uint16_t old, unsigned a, unsigned b) {
    return (uint16_t)((old & 0xfc00u) |
                      (a & 0x7u) |
                      ((b & 0x7fu) << 3));
}

uint16_t increment_b(uint16_t old) {
    unsigned b = (old >> 3) & 0x7fu;
    unsigned next = (b + 1u) & 0x7fu;
    return (uint16_t)((old & 0xfc07u) | (next << 3));
}
~~~

| Container bits | After pack | After increment_b |
|---|---|---|
| [0,3) | a[0,3) | old[0,3), identical |
| [3,10) | b[0,7) | computed from old[3,10), modulo 128 |
| [10,16) | old[10,16), identical | old[10,16), identical |

B crosses a byte boundary. On a little-endian two-byte container it occupies byte 0 bits [3,8) and byte 1 bits [0,2).

~~~mermaid
flowchart LR
    OA["Old A bits 0..2"] -->|"identity"| NA["New A bits 0..2"]
    OB["Old B bits 3..9"] --> E["Extract B"]
    E --> ADD["ADD 1"]
    ADD --> MASK["Keep low 7 bits"]
    MASK -->|"place at bits 3..9"| NB["New B bits 3..9"]
    OP["Old preserved bits 10..15"] -->|"identity"| NP["New preserved bits 10..15"]
    NA --> STORE["One full 16-bit STORE"]
    NB --> STORE
    NP --> STORE
~~~

The STORE still writes both machine bytes. Preserved logical bits are data copied from the earlier LOAD snapshot, not hardware bit stores or a proof of atomicity.

For a different program that performs old+1 on the entire container, A can carry into B. With A=7 and B=5, the result has A=0 and B=6. The engine must preserve this cross-field influence. It must not partition all arithmetic permanently according to a guessed struct layout.

## 6. Demand-driven memory ranges

### 6.1 Query state and pointer identity

A memory query needs the memory space, program point, proven address/base expression, displacement, demanded interval, selected payload bits, and path/call context.

Use SSA-grounded pointer identity, not only StorageLocation. The same RCX storage before and after reassignment can refer to different objects. Equal addresses within the same proven base can establish overlap; two unrelated symbolic bases may still alias.

Begin from the state immediately before a LOAD. A loaded value is a frozen snapshot. Later mutations of source memory do not change that value.

### 6.2 Reaching fragments

Evolve the existing compact memory-predecessor index into a range-aware worklist. This does not require eager SSA variables for every memory byte.

1. Start with the requested, uncovered intervals at the selected point.
2. Walk reaching operations backward within the relevant CFG path.
3. For a definitely overlapping STORE, intersect its physical write interval with the uncovered intervals.
4. Map each intersection to the corresponding source-value range, using the space's byte order where scalar interpretation is needed.
5. Remove covered intervals from that path's outstanding demand. An earlier STORE cannot supply those same memory bytes.
6. Continue only for the remaining intervals.
7. At a CFG join, keep separately guarded alternatives. At a call, resolve effects in the matched call context.
8. Return known fragments plus an explicit entry or unknown frontier for uncovered/unproved ranges.

**One component is a valid result.** A smaller LOAD contained within one wider STORE must be represented by a projection even when no multi-source composition is necessary.

A STORE of an unknown-valued expression still definitely overwrites its machine interval. The engine may know its source identity without knowing its numeric bits; it must not fall back to an older STORE as if the write had not happened.

A masked read/modify/write kills the entire physical STORE interval in memory-state resolution. Preserved bits reach the new content through that STORE's operand and the earlier LOAD. This avoids confusing logical preservation with an absent machine write.

For a LOAD spanning two STOREs, return two range components. For a later narrow overwrite, only its intersecting interval replaces the older content. Adjacent pieces can be coalesced only when source/destination coordinates and relation kinds remain compatible.

### 6.3 Paths, uncertainty, and calls

At a branch join, do not independently combine byte candidates into impossible mixed states. A composite memory alternative retains its path guard and originating CFG edges.

A maybe-alias STORE retains both its possible clobber and the older state on the non-aliasing path. An unknown call or volatile boundary remains explicit where it can affect the demand. A later definite write can restore exact provenance for its own range.

Interprocedural resolution maps pointer bases through real register/stack entry bindings. Reuse the existing return-address/frame transformation and call-target snapshot rules. Do not infer object equality from matching source names, nominal parameter positions, or equal register offsets alone.

Recursive and loop-carried memory states need a finite worklist or a bounded frontier. The initial implementation may remain conservative for cyclic value-specific memory effects, but must retain known alternatives and report the cycle/budget reason. It must never publish a guessed exact fixed point.

### 6.4 Example of the desired resolved view

For an initialized source, one 16-byte copy, and a subsequent four-byte read at destination+4:

~~~mermaid
flowchart LR
    S["Source memory bytes 4..7 at load time"] -->|"4-byte identity"| V["Selected vector payload"]
    V -->|"full STORE witness retained"| D["Destination memory bytes 4..7"]
    D -->|"4-byte LOAD"| R["Selected dword result"]
~~~

The full vector LOAD, register COPY/view operations, and STORE still exist in the canonical graph. This diagram is an illustrative projection, not output from an implemented test.

## 7. Global traversal, performance, and persistence

### 7.1 Range-aware worklist

A state contains at least:

- Graph revision and data node or typed derived reference.
- Selected bit ranges.
- Direction and input/output port where an operation is traversed.
- Memory state/address binding where applicable.
- Matched call frames, guard abstraction, and coherent target snapshot.
- Dependency-role selection and flow precision.

The operation port is essential: a forward visit from one input range must not enqueue every output bit merely because the operation has been reached.

Use each transfer relation's image for forward traversal and preimage for backward traversal. Build reverse access to the same descriptors, rather than implementing two unrelated sets of opcode rules.

Deduplicate by contextual state plus normalized range coverage. Propagate newly discovered ranges as deltas. Visiting V22[0,3) must not suppress a later visit to V22[3,10). Do not union guards or call contexts just because the node identity matches.

A simple exact copy creates a small interval mapping. Fragmentation is bounded by selected ranges, mask transitions, operation boundaries, and aliases. If a budget forces widening, retain a sound support set and mark its reduced precision. If it prevents exploration, mark an incomplete frontier.

### 7.2 Boundaries and completeness

Separate:

- Unknown numeric bits in a known entry/source.
- Conservative influence support for a modeled operation.
- Unresolved memory, opcode, call-target, or layout semantics.
- Work stopped by a query budget.

The report must state the analysis boundary. Reaching a declared symbolic input can be a legitimate terminal origin within that scope. Requiring its external caller ancestry is a different scope and may be partial.

An existing partial recursive query must not become "complete" merely because its relation is drawn as one edge. Hiding Unknown nodes for presentation must not clear the incomplete status.

### 7.3 Index and cache requirements

- Build compact transfer descriptors once per immutable graph revision.
- Reuse ordered uses and add interval lookup where storage/range matching would otherwise scan the whole graph.
- Avoid persistent per-bit graph expansion and whole-program memory materialization.
- Bound piece counts, ranges per state, alias alternatives, call contexts, memory intervals, and total visited states.
- Cache keys include the root/range selection, relation mode/role filter, machine layout, semantic-model revision, and transitive graph/target revisions.
- Preserve current stale-reference checks and coherent target snapshots.
- Return owned derived records or references with explicit snapshot lifetime; do not return pointers into temporary worklists.
- Measure work and allocation counts in focused scale fixtures. Do not claim a speedup without measurements.

Portable snapshots currently accept schema version 1. Adding machine layout requires a versioned format and a deliberate reader policy. Version-1 input can remain usable with unknown layout; it must not silently acquire host byte order. Continue serializing canonical inputs and rebuilding derived ranges/indexes.

## 8. Proposed integration tests

All proposed scenarios start from Low P-code. They are not implemented. Scores rank importance for the new capability, not severity of reproduced bugs.

Use a dedicated **global_dfg_simd_bitfield_integration_tests.cppm** and a test suite provisionally named **GlobalDfgSimdAndPackedFlow**. Reuse the ordinary report generator, extended with a value-flow renderer. Keep opcode transfer unit tests in a separate, smaller test module.

| ID | Priority | Proposed test/report name | Principal contract |
|---|---:|---|---|
| S01 | 10 | QwordStructCopyNarrowReads | Two 8-byte copies followed by precise 4-byte reads |
| S02 | 10 | XmmStructCopyIndependentDwordReads | One 16-byte XMM copy keeps four field origins distinct |
| S03 | 10 | RawMovapsUniqueSlicesComposeVector | Wide unique subviews and four lane writes work without artificial extraction instructions |
| S04 | 10 | CrossChunkUnalignedReadComposesSources | A narrow read crosses the boundary between copy chunks |
| S05 | 10 | NarrowOverwritePreservesOtherCopiedFields | Last-writer precision and negative flow checks |
| S06 | 9 | FrozenLoadSnapshotsAndOverlappingCopies | Wide snapshots and actual ordered overlap behavior |
| B01 | 10 | PackedThreeAndSevenBitRoundTrip | Adjacent unaligned 3-bit and 7-bit payloads remain separate |
| B02 | 10 | PackedSevenBitIncrementPreservesNeighbors | Arithmetic, wraparound, masking, and full-word writeback |
| B03 | 10 | PackedWordAdditionCarriesAcrossFields | Real carry creates cross-field influence |
| B04 | 9 | SignedSevenBitExtractionAndRewrite | Correct sign-bit replication for a non-byte-width field |
| B05 | 9 | PackedFieldAcrossQwordBoundary | A 7-bit field spans bits 63..69 of a 128-bit value |
| B06 | 8 | DynamicShiftAndSparseMasksRetainPrecision | Selector dependence and non-contiguous bit selections |
| C01 | 9 | GuardedPartialWritesKeepPathCorrelations | CFG joins preserve compatible multi-range alternatives |
| I01 | 10 | TransitiveSimdCopyAndRaxFieldReturn | Pointer-based copy plus implicit transit of a returned field |
| I02 | 8 | RecursivePackedUpdateRemainsBounded | A -> B -> C -> A with a stopping condition and explicit frontier |
| U01 | 10 | UnknownMemoryEffectsKeepKnownSubranges | Unknown aliases/calls/volatile effects do not become false exact flows |

### S01: QwordStructCopyNarrowReads

Copy a 16-byte buffer using two LOAD8/STORE8 pairs, then LOAD4 from destination+4 and destination+12. Initialize the source with four independent symbolic dword producers; use constants in a separate concrete oracle evaluation.

Assert the first read maps only to source bytes [4,8), and the second only to [12,16). Neither result may be substituted by a whole qword. Include explicit SUBPIECE extraction of a loaded qword as an equivalent route.

Traverse from a middle qword value, selecting its high dword, both backward and forward. The other copied qword and the low dword must be absent from that selection's payload paths.

Exercise both absolute memory and an established SP-relative buffer form. The latter must use real LOAD/STORE address expressions and the explicit frame transformation, so stack handling does not retain an equal-width-only shortcut.

### S02: XmmStructCopyIndependentDwordReads

Initialize four source dwords, LOAD16 into a vector temporary, COPY through XMM0, STORE16 to a disjoint destination, then read its four dwords separately.

Assert a full exact buffer copy and four independent field mappings. This directly tests a one-component projection from the wide STORE. A 128-bit value must remain wide throughout; no uint64_t truncation is acceptable.

Traverse from the selected second lane of an internal vector and from one destination read. The second lane reaches its own read; it must not supply the other three reads. Full-vector traversal deliberately includes all four lanes.

### S03: RawMovapsUniqueSlicesComposeVector

Use a reviewed decoder-derived MOVAPS Low P-code snapshot with a 16-byte unique temporary and four 32-bit part reads/writes. Add a MOVDQU whole-value counterpart. Record the actual register descriptors and instruction bytes when creating the future fixture.

Do not manually insert SUBPIECE into the raw snapshot just to satisfy the current builder. The normalized graph may create read views; the input must remain the real decoded sequence.

Assert each unique+offset read resolves to the proper source subrange. After all four lanes are written, a whole-XMM read is fully composed and has no surviving pre-load XMM entry bits. Traverse from the second internal temporary slice to its source and destination lane.

### S04: CrossChunkUnalignedReadComposesSources

After two eight-byte writes at D and D+8, read four bytes at D+6. The result consists of two bytes from the first write and two from the second.

Assert both source/destination intervals, their order, and byte-order-dependent value mappings. A whole-source alternative or a dropped second component is a failure.

Compare the normalized result with equivalent four-dword and single-vector copies. Their machine witnesses differ; their buffer provenance should agree. Traverse from the cross-boundary result and from one of its source fragments.

### S05: NarrowOverwritePreservesOtherCopiedFields

Copy 16 bytes, then overwrite destination bytes [4,8) with an independent replacement value. Read all four dwords and optionally reload the whole vector.

Assert the updated vector consists of source [0,4), replacement [0,4), and source [8,16). The previous second field is killed for later reads; the other fields remain exact.

Forward traversal from the old second lane may reach the earlier STORE16, but must not reach the post-overwrite second-field read as payload. Forward traversal from the replacement reaches that read and no untouched field.

### S06: FrozenLoadSnapshotsAndOverlappingCopies

Use two auditable overlap sequences: one LOAD16 before an overlapping STORE16, and two LOAD8/STORE8 pairs whose first STORE changes bytes observed by the second LOAD.

The wide sequence uses a frozen source snapshot. The chunked sequence uses actual P-code order and may produce a different result. Do not classify both as an abstract memcpy/memmove and substitute library semantics.

Also mutate source memory after its LOAD but before storing the saved vector to a disjoint destination. Its destination must retain the loaded version. Use an independent byte-array simulation and before/after memory points as the oracle.

### B01: PackedThreeAndSevenBitRoundTrip

Use the 16-bit layout in section 5.3: A=[0,3), B=[3,10), preserved=[10,16). Pack separate symbolic A/B values with masks and shifts, STORE2, LOAD2, and extract both fields.

Assert A has only the low three bits of its own producer, and B only the low seven of its own producer. The preserved region reaches the old container. B's cross-byte geometry must be explicit.

Traverse from the packed container with selection [3,10), plus from the extracted A. Assert negative payload paths between A and B. Known zero filler bits must not inherit arbitrary old-word dependencies.

### B02: PackedSevenBitIncrementPreservesNeighbors

LOAD2, extract B, add one, mask modulo 128, insert into the old container, and STORE2. Read A, B, and the preserved region again.

Assert A and preserved bits remain identical to the earlier snapshot. New B depends on old B through a computed ADD and mask; it has no payload dependence on A or preserved bits.

Include B=0, 1, 126, and 127. In particular, 127 wraps to zero without changing bit 10. Traverse from the ADD output and the new packed word, selecting B. Keep the ADD visible in the graph.

### B03: PackedWordAdditionCarriesAcrossFields

Perform a full-container ADD1 without a field-preservation mask. Then extract A and B.

Use A=7, B=5 as a concrete oracle: A becomes zero and B becomes six. Backward value influence from B must include the relevant lower A bits; forward influence from A can reach B.

The relation is computed/carry support, not copied content. This test prevents an attractive but incorrect "independent fields forever" normalization.

### B04: SignedSevenBitExtractionAndRewrite

Extract B's seven bits, sign-extend using a valid shift-left/arithmetic-right-shift sequence, perform a small signed operation, mask for reinsertion, and write the container back.

Include raw seven-bit values 0x00, 0x3f, 0x40, and 0x7f, representing 0, 63, -64, and -1. An eight-bit INT_SEXT alone would use the wrong sign bit.

Assert high extended bits replicate B bit 6, corresponding to container bit 9. Traverse from the sign-extended high region and the rewritten field. They must not select neighboring container bits.

### B05: PackedFieldAcrossQwordBoundary

Within a 128-bit buffer, place A at [60,63) and B at [63,70), preserving everything else. Extract and modify B through two qword parts, then store the full result.

Assert B output [0,1) comes from the low qword bit 63, and output [1,7) from high-qword bits [0,6). Insertion preserves A and the surrounding ranges.

Use decoder-faithful split temporaries where available. A PIECE-specific artificial shape can be a separately labelled transfer contract test; do not claim it is compiler-produced Low P-code without evidence. Traverse from the assembled B and the rewritten wide value.

### B06: DynamicShiftAndSparseMasksRetainPrecision

Use an unknown or explicitly bounded shift count and a non-contiguous mask, such as 0x249. Also exercise logical/arithmetic shifts at counts 0, width-1, width, and above width.

Assert the selected payload support matches the modeled selector domain, and the count has a selector edge. It must not be treated as copied data or as a constant offset.

Masked gaps remain known zero. Bounded enumeration can be exact; a widened support must be marked conservative. Any x86 count masking must appear in the input semantics rather than being assumed for generic P-code shifts.

### C01: GuardedPartialWritesKeepPathCorrelations

After a common vector copy, one branch writes field [4,8) from X; the other writes [8,12) from Y. Reload the vector after the join.

Under the true guard, [4,8) comes from X and [8,12) remains from the copy. Under the false guard, [4,8) remains from the copy and [8,12) comes from Y. There is no path with both X and Y writes.

Assert guards and incoming edge identities for both composite alternatives. Traverse from the joined vector with two selected ranges, ensuring revisiting the same canonical value with another range is not suppressed. Do not merge incompatible path fragments into an exact vector.

### I01: TransitiveSimdCopyAndRaxFieldReturn

Caller A initializes source/destination and calls relay B, which only CALLs leaf C and RETURNs. Pointer arguments transit through the machine bindings without artificial copies.

C copies 16 bytes through XMM, reads or extracts the second dword, applies a simple transformation, and returns it through EAX/RAX with the explicit machine zero-extension rule. A reads the returned value and destination field.

Assert both memory and returned-register provenance across C -> B -> A. A backward query on the returned field reaches the leaf transformation and correct source range; a forward query from that source reaches the matching return continuation and copied destination field.

Call the same relay at two sites with distinct known buffers and producers. Their returned fields and memory effects must not cross contexts. B must remain CALL/RETURN-only.

An additional ABI variant can pass the destination pointer as the fifth Win64 argument, with real outgoing-slot STOREs and callee LOADs. A stack relay must perform the machine-required forwarding; do not assume identical fifth-slot coordinates are automatically shared across frames.

### I02: RecursivePackedUpdateRemainsBounded

Use A -> B -> C -> A with one instance-pointer parameter. A reads its packed low three-bit counter; zero is the base case returning B's seven-bit value in RAX. Otherwise decrement the counter, increment B modulo 128, and recurse through transit functions.

Assert the stopping branch exists, the local masked update preserves other bits, and the base-case return producer remains present. Traverse both selected parameter-derived data and the returned field.

Require bounded completion of the query. If cyclic value-specific memory resolution is not solved, require a precise cycle/depth frontier plus retained known routes. Accepting a clearly labelled partial result here must not weaken fully modeled acyclic cases.

### U01: UnknownMemoryEffectsKeepKnownSubranges

After a known vector copy, introduce an unknown call that may write the buffer; then definitely write field [4,8) and read it.

The later field has exact provenance from that definite write. Other fields remain uncertain across the unknown call. This checks that both stale-value reuse and needless whole-buffer Unknown are avoided.

Add small variants for a maybe-alias dynamic STORE, a volatile boundary, and a second address space with the same numeric address. Assert unknown reasons and range-labelled frontiers. Different spaces must never bind by numeric address alone.

### Byte-order and representation variants

Parameterize S01/S02/S04/B01 where appropriate for little endian, big endian, and missing byte-order metadata. The initial x86-specific S03 remains little endian.

For unknown layout, assert only claims that can be proved without scalar interpretation, such as a matching opaque byte copy. A scalar bit/address map must remain unresolved. Big-endian tests must check different bit coordinates, not merely repeat the little-endian golden under another label.

Use equivalent explicit-SUBPIECE and contained-storage-read variants for supported extraction shapes. Their normalized flow should agree while their witness chains remain different.

## 9. Report requirements

Every future integration case should use the shared snapshot module and generate a checked-in report below tests/reports/, with generated copies below the build tree.

Suggested report order:

1. Scenario, intended machine behavior, independent oracle, and explicit byte/bit coordinate legend.
2. Multiline source sketch with ordinary masks/arrays, rather than ambiguous C/C++ bit-field declarations.
3. Original Low P-code, call graph when applicable, and each function's canonical CFG/DFG.
4. Memory version/copy views and bit-layout visuals.
5. Semantic checks: expected origins, computed transforms, excluded origins, and precision/frontier summary.
6. **Traversal last:** backward/forward Mermaid graphs from selected internal data ranges.

The traversal section stays graph-only, with no node inventory table, matching the existing report convention.

Visualization details:

- Show XMM0[32,64), XMM0_Db, source+4..7, destination+4..7, and byte widths together.
- Use aligned lane diagrams for 16-byte copies and bit lanes for 3/7-bit fields. A compact layout table outside traversal is appropriate.
- Label edges with source and destination ranges and identity/computed/sign-fill/constant semantics.
- Keep arithmetic nodes visible; optionally collapse only transparent moves/extractions with witness labels.
- Visually distinguish payload from address/selector/control edges. Use text labels as well as color.
- Preserve branch guards and call-site routes on their actual edges. Do not draw a union path as if all alternatives co-occur.
- Identify exact mapping, conservative support, declared input boundaries, and incomplete frontiers separately.
- Quote all dynamic Mermaid labels through one escaping helper, including edge labels with brackets, parentheses, masks, and guards.
- Use deterministic IDs and ordering. Keep machine timings out of golden content.

For S05, show the copied vector before and after replacement. For B02/B03, place masked field update and full-word carry behavior in separate diagrams. For I01, group nodes by function and visibly identify the CALL/RETURN-only relay.

These visuals are evidence for assertions. A pretty golden alone cannot establish semantic correctness.

## 10. Independent validation and acceptance gates

### Semantic and traversal oracles

- Use independent byte-array execution for memory copies, overlap, and overwrite ordering.
- Use explicit integer mask/shift formulas for the 3+7 layout; exhaust all 8*128 A/B combinations with at least two preserved-region patterns.
- Exercise signed seven-bit extremes and the unsigned wrap boundary.
- Use basis-bit and distinctive-byte inputs to check 64/128-bit routing, alongside independent symbolic producers.
- Compare exact source/destination ranges, producer identity, selected output width, guards, call-site route, and semantic relation.
- Assert forbidden payload reachability as well as required nodes/edges.
- Check each transfer's forward image and backward preimage against the same independent relation.
- Preserve incomplete/precision distinctions in negative tests; do not "fix" goldens by weakening exact acyclic expectations.
- Do not require the service to constant-fold every expression. Origin and transformation assertions are sufficient.

### Contract, unit, and regression coverage

In addition to the 16 integration scenarios:

- Range normalization, invalid/empty/out-of-width selections, checked endpoint arithmetic, and masks above 64 bits.
- Per-opcode transfer tests, including sign replication, sparse masks, and oversized shifts.
- Constant filler ranges and lower-prefix arithmetic support.
- Overlapping unique storage, architectural register zeroing/preservation, and fully covered vector assembly.
- One-source narrow memory projection, multi-source composition, known writes after uncertainty, and guarded multi-range joins.
- Stale graph references, layout changes, target/body changes, and range-aware cache-key isolation.
- Derived-view deterministic identity, ownership, and snapshot v1/v2 reader behavior.
- Query budgets for ranges, piece fragmentation, alias candidates, and call cycles.
- Telemetry correlation and bounded diagnostics.

### Completion criteria

- [ ] S01-S05 and B01-B05 have exact modeled range mappings wherever identity/extraction/preservation is claimed.
- [ ] Arithmetic transformations retain sound influence, including carry across packed boundaries.
- [ ] Decoder-derived SIMD snapshots resolve contained unique reads and composed register views.
- [ ] I01 preserves both pointer/memory flows and implicit return transit at repeated callsites.
- [ ] C01 retains path correlations; I02 terminates with honest cycle precision.
- [ ] U01 and missing-layout cases never claim unsupported exactness.
- [ ] All 16 reports have reviewed semantic assertions and final graph-only traversal sections.
- [ ] Existing Global DFG cases still pass; any changed precision expectation is individually reviewed.
- [ ] Focused scaling proves graph growth depends on semantic pieces, not one node per bit.
- [ ] Comments, module READMEs, portable contracts, persistence versioning, and telemetry are complete.

## 11. Telemetry and diagnostic plan

Extend the existing global_dfg.query.backward_slice/forward_slice instrumentation through meaningful range-flow boundaries. Proposed stage spans:

| Span | Purpose |
|---|---|
| global_dfg.build.range_transfers | Build compact operation/storage transfer metadata |
| global_dfg.query.value_flow | Own one selected-range query and active operation correlation |
| global_dfg.query.memory_ranges | Resolve demanded memory fragments and alias frontiers |
| global_dfg.query.call_range_binding | Explain a bounded interprocedural binding/effect stage |

Useful bounded attributes include direction, selected bit count, initial range count, transfer/component counts, exact/computed/unknown relation counts, visited states, ranges widened, cache hits, maximum call depth reached, layout availability, and result/reason category.

Log unsupported models, invalid selections, alias/layout barriers, range widening, and budget truncation with the corresponding operation/trace context. Keep detailed witness paths in query results/reports; do not log raw binaries, full payloads, every bit, or enormous guard strings.

Telemetry tests should verify aggregate spans and reason categories for exact copy, dynamic-shift widening, unknown byte order, unknown call, and recursive cutoff. Avoid asserting one span per processed bit or operation.

## 12. Implementation stages

Each stage below is future work. This task only supplies the design.

### Stage 1 — Contracts, layout, and small transfer tests

- [ ] Define bit ranges, transfer/precision roles, derived references, range origins/results, and explicit layout facts.
- [ ] Decide and document snapshot compatibility; add malformed-input and stale-reference tests.
- [ ] Add transfer tests for COPY, extraction/concatenation, masks, extensions, shifts, and arithmetic support.
- [ ] Keep every new field, parameter, helper, and failure path meaningfully documented in English.

### Stage 2 — Local storage SSA and range descriptors

- [ ] Add generic contained-read views and sparse compositions for explicit subrange definitions.
- [ ] Retain architectural register effects as a separate, supplied rule.
- [ ] Build shared forward/reverse transfer access.
- [ ] Establish S03 and B01-B05 before adding complex calls.

### Stage 3 — Memory projection and composition

- [ ] Generalize the current memory probe/fallback into demanded-interval resolution.
- [ ] Support a single containing STORE and correct LOAD snapshot points.
- [ ] Extend to guarded multi-range alternatives with explicit alias barriers.
- [ ] Establish S01/S02/S04-S06/C01/U01 against independent memory oracles.

### Stage 4 — Global range traversal

- [ ] Carry ranges and operation ports through matched call contexts and return continuations.
- [ ] Reuse current pointer/stack/register boundary rules; include layout and ranges in cache identities.
- [ ] Establish I01; require bounded, honest I02 results.
- [ ] Preserve old dependency-slice behavior and add explicit new flow queries.

### Stage 5 — Reports, telemetry, and final validation

- [ ] Add deterministic range-flow rendering through the existing report/snapshot infrastructure.
- [ ] Generate and manually inspect every new report, including both traversal directions and negative paths.
- [ ] Instrument stage boundaries and validate diagnostic categories.
- [ ] Run focused new tests, then the complete Global DFG module suite once at the final milestone.
- [ ] Update source/module/tests READMEs and the service guide with semantics and remaining limitations.

Proposed commands after the test suites exist:

~~~text
build.bat global_dfg --test --gtest_filter=GlobalDfgBitTransfer.*:GlobalDfgSimdAndPackedFlow.*
build.bat global_dfg --test
~~~

Use snapshot rewrite only after inspecting expected differences, then return to verification. A previously conservative overlap test may legitimately become exact only when its entire range and alias/layout conditions are now proved.

## 13. Alternatives, residual risks, and deferred work

| Option | Assessment |
|---|---|
| Delete SUBPIECE/PIECE and connect whole values directly | Loses the selected coordinates and can make unrelated fields appear equal |
| Always split every machine value into bit nodes | Excessive graph size and traversal/report noise |
| Add only hand-written "bit field" pattern matching in class recovery | Duplicates lowering knowledge and leaves other Global DFG consumers without the abstraction |
| Keep operations and add sparse range semantics | Recommended; preserves machine evidence and exposes reusable value flow |

Arithmetic support, sparse-mask fragmentation, path correlations, and pointer aliasing are the main algorithmic risks. A range model alone does not solve general Boolean feasibility or points-to analysis. Unsupported SIMD userops need a separate reviewed semantic model; they cannot be treated as identity just because their widths match.

The class-recovery layer currently records byte-width memory observations. A vector LOAD/STORE is evidence of a wide machine access, not proof of a 16-byte source-language field. Later consumer work may add logical sub-byte field evidence from this value-flow layer, keeping physical access width, logical range, signedness evidence, and transformation provenance distinct. Automatic source-layout reconstruction is not a prerequisite for this plan.

Initial scope can defer arbitrary dynamic permutations, non-byte-addressed targets, atomic/concurrent memory reasoning, and exact cyclic value-specific MemorySSA. Deferral must be visible in result precision and diagnostics. The core 8/16-byte copies, narrower reads, 3+7 packing, masked arithmetic/writeback, and acyclic transitive flows are required precise cases.

## 14. Work performed in this design task

- [x] Reviewed current contracts, builder, resolver, traversal, fixtures, and report conventions.
- [x] Checked original Ghidra operation semantics and concrete x86 SIMD lowering.
- [x] Distinguished confirmed source limitations from unexecuted reproduction proposals.
- [x] Proposed an algorithm, 16 integration scenarios, report requirements, telemetry, and ordered acceptance stages.
- [x] Kept implementation and new test execution outside this task.

The analysis did not run new reproducers, benchmarks, live runtime/RPC operations, or the repository test suite. It did not inspect every SIMD instruction family or prove a universal alias/recursion solver. The linked source observations are the evidence for the proposal; future tests must establish executable behavior.


