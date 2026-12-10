# Global DFG and Class Recovery

**Behavioral specification for a port of ReCode** · [Source snapshot 3e65137a80cdef52727a3e3a7febe0ca98a9efa2](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2) · `re/worker-20261113-new`

Global DFG answers questions about **machine values**. Given a register, a byte interval or selected bits of an SSA value, it finds possible definitions, consumers, control conditions and call routes. Class Recovery uses these answers to build a **Program Semantic Model (PSM)**. It records how machine values are used as objects, fields, pointers, indices and quantities, why each interpretation is plausible and where a stronger conclusion would require more evidence.

A useful first test of a port is a relay that never reads its receiver. A leaf reads four bytes at `receiver + 16`. Its caller contains only a call and a return. The caller's caller reads a marker at `receiver + 32`. The correct result includes a receiver at the otherwise empty relay, four field observations across three views and **zero invented reads**. Section 1 walks through the actual example. Subsequent sections specify the general algorithms that cause it to work.

This document describes the pinned implementation, including its failure paths, conservative approximations, public records, service and runtime boundaries, and regression oracles. It is written for someone starting with a decoder, an indexed program and a language capable of representing fixed-width bit vectors. Links are for auditing. The algorithms and examples below do not require a checkout to understand. The last appendices distinguish logical equivalence from compatibility with a particular persisted byte stream.

## Reading guide

**Machine facts and Global DFG**

- [1. Contracts and a complete first example](#1-contracts-and-a-complete-first-example)
- [2. Build one isolated Global DFG](#2-build-one-isolated-global-dfg)
- [3. Publish, revise and reload the program](#3-publish-revise-and-reload-the-program)
- [4. Resolve machine state and interprocedural effects](#4-resolve-machine-state-and-interprocedural-effects)
- [5. Slice, project bits and recover contextual evidence](#5-slice-project-bits-and-recover-contextual-evidence)

**Class Recovery and durable models**

- [6. Building a Program Semantic Model](#6-building-a-program-semantic-model)
- [7. Recovering objects, fields and packed views](#7-recovering-objects-fields-and-packed-views)
- [8. Dispatch, calling conventions and interprocedural field views](#8-dispatch-calling-conventions-and-interprocedural-field-views)
- [9. Current memory, pointer targets and public queries](#9-current-memory-pointer-targets-and-public-queries)
- [10. Type evidence, shared storage and directional propagation](#10-type-evidence-shared-storage-and-directional-propagation)
- [11. Regular type graphs and recursive pointer constraints](#11-regular-type-graphs-and-recursive-pointer-constraints)
- [12. Source identity, snapshot encoding and durable publication](#12-source-identity-snapshot-encoding-and-durable-publication)
- [13. Query indexes, result pages and memory bounds](#13-query-indexes-result-pages-and-memory-bounds)

**Integration and verification**

- [14. Integrating the services with a live project](#14-integrating-the-services-with-a-live-project)
- [15. The separate candidate-driven recovery example](#15-the-separate-candidate-driven-recovery-example)
- [16. Reproduce the evidence and test a new implementation](#16-reproduce-the-evidence-and-test-a-new-implementation)

**Reference appendices**

- [17. Language-neutral service and record dictionary](#17-language-neutral-service-and-record-dictionary)
- [18. Regression index for the port](#18-regression-index-for-the-port)
- [19. Acceptance order and source map](#19-acceptance-order-and-source-map)

## 1. Contracts and a complete first example

### 1.1 Products and authority

```mermaid
flowchart TD
  P["Decoded instructions and flow"] --> L["One immutable CFG and DFG per function"]
  A["ABI and register effects"] --> L
  L --> Q["Demand queries over local graphs"]
  T["Call targets and query overlays"] --> Q
  D["Mapped bytes and relocations"] --> Q
  L --> S["Semantic occurrences and local evidence"]
  Q --> S
  S --> R["Contextual memory, type and dispatch facts"]
  R -->|"new candidate targets"| T
  R --> M["Immutable PSM with proofs and frontiers"]
  M --> V["Group, field, relation and type views"]
  Q --> X["Separate test analyzer with caller-supplied roots"]
```

| Layer | Input authority | Result and ownership |
|---|---|---|
| Decoder / project adapter | Instruction addresses, byte provenance, CFG metadata, Low P-code, function boundaries, explicit machine contracts | A detached body and revision per function. High P-code, C text, names and prototypes inferred by a decompiler cannot establish a fact. |
| Global DFG | One such body per installed function, an independently mutable target registry, optional lazy machine data | Immutable local bodies, virtual caller/callee bindings, resolvers, slices and range-aware transitions. A query can add evidence without editing the local graph. |
| Class Recovery | A coherent inventory, source manifest, machine data, build policy, optional exact external contracts | Program-wide occurrences, relations and their proofs, current-memory alternatives, layouts, type constraints, uncertainty, and durable query indexes. Roots emerge from machine observations. |
| Test-only simple recovery | Explicit candidate receiver storage, family key and scan interval | Generic base/variant and nested layouts useful for checking DFG queries. This has a different API and different identity rules. |
| Runtime | Project revision, durable writer ownership, product generations, optional previous bundle | Sealed view over matching products. A response needs the generation that gives its IDs meaning. |

Use these distinctions when an example conflicts with a tempting simplification.

- **Exact bits** answer which bit positions are equal. **Dependency** answers what can influence a result. Multiplying a value by two, inverting its bits, reinterpreting it as an address and forwarding it unchanged have different consequences.
- **An address** identifies a location only within its space and applicable activation or epoch. A load produces a value distinct from its address. A pointer-valued slot is a field of the parent. Following that pointer establishes another view. Adding a constant to the parent can select an inline subobject.
- **Same object**, **may alias**, **compatible layout**, **assignable type**, **same type** and **same semantic quantity** are separate claims. Never implement the model with one equivalence relation.
- **Completeness** belongs to the question and its captured environment. A route can have an exact map yet be just one possible route. A partial answer can contain precise information. Distinguish a proved empty set, an uncovered value, an unexamined continuation and a rejected request.
- A **frontier** is an explicit place where analysis stopped or a prerequisite was missing. Retain the reason, available node, context, range and witnesses. Exhausting a page is ordinary continuation. Exhausting a search budget can change the meaning of the result.

### 1.2 Machine input for an independent implementation

Use exact integers. Address = (address-space name, unsigned 64-bit offset). Storage = (space, offset, unsigned 32-bit size in **bytes**). A function key pairs its stable entity identity with the entry address. A function snapshot supplies its key, owned instruction ranges or starts, available block/flow and external, thunk and no-return facts. Keep the underlying key even if a display name changes. An instruction owns its entity/address, length, optional exact bytes, flow kind, targets, fallthrough and terminal flags, and a sequence of Low P-code operations attached to its address. Retain original ordering, ordinal and source-operand metadata. One machine instruction may yield several operations.

An operation has an opcode, optional output storage, ordered input storage, optional memory space, volatile and atomic flags. `const` storage encodes a literal in the offset. `register` names language-resolved slices. `unique` names temporaries. Machine RAM and stack spaces require distinct coordinates. The width is meaningful even for a literal such as `0xff`. Sign-extend displacements from their original width and check address arithmetic before adding a width or displacement. Infinite-precision host arithmetic must reproduce truncation of operations on fixed-width vectors.

| Form | Interpretation at the interface |
|---|---|
| `COPY(dst, src)` | One input, output defined from the same bits if the widths and mapping permit. |
| `LOAD(spaceSelector, address) -> value` | Memory width comes from the output. Preserve the space independently of the address expression. |
| `STORE(spaceSelector, address, value)` | Content width comes from the stored value. Keep the order relative to loads, other stores and calls. |
| `CBRANCH(target, condition)` | Target and condition have different roles. Keep the taken and complement routes distinct even when destinations coincide. |
| `CALL(target)` or `CALLIND(targetExpression)` | The absence of explicit high-level parameters does not imply an empty machine input set. Demand actuals at the call point. |
| `RETURN(controlTarget)` | A return operation can end the path with no payload operand that identifies the result register. Resolve the requested machine location at eligible exits. |
| `PIECE(high, low)` and `SUBPIECE(value, n)` | Low part starts at bit zero. The latter drops `8*n` low bits. Scalar bit numbering is independent of memory byte order. |

**Windows x64 profile used by the core adapter.** Resolve every storage by the active language. Profile `microsoft-x64.windows.v1` uses compiler spec `windows`. Argument positions 0–3 have integer/pointer alternatives RCX, RDX, R8, R9 and floating alternatives XMM0_Qa through XMM3_Qa at those same positions. The second argument as a float uses XMM1_Qa. Variadic floating mirroring is enabled. A 16-byte vector argument is indirect under this profile. Return alternatives at ordinal 0 are RAX, XMM0_Qa and XMM0 for integer/pointer, floating and vector respectively. Its explicit nonvolatile GP set is RSP, RBX, RBP, RSI, RDI, R12–R15. Also preserve the complete 16-byte XMM6–XMM15 slices, excluding the upper YMM and ZMM extensions. Shadow space is 32 bytes, first stack argument is at entry SP + 40, alignment 8. With an 8-byte pushed return address this maps to pre-call SP + 32. A hidden result pointer can occupy position 0. Keep a receiver in position 1 separate.

A missing required register prevents construction of the complete profile. Reject invalid or wrapping slices, empty profile/spec IDs, zero or non-power-of-two stack alignment, invalid classes, duplicate (ordinal, class) within either direction, more than 256 argument plus return slots, or more than 256 preserved ranges. Preserved ranges must be strictly ordered by (space, offset, size). Machine effect facts can separately supply stack pointer, pushed size, convention authority, volatile/preserved storage and register-write rules.

### 1.3 Trace a receiver through an empty relay

The `CallOnlyRelayDiscoversImplicitAbiFormals` fixture uses `register:0x8:8` for RCX. The following notation gives each line one ordinal-zero instruction. Offsets in the operations below are hexadecimal. The size suffix gives bytes. All bodies end with a return and the calls have known direct targets.

```text
leaf at 0x9ed000                         relay at 0x9ee000
  a:8 = INT_ADD RCX:8, 0x10:8              CALL 0x9ed000
  x:4 = LOAD space1, a:8                   RETURN 0
  RETURN x:4

outer at 0x9ef000
  b:8 = INT_ADD RCX:8, 0x20:8
  y:4 = LOAD space1, b:8
  CALL 0x9ee000
  RETURN 0
```

1. Build local graphs. The leaf has three operations and five values. The relay has two operations and two values. The outer function has four operations and seven values. There is no RCX use in the relay's local instructions.
2. The leaf exposes an entry-relative read at +16. Ask which actual feeds its receiver. Search the relay **before** its call. The demand reaches the exact entry slice. Represent it in the semantic model by one `implicit_entry_port` with the relay's function and RCX storage. Do not append a value to the frozen relay graph.
3. Resolve the outer call's supply to that same port. Retain two `call_argument` relations with distinct boundaries. Resolution in the opposite direction must preserve the same pairing.
4. Project the leaf observation once into the relay and again into the outer view. Preserve the immediate prior field, the original machine field, the actual and the call operation. Zero adjustment preserves the offset. The outer marker is a separate machine read.

```mermaid
flowchart TD
  O["Outer RCX"] -->|"call at outer"| R["Relay symbolic RCX"]
  R -->|"call at relay"| L["Leaf RCX"]
  O --> M["Marker at +32, must"]
  L --> F["Field at +16, must"]
  F -.->|"project once"| P["Relay +16, may"]
  P -.->|"project again"| Q["Outer +16, may"]
```

The checked-in result is complete with 3 functions, 9 operations, 14 values, 1 symbolic port, 2 physical accesses, 2 call-input queries, 0 return queries, 26 relations, 4 field observations, 25 type uses and 0 frontiers. The group labels in that report are G0 for the leaf, G4 for the relay and G1 for the outer receiver. The two projected observations are MAY. A complete search did not turn them into unconditional physical accesses.

### 1.4 How to compare ports

First compare stable function identities, node kinds, instruction addresses and ordinals, storage slices, typed edges and normalized intervals. Compare alternatives as sets **within** a route, preserving the order of steps **along** the route. Normalize process-local tokens only after checking that stale and mismatched tokens are rejected. Next compare proof composition, certainty, obligations, affected scope, truncation flags, group membership and query results. Finally compare deterministic ordering, digests, snapshots and generated text if interoperability is required. A port that prints the same number of fields while losing the route to a STORE fails the behavioral test.

## 2. Build one isolated Global DFG

The permanent unit is an immutable function revision. It contains a decoded control-flow graph (CFG), a sparse single-assignment graph over storage slices, memory observations, call boundaries and local summaries. A global edge is generally a query result. Installing the same callee at three call sites creates one callee body and three ways to enter it. A global query can traverse a storage location which never became an SSA node in an intermediate function. Requiring a permanent parameter node in every transit function breaks this property.

### 2.1 Input, identity and ownership

Use unsigned 64-bit offsets, revisions and local graph IDs. Check arithmetic before narrowing or adding interval endpoints. A storage location is an address space, byte offset and byte width. Offsets in different spaces are incomparable. Byte and bit intervals below are half-open. The local graph schema is **7**. The portable input schema has its own version.

| Entity | Key and required payload |
|---|---|
| Function | Stable entity plus entry address. The internal string is `entity@space:offset`, with decimal offsets. Several identities can share an entry. |
| Local reference | Function, graph version, local ID and an operation/value discriminator. Use separate 1-based counters for blocks, edges, operations, values and accesses. ID 0 is reserved for the synthetic CFG source where applicable. |
| Global memory reference | Space, start address and byte size. When present, equality uses this triple alone. A local node cannot equal a global one. |
| Instruction and operation | Instruction address and zero-based 32-bit P-code ordinal, original opcode, ordered raw inputs, optional raw output, memory attributes. The operation also owns its block, bound input value IDs and optional output/access IDs. |
| Value | Kind, optional storage, defining operation, literal, ordered input IDs, parallel PHI edge IDs, optional composition rule or call site, and reverse uses. Each use names the consumer ID, operand ordinal and whether the consumer is a value. |
| Call boundary | `entity@space:entry/g:version/call:instructionOffset:pcodeOrdinal`. Keep block, operation, kind, SSA target, optional literal target, and before/after positions on the same operation. Target knowledge is separately versioned. |

The function input includes a function snapshot with instruction membership, decoded instructions, explicit successors, nonzero body revision (default 1), a CFG completeness claim (default true), optional machine-effect and calling-convention profiles, optional memory endianness and optional persisted source manifest. Keep missing byte order distinct from little endian. Reject an empty identity or entry space, zero revision, invalid ABI or manifest. Filter instructions to the entry space and, when nonempty, the exact declared instruction-start set. Sort by address. Reject an empty result, duplicate addresses, zero instruction lengths and zero-width operands or outputs. Layout gaps need explicit flow information. The batch result follows input order. Function order can change assigned revision numbers, while the staged no-return decision uses the whole batch.

```mermaid
flowchart TD
  I[Filter and order instructions] --> M[Capture byte provenance]
  M --> C[Build CFG and mark cycles]
  C --> D[Dominators and control dependence]
  D --> O[Copy Low P-code and identify calls]
  O --> B[Allocate demanded call barriers]
  B --> V[Allocate outputs then bind input values]
  V --> R[Complete register compositions]
  R --> A[Normalize memory accesses]
  A --> G[Compute textual and typed guards]
  G --> S[Summarize input use and index graph]
```

**Source provenance.** Capture this before discarding instruction bytes. Define `C(x)` as decimal byte length, a literal colon, then the bytes of x. Convert integers to unsigned decimal strings before framing. A coordinate is `C(function-relative) C(address-entry)` if in the entry space at or above entry, otherwise `C(absolute-address) C(space) C(offset)`. Digest a raw domain string followed by framed components with SHA-256, format lowercase hex, then prepend the indicated textual prefix.

* For each instruction start with `recode.global_dfg.source_instruction.v1`, then coordinate, length, architecture, mask length, mask bytes if nonempty, byte count and bytes if nonempty. Use prefix `gdf-source-instruction-sha256-v1-`. Exact means observed byte count equals decoded length.
* Start the manifest with `recode.global_dfg.source_body_manifest.v1` and code space. Append for each instruction its coordinate, length, `exact-bytes` or `incomplete-bytes`, observed length and instruction ID. Prefix the digest with `gdf-source-body-manifest-sha256-v1-`. Count instructions, exact instructions and observed bytes, saturating the byte sum. Only for complete coverage hash the resulting manifest ID string itself and prepend `gdf-source-body-sha256-v1-`.
* Group adjacent exact instructions into maximal ranges, breaking at gaps and incomplete encodings. For each use `recode.global_dfg.source_body_range.v1`, code space, then coordinate, length and instruction ID per member. Prefix with `gdf-source-body-range-sha256-v1-`. Retain start, bytes, instruction count and ID. A persisted manifest can restore provenance without raw bytes. Validate the prefixes and 64 lowercase hex digits, counts, completeness and optional complete ID agreement, up to 1,000,000 positive sorted non-touching ranges without overflow, exact count totals and covered bytes no greater than observed bytes. Recheck each range against consecutive instruction starts and decoded widths in the owner. Layout validation alone cannot authenticate bytes absent from a snapshot.

### 2.2 CFG construction and control dependence

1. Prefer decoded flow. If absent, infer branch, conditional branch, indirect branch, return, call or indirect call from the final P-code operation. Prefer the decoded target. A constant first operand of the last operation can identify an in-body target. Flag an unmodeled, incomplete CFG for P-code branches lacking a terminal decoded machine target, except a terminal indirect branch with complete explicit successors. In particular, an intra-instruction branch cannot be simulated by blindly interpreting a P-code relative offset as a machine address.
2. Leaders are the first sorted instruction, any in-body branch or explicit target, and the instruction following a flow, a terminal instruction, a gap or an explicit successor source. Reject an explicit source outside the body. Build consecutive blocks and insert the synthetic unconditional entry edge from 0 to block 1. Every edge has a unique ID and an ordinal in its source's successor list and, where local, in its destination's predecessor list. Preserve parallel edges. Keep predicate, optional case, expression, transfer kind, optional external target and optional typed condition.
3. Explicit successors take precedence. Keep normal, exceptional and non-returning transfers distinct. A missing destination address opens the CFG. An unknown predicate or expression beginning with `unknown` flags unmodeled flow even if the destination is present. A known external target is representable without inventing a local block. A call with only exceptional continuations still gets its ordinary fallthrough when allowed. For a known unconditional no-return call remove normal continuations, retain exceptional edges and emit a non-returning external edge. Conditional calls retain a possible continuation. No exception type is inferred.
4. Otherwise emit a local unconditional edge or known external transfer, both arms of a conditional when possible, or an unknown edge for an unresolved branch, indirect target or unsupported terminal transfer. A return ends the block. For ordinary fallthrough require adjacency, except that a call can continue at the next sorted block. An unexplained fallthrough gap is incomplete. An unresolved terminal remains an open frontier, even if another block looks disconnected.
5. Mark DFS edges to active ancestors as back edges and their destinations as loop headers. Compute immediate dominators on deduplicated local adjacency with a virtual entry, using a DFS semidominator algorithm or an equivalent implementation. At a join with at least two distinct real predecessors, walk each predecessor up to but excluding the immediate dominator, adding the join to each dominance frontier. Sort and deduplicate frontiers. Dominance is complete only with explicit entry, full reachability and complete CFG.
6. Reverse-walk from local sinks and external exits to mark blocks capable of terminating. Compute immediate postdominators in the reversed graph with a synthetic exit, allowing virtual exit routes for regions unable to reach a sink. A reachable loop header, missing exit reachability or incomplete dominance prevents claiming complete postdominance. For each multi-successor controller and local outgoing edge, ascend from the successor to the controller's immediate postdominator, excluding the join. Record on each visited block the controller, exact edge ID, expression and proof completeness. Use the edge ID to read its final SSA guard after condition refresh.

### 2.3 Operations, call barriers and sparse SSA

Snapshot operations in instruction/ordinal order. Keep direct indexes by operation, position in block, value, access, call site and LOAD output storage. A CALL is direct with a constant target or a same-space decoded direct/conditional call target, otherwise unknown. CALLIND remains indirect. A terminal BRANCH or BRANCHIND with a proven out-of-body target is a tail boundary. A terminal, non-fallthrough indirect branch with no explicit successors also gets an unresolved tail boundary. A local switch stays local. Record a constant raw target when available, otherwise the decoded direct CALL target. Once operands are bound, input zero supplies the target value.

Treat every space except `const`, `unique`, `iop` and `fspec` as machine storage for entry discovery. For every call and distinct machine input slice in the function, search from immediately after the call, tracking block and next ordinal. Examine reads before writes. Any overlapping read demands a `call_effect` value for that slice. Stop a route at a fully covering write or the next boundary, and follow local CFG successors otherwise. Allocate these barriers in boundary order and lexical `space:offset:size` key order. A barrier records which call might produce the value. Its presence proves neither clobber nor return.

Allocate one `operation_output` per raw output before wiring any input, including loop-carried definitions. Intern constants by full storage, using the offset as literal. Separately intern `local_entry` and `unknown` per slice. For each nonconstant input use the following demand algorithm. Never substitute a neighboring register just because its bytes overlap.

```text
readBefore(block, ordinal, S, active):
    scan earlier operations in this block newest first
        exact output S            -> its value
        overlapping output        -> compose according to profile or return unknown(S)
        call with barrier for S   -> its barrier
    key = (block,S)
    if key in active: return reservePhi(key)
    if no predecessors: return entry(S) for machine storage, otherwise unknown(S)
    if multiple predecessors: reservePhi(key), reuse it when already populated
    visit incoming edges in ordinal order with key active
        source 0 -> entry(S) or unknown(S) as above
        otherwise -> readBefore(source, endOfBlock, S, active)
        append every edge and value to the reserved PHI, including duplicate values
    if a PHI was reserved, including by recursion, return it
    otherwise return the single incoming value
```

Record reverse uses for both ordinary operands and value-to-value links. While binding operands, collect distinct entry origins by recursively following value inputs and already linked defining-operation inputs with a visited set. Emit a local read per origin, consuming operation and operand ordinal. A PHI is indexed by block and exact storage. Its incoming edge array is essential for guard recovery.

A partial write requires a machine rule matching both the actual written slice and requested full slice, with containment in the same space. Reserve a `register_composition` per operation and full storage before recursion. Preserve mode takes the prior full value and new written value, in that order. Zero-extend mode requires matching base offsets and takes only the new value. Build rule-defined larger compositions even without a later local read, so a caller can query them. Missing rules leave overlaps unknown.

```mermaid
flowchart TD
  E[Entry R] --> P[Prior full R]
  P --> A[Preserve composition]
  W[Write low byte] --> A
  A --> J[PHI for R]
  X[Write low word] --> Z[Zero extend by rule]
  Z --> J
  J --> U[Use of R]
  L[Incoming edge IDs] -.-> J
```

For LOAD and STORE retain space, operation, access ID, flags for volatile/atomic, address value at ordinal 1, and content with width from the LOAD output or STORE input 2. Link the preceding access in operation order as a compact candidate and flag unknown effect after a call or with incomplete CFG. This index alone cannot prove reachability. For the initial address normalization, recursively strip INT_ADD with a constant on either side or INT_SUB by a constant on the right. Sign-extend the literal at its declared 1–8 byte width and check signed 64-bit negation and addition. Join equal PHI coordinates, otherwise use the PHI's own storage at offset zero when available. Other definitions normally start a new storage base at zero. Dynamic addends, cycles, depth 64 or overflow lose the displacement. Cache successful coordinates. A symbolic storage base can be overwritten, so later alias proofs must recheck its SSA identity.

### 2.4 Guard construction and the input-use lattice

For inferred taken/not-taken edges inspect the last CBRANCH's second input. Keep explicit successor expressions as supplied. Render constants, nonzero entry tests, SSA identities, comparisons, COPY, BOOL_NEGATE and compound boolean AND/OR. Complement the fallthrough condition. Retain a typed predicate for an entry test or binary INT_EQUAL, INT_NOTEQUAL, INT_LESS, INT_LESSEQUAL, INT_SLESS or INT_SLESSEQUAL through COPY and BOOL_NEGATE. Preserve tested SSA value, comparison operation, operands, widths, signedness and inverse operator. Never split an unsupported compound boolean into unconditional atoms.

* **Readable guard.** Start entry at true. Iterate block guards from predecessor guards conjoined with edge expressions. Sort and deduplicate paths before OR. Empty known reachability means `unreachable`. Missing paths under incomplete control produce `unknown(cfg_path)`. Widen incomplete/back-edge contributions. Use the 512-byte condition and rendered join checks, at most eight distinct paths per textual join, and at most block count plus one passes before loop widening. Mark the result exact under CFG only if control, path and expression are complete.
* **Typed guard.** Topologically process the graph excluding back edges, choosing the lowest ready block ID. One alternative is one conjunction of (predicate, controlling edge) atoms. Extend each incoming alternative separately. A nontrivial untyped edge makes that alternative incomplete while preserving its other necessary atoms. A back edge, missing route, incomplete CFG or path truncation also compromises route coverage. Retain up to 64 alternatives per block and explicitly mark incompleteness on exhaustion. Share immutable alternatives among operations. Track `typed_alternatives_complete` and `typed_route_coverage_complete` independently. A textual join can overflow while the typed paths are still exhaustive.

To reproduce textual guards in reports, print constants and entries as `space:offset:size` and ordinary comparison operands as `value:vID[space:offset:size]` when storage is available. Use `==`, `!=`, `<s`, `<=s`, `<u` and `<=u`, inverting simple comparisons on fallthrough. For example, `value:v2[unique:77848:4] == const:2:4` points back to a particular value, even if the same unique bytes appear elsewhere. For service-level conjunctions remove redundant outer parentheses, split only top-level ANDs, discard true, preserve OR grouping, deduplicate factors in encounter order and propagate an unknown factor. Return `unknown(guard_expression_budget)` on excess length.

For local input summaries, track all machine operands, outputs and recorded entry reads plus individual bytes of nonwrapping ranges up to 256 bytes. Oversized or invalid tracked intervals are unknown. Start with the live-unread state at entry. Propagate sets by union across predecessors and transfer in operation order. A recorded overlapping read changes live to read. A subsequent covering write changes only still-live to killed. An overlapping demanded call barrier adds killed and opaque possibilities while retaining the live possibility. Iterate to stability with the builder's `4 * blockCount + 4` pass threshold. Inspect reachable successor-free exits and back-edge sources to include divergence. A read on every such route with complete analysis yields **must**, some read yields **may**, absence with opaque uncertainty yields **unknown**, otherwise **proven_no**. Incomplete CFG or no sampled exit/cycle yields unknown. For `local_may_read_input`, use the exact summary first, then combine overlapping byte rows with priority must, may, unknown, proven_no. With no byte rows, an overlapping unknown or incomplete CFG prevents a negative conclusion.

## 3. Publish, revise and reload the program

### 3.1 Revision domains and transactional publication

Keep four identities separate. A process-local service instance distinguishes otherwise identical generations. An immutable function graph has a revision. The target snapshot is the coherent program epoch and also advances for graph and image publications. The machine-data revision independently pins loader reads. Individual target rows have their own revision, distinct from an optional producer sequence.

```mermaid
sequenceDiagram
  participant W as Writer
  participant S as Service
  participant D as Body store
  participant Q as Query
  W->>S: Stage inputs and no-return changes
  S->>S: Build requested and dependent graphs
  S->>D: Write immutable revision records
  S->>S: Reserve result handles
  S->>S: Publish metadata and indexes under lock
  Q->>S: Acquire function at revision
  S->>D: Read cold record outside state lock
  D-->>S: Checksummed canonical input
  S->>S: Rebuild and revalidate revision
  S-->>Q: Exact body or stale result
```

* Serialize publishers. `build_function` and `build_functions` select `max(nextGraphVersion, input.bodyRevision)` and advance the counter beyond it. Resolve the default ABI into any function lacking its own profile. A failed stage may consume revision numbers. An empty batch succeeds without publication. Reject duplicate functions in a batch. Stage before modifying the visible inventory.
* `restore_function_at_revision` requires a positive exact graph revision below the unsigned maximum, matching the input revision, plus a separately supplied positive source revision. Reject a different installed revision of that function. Advance the allocator high-water mark while allowing exact revisions to arrive out of order.
* Maintain identity and explicit no-return counts per address. An entry qualifies iff its count is nonzero and all identities there are no-return. Compute the delta against the entire staged inventory. When qualification changes, rebuild affected installed direct callers at fresh graph revisions using their original source revisions, excluding those already being rebuilt. Apply the same rule on `remove_function`. The local builder consults constant CALL/CALLIND operands and this entry set, independently of later query overlays. Changing only virtual target rows cannot rewrite the local CFG.
* Persist staged inputs if a store exists. Reserve externally visible result handles before commit. On an error leave the published inventory unchanged. A failed stage may have produced unreferenced immutable records. Under the state lock replace bodies, manifests, returnability facts and metadata, invalidate old caller-owned sites and contributions, refresh indexes and advance the epoch. Readers holding old immutable handles can finish inspecting them. A versioned lookup must never silently retarget an old ID.
* Index function keys by entry, direct callers by entry, sites by owner, owner and compact boundary facts by site, incoming sites by target and targets by site. Keep reachable absolute memory intervals by space. Append-only simple batches can update touched metadata incrementally. Rebuild the affected relation when bodies, calls or indexed memory dependencies change. A late target installation must repair the reverse relation as well as forward lookup.

For `get_function_inventory_page` use lexical function keys, default 256 rows, valid 1–4096. Initial cursor fields are empty/zero. Return function, revision, operation/value/access/boundary counts, continuation key, total count and all generation pins. Resume strictly after an installed key on the same service and both unchanged epochs. Reject malformed cursors and stale generations. `get_function_inventory_snapshot` is a small-program convenience. Preflight metadata, acquire and recheck bodies, retry snapshot races up to three attempts. Default ceilings are 256 graphs and 128 MiB. On failure return an empty incomplete inventory with a reason.

`get_local_graph` yields an externally retained handle. `lease_local_graph` also charges one of 128 default concurrent leases until release. All public handles share limits of 65,536 owner handles and 2 GiB of estimated unique pinned bodies. Copies sharing an owner do not charge another owner. Refuse excess acquisition. The internal approximate LRU defaults to 512 MiB and can be disabled with zero. Its estimates include graph containers, nested rows and indexes. It can drop its own reference immediately upon a lease request. Coalesce concurrent cache misses and reload by immutable key and revision. Validate record digest, function, graph revision and source manifest. Without a store retain canonical inputs in a separate catalog. With a store, surface corrupt or missing records. For cold query handoffs capture versions, release the state lock, acquire the exact body, reacquire the lock and verify the epoch. A race yields conflict or an incomplete traversal, commonly `stale_target_snapshot`. Do not combine results from opposite sides of that race.

### 3.2 Target relation and analysis sessions

`update_call_targets(site, functions, residual, sequence?)` replaces the explicit site row. `update_call_targets_at(caller, instruction, entries, residual, sequence?)` requires exactly one transfer at that instruction in the current owner revision. Reject ambiguity and an absent site. Both forms deduplicate. Preserve address candidates even before bodies exist. Compare sequenced updates by unordered function set, entry set and residual. Reject lower sequences and different facts under the same sequence. For equal facts with a nondecreasing sequence, update the sequence without changing the row revision or epoch. Unsequenced replacement is an unordered override. A real publication increments the row counter, refreshes incoming links for that site and advances the epoch.

`replace_analysis_call_targets(producer, facts)` atomically replaces the entire contribution of a nonempty producer. Allow any subset of installed sites, each at most once. Sort and deduplicate both candidate lists, retract omitted rows and avoid a revision change for identical data. These derived rows are transient.

```text
effectiveTargets(site, policy):
    base = explicit row if present, else decoded direct entry if present
    if no base: start with no candidates and residual=true
    expand entries to every installed identity at that address
    absent entry or missing named body adds residual uncertainty
    extra = query overlay row if an overlay is bound
            otherwise all published analysis rows for this site
    if extra exists and base absent: start merging with residual=false
    union candidates, OR residual flags, include missing-body uncertainty
    take maximum contributing revision or overlay epoch
    sort and unique installed functions and known entry addresses separately
```

An overlay replaces the published **analysis layer** for that query, even at sites omitted by the overlay. A manual row overrides the decoded default. `get_call_targets` returns installed functions, entries, explicit-overlay presence, residual, revision and external sequence. `get_call_site_snapshot` adds caller, graph revision, boundary and program epoch. A candidate list plus residual still admits unseen targets.

A target overlay carries session ID, source target snapshot, positive local epoch, rows by site and reverse lists by candidate entry. Build reverse lists from both named functions and address-only candidates, sorting and deduplicating sites. A memory overlay has analogous pins, a map from (function, graph revision, access ID) to region coordinates, stack-binding counts and at most 65,536 exact no-write addresses with nonempty spaces. Bind both atomically through a target environment containing session, service and both inventory revisions. Binding copies the expected service, target epoch and overlay references into the policy. Reject foreign, stale or internally divergent environments, including changed overlay references. Invalid identities and zero epochs are malformed. Result-returning methods report typed errors. Traversals can instead report `invalid_analysis_target_overlay` or `stale_analysis_target_overlay`. Never mix mutable, partially rebuilt reverse lists into an existing session.

### 3.3 Image bytes, relocations and reproducible identities

`replace_machine_data` sorts nonempty mapped regions per space, rejects overlaps and wrapping intervals or total byte counts, and requires each nonoverlapping relocation to fit entirely in one mapped region. Width is 1–16 bytes. Preserve place, width, optional target, signed addend and formula. Absolute, relative-to-place and image-relative formulas require a target. Unknown is a separate formula. Store read-only, executable, optional endianness and readable flags. Publish the manifest and increment both revisions. A replacement provider must have a manifest matching its own version. Reject older generations and changed content under the same generation. An equivalent provider swap at the same version can leave the epoch unchanged.

`get_machine_data_manifest` and `read_machine_data` support expected revisions. Reads require nonempty space, nonzero size, checked endpoint, size within the caller's cap (default 4096 bytes) and at most 1 MiB. Intersect the request with ordered regions. Emit chunks at request-relative offsets, preserving permissions and byte order. Include overlapping relocations and the relocation-inventory-complete flag. A hole yields no chunk. Unreadable mapped bytes still contribute to mapped count. Only full readable coverage sets complete. Validate external providers' returned request coordinates, versions, ordered nonoverlapping chunk bounds, sums and completeness.

For artifact comparison, use the framing `C` from §2.1 and lowercase hexadecimal SHA-256, written `H`.

1. Prefix the raw region digest with `gdf-machine-data-region-sha256-v1-`. For the normalized region use prefix `gdf-machine-data-region-relocation-normalized-sha256-v1-`. With no relocations use the same raw digest. Otherwise replace covered bytes with zeros and stream 65,536-byte chunks including a final short chunk. Initial state is `recode.global_dfg.machine_data_normalized_bytes.v1`. For each zero-based chunk i set state to `H("recode.global_dfg.machine_data_normalized_step.v1" + C(state) + C(H(chunk)) + C(i))`. Finish with `H("recode.global_dfg.machine_data_normalized_finish.v1" + C(state) + C(chunkCount) + C(byteCount))`.
2. Start the inventory material with `recode.global_dfg.machine_data_manifest.v3`. In space/offset order append individually framed space, offset, size, both prefixed region IDs, read-only bit, executable bit, byte-order code (unknown 0, little 1, big 2), readable bit. Then for each ordered relocation append framed space, offset, width, kind (absolute 0, relative-to-place 1, image-relative 2, unknown 3), target presence, target space and offset when present, and signed decimal addend. Prefix the total digest with `gdf-machine-data-inventory-sha256-v3-`.

### 3.4 Durable records and portable snapshots

A body locator is the lowercase SHA-256 of raw `global-dfg-function-body-record-locator.v1` followed by framed entity, entry space, entry offset and **graph** revision. File stores accept only 64 lowercase hex digits and use `<locator>.gdfbody`. Limit nonempty records to 128 MiB. Write a unique pending file in the same directory, flush before atomic rename, clean up failures and accept an existing locator only for identical bytes. Explicit erase is idempotent for absent records. Never delete superseded bodies merely because one service evicted them.

Use compact JSON with sorted object keys, UTF-8, exact unsigned integers and null for absent optional fields. Body envelopes write `schemaVersion=7`, `function` and `functionDigest`. The digest is `global_dfg_function_input_sha256_v1_` plus SHA-256 over the canonical reserialization of the inner function object. Accept record versions 1–7 and require the checksum from 7. Whole-program snapshots write version 6 and read 1–6. The following field lists give the nested wire vocabulary.

| Object | Members |
|---|---|
| Address, storage, function key | `space offset`, `space offset size`, `entity entry` respectively |
| Whole program | `schemaVersion defaultCallingConventionProfile functions callTargets machineDataRegions machineDataRelocations` |
| Function input | `function name noReturn instructionStarts bodyRevision cfgSuccessorsComplete effectProfile callingConventionProfile memoryBigEndian sourceBodyManifest explicitSuccessors instructions` |
| Manifest and range | `manifestId completeContentId instructionCount exactInstructionCount observedByteCount exactByteCoverageComplete exactRanges` and `start sizeBytes instructionCount contentId` |
| Instruction and flow | `address length flow pcodeAddress operations` and `kind target indirectTarget fallthrough terminal` |
| Operation | `opcode output inputs memorySpace volatileAccess atomicAccess sequence sourceOperand` |
| Explicit edge | `source target predicate transferKind caseValue guard` |
| Effects and write rule | `id returnAddressSize stackPointer preserved volatile registerWriteRules conventionEstablished` and `written full mode` |
| ABI and slot | `id compilerSpecId argumentRegisterSlots returnRegisterSlots calleePreservedRegisters shadowSpaceBytes firstStackArgumentOffsetFromEntrySp stackArgumentAlignment variadicFloatRegisterMirror` and `ordinal valueClass storage` |
| Target | `caller instruction pcodeOrdinal candidates candidateEntries residualUnknown sourceChangeSequence` |
| Image region and relocation | `start bytes readOnly executable memoryBigEndian readable` and `place widthBytes target addend kind`. Bytes are integers. Formula strings are `absolute`, `relative_to_place`, `image_relative`, `unknown`. |

Numeric enumerations start at zero in the following orders. Flow is none, branch, conditional branch, conditional call, call, indirect branch, indirect call, return. Edge predicate is unconditional, taken, not taken, switch case, default, unknown. Transfer is normal, exceptional, non-returning. Write mode is preserve or zero extend. ABI class is integer/pointer, floating, vector. Preserve the Low P-code opcode numbers below, including the hole at 45.

```text
 0 UNKNOWN COPY LOAD STORE BRANCH CBRANCH BRANCHIND CALL CALLIND CALLOTHER
10 RETURN INT_EQUAL INT_NOTEQUAL INT_SLESS INT_SLESSEQUAL INT_LESS INT_LESSEQUAL INT_ZEXT INT_SEXT INT_ADD
20 INT_SUB INT_CARRY INT_SCARRY INT_SBORROW INT_2COMP INT_NEGATE INT_XOR INT_AND INT_OR INT_LEFT
30 INT_RIGHT INT_SRIGHT INT_MULT INT_DIV INT_SDIV INT_REM INT_SREM BOOL_NEGATE BOOL_XOR BOOL_AND
40 BOOL_OR FLOAT_EQUAL FLOAT_NOTEQUAL FLOAT_LESS FLOAT_LESSEQUAL [reserved] FLOAT_NAN FLOAT_ADD FLOAT_DIV FLOAT_MULT
50 FLOAT_SUB FLOAT_NEG FLOAT_ABS FLOAT_SQRT FLOAT_INT2FLOAT FLOAT_FLOAT2FLOAT FLOAT_TRUNC FLOAT_CEIL FLOAT_FLOOR FLOAT_ROUND
60 MULTIEQUAL INDIRECT PIECE SUBPIECE CAST PTRADD PTRSUB SEGMENTOP CPOOLREF NEW
70 INSERT ZPULL POPCOUNT LZCOUNT SPULL
```

Save canonical inputs sorted by function key, instructions in address order, explicit external targets by caller/instruction/ordinal and candidates in deterministic order. The codec uses the function body membership check if instruction starts are empty. Decode reconstructs starts from included instructions. The serializer copies service-owned image arrays. External provider capabilities, analysis producers, query environments, derived node IDs, caches and cursors are outside the format.

Bound snapshot decoding at 128 MiB, 100,000 functions, 1,000,000 target rows, 1,000,000 instructions and explicit successors each per function, 100,000 candidates per list, 1,000,000 image regions and 4,000,000 relocations. Image arrays enter at version 2, explicit no-return metadata at 4 and digest provenance at 5. Reject non-returning transfers in pre-4 schemas. Absent atomic and volatile flags default false, readable defaults true. Validate enum ranges, identities, membership, nonzero widths and duplicates. Rebuild in a temporary service, including the default ABI, image and external overlays. Rebind each saved caller/instruction/ordinal to an actual call boundary. If any step fails, preserve the prior published state. Otherwise swap indexes, clear derived analysis rows and resolution cache, reissue target row versions in sorted site order and advance both program and image epochs.

## 4. Resolve machine state and interprocedural effects

### 4.1 Query contract

A program point identifies an operation, before/after position and optional graph revision. A location identifies storage and, for contents, an explicit memory space, optional base and signed offset, optional semantic region range, and whether the base denotes its **entry value**. Entry-rooted and current-register requests differ when a pointer is reassigned. A stack activation binding is private evidence created by the resolver. Public requests cannot supply their own trusted invocation history.

Defaults are 4096 visited states, 8 call levels, 64 materialized call-chain entries, 128 alias candidates, 8 pointer dereferences, unknown remainders included, all reachable paths including divergence, iterative relay summaries enabled. The general recursive evaluator also caps depth at 256. Iterative traversals can go deeper under explicit policy. Each nested calculation consumes the parent's remaining budget. Budgets govern different kinds of work and cannot be exchanged.

Return a list of guarded alternatives, unresolved-remainder bit, first relevant incomplete reason, work count, summary cache hits and graph/target snapshot identifiers. An alternative carries a symbolic value (kind, owner, revision, optional value ID, storage, literal, detail and any memory components), certainty, ordered provenance and invocation guards. Each invocation guard can bind the caller and callee memory bases and offsets as well as the site and predicate. The local alternative deduplicator compares kind, owner, value ID, literal, storage, expression, detail, byte components, entry marker and invocation guards. Provenance alone does not force a new alternative. A single answer can still be **may**. When unknown alternatives are hidden, preserve incompleteness, using `unknown_remainders_omitted_by_policy` if no more specific reason exists.

For `resolve_value_at`, verify the indexed block and ordinal refer back to the operation. Initialize a reverse worklist with its block, the count of operations strictly before it (plus one for after), local guard and depth. Deduplicate that tuple. In reverse execution order resolve a call through its output contract, an exact write through its symbolic output, or an overlap through its specific composition. An unsupported overlap stops the path with uncertainty. At a join enqueue predecessors with conjoined guards. An exceptional edge adds an unknown transfer alongside exploration of predecessor state. Source 0 returns an implicit local entry even when no physical entry exists. An isolated predecessor-free block yields an uncertain entry. Missing control routes, exhausted work and no reaching value are explicit remainders. Memory queries use §4.4.

Memoize point results by function/revision, point and side, complete location, overlay identity, state/depth/alias/dereference budgets, exit and unknown-remainder policy and expected graph/target versions. Distinguish missing offset from zero, semantic owner, entry-root mode and activation route. Compute a breadth-first dependency signature including both overlay session IDs and epochs, each reachable function and revision, then each site, target row revision, residual and candidate keys. Record missing dependencies explicitly. Beyond 16,384 functions include a dependency-overflow marker and the whole target epoch. This allows unrelated target updates to leave an unpinned point query reusable. The point cache retains successful responses, including partial ones, under their own budget key and evicts in insertion order at 1024 entries. Register and memory preservation caches allow 512 entries each. The source point key omits the return-resolution mode. For differential tests of the relay optimization use direct call-output queries or separate point caches.

### 4.2 ABI filtering and stack translation

Machine effects describe processor writes, preserved/volatile slices, entry SP, return-address width and whether the convention is established. An ABI profile describes legal argument and return slots, shadow space, first stack argument, alignment and callee-preserved ranges. Validate nonempty IDs and compiler spec, power-of-two alignment, at most 256 argument and return slots combined, up to 256 preserved ranges, nonempty nonwrapping storage and unique (ordinal, class) per list. Preserved ranges must be strictly ordered by space, offset and size.

The Windows x64 factory resolves architecture-provided register names. Missing names leave the profile unavailable. Reject malformed ranges. It uses `microsoft-x64.windows.v1`, compiler spec `windows`, integer/pointer slots RCX, RDX, R8, R9 and floating alternatives XMM0_Qa through XMM3_Qa at ordinals 0–3. Return ordinal 0 has RAX, XMM0_Qa and full XMM0 for integer, float and vector respectively. There is no by-value 16-byte vector argument slot. Preserve RSP, RBX, RBP, RSI, RDI, R12–R15 and full 16-byte XMM6–XMM15. Shadow space is 32 bytes, first entry-SP stack argument 40, alignment 8, variadic floating mirroring enabled.

`resolve_call_input(site,S)` asks what the caller supplies before the transfer. For a closed nonempty target set, reject the request with per-target unknowns if every candidate has an ABI excluding it. Require full register containment in an argument range or an eligible stack offset. Memory contents bypass this argument-slot filter. Absence of a profile does not prove exclusion. Resolve in the caller before CALL, preserving guarded alternatives and appending the boundary operation as witness. This can succeed before the callee is installed.

For a callee stack slot at offset k, let D be the caller's pre-transfer SP minus its entry SP and P the architectural return address width, zero for a tail transfer.

```text
calleeEntrySP = callerEntrySP + D - P
callerEntryOffset = k + D - P
targetEntryOffsetOfCallerObject = callerObjectOffset - D + P
```

Require established caller effects, a known SP and, for a normal call, known P. Reject overlapping return-address slots, unsigned offsets beyond signed range and every overflowing sum. Evaluate D with a visited set through entry SP, full-width COPY, signed constant ADD/SUB, PHIs whose inputs all agree and proven preserving call effects by looking up pre-call state. Divergent alternatives, alignment masks and dynamic arithmetic remain unknown. For example, D = −48, P = 8 and k = 40 map to caller entry SP −16. Use signed SP-based memory for negative offsets. For stack STORE lookup prefer an explicit memory space, otherwise require one uniquely qualified space if stores are present. An unresolved space produces `stack_memory_space_ambiguous`. A tail transfer can transit an inherited stack argument by expanding matching incoming callers under active-call and depth checks. Never subtract a second return address for a tail jump.

### 4.3 Effective input use, preservation and register returns

```mermaid
flowchart TD
  S[Requested post-call register] --> K{Target known?}
  K -- No --> U[Unknown effect]
  K -- Yes --> A{ABI classification}
  A -- Preserved only --> P[Resolve caller before call]
  A -- Volatile nonreturn --> U
  A -- Return or unclassified --> H{Preservation proven?}
  H -- Yes --> P
  H -- No --> R[Try relay or grounded component proof]
  R --> E[Otherwise inspect reachable exits]
  E --> V[Concrete exit producer]
  E --> I[Unchanged entry]
  I --> P
  E --> U
  V --> J[Attach target and invocation guards]
  P --> J
  U --> J
```

Build a versioned call-component index from entry-reachable call sites and installed effective targets. Sort function keys, deduplicate adjacency, compute finishing order and traverse the transpose to obtain strongly connected components (SCCs). Retain reachable call operation IDs and recursive membership, including self-calls. All functions receive component IDs. The explicit recursive member lists cover components of at most 256 members. Include the target overlay in index identity.

* `effective_may_read_input` tracks the shallowest depth per function for the requested storage. Record local state and uncertainty. At each reachable call resolve that input and follow targets only when some result carries this function's original local entry. Crossing SCCs costs one depth unit. Staying inside one costs zero. A reachable may or must read supports existential **may**. A closed reader-free cycle is **proven_no**. Missing functions, open targets, incomplete control, depth limits or unresolved input facts without positive evidence give **unknown**. Exhausting the total work budget aborts with unknown. For shared slice work, propagate positive distances through reverse edges with costs 0 or 1 and seed at most 65,536 positive cache rows. A repeated function alone cannot seed a read.
* Register preservation starts with complete modeled control, no overlapping output and no established volatile overlap. For nested calls require an established covering preserved slice without conflicting volatility and complete installed targets. Build callee-to-caller links. Seed a queue with nonpreserving functions, then repeatedly invalidate their callers. This descending fixed point permits a clean closed cycle to preserve a value. Failure to prove preservation triggers exit analysis.
* `resolve_call_output` tests each effective target separately. A profile excluding both return and preservation gives `storage_is_not_a_return_register`. A preserved nonreturn slice or successful preservation proof forwards pre-call state. Otherwise inspect reachable successor-free exits after their final operation, and follow modeled tail exits through the tail boundary even with an external CFG successor. Empty or absent exits leave uncertainty. Substitute caller input for a surviving callee entry. Preserve concrete callee producers and their guards. Attach target selectors, exact call witnesses and invocation guards. In recursive re-entry keep activation-local predicates distinct. An open or empty target set contributes a separate unknown even beside concrete definitions.

**Transit relays.** In default mode iteratively stack exact call frames, resolve the leaf, then unwind matching continuations. A local proof needs a complete reachable acyclic graph, complete dominance/postdominance, only normal edges, one eligible nested call alone in its block with exactly one successor, one or more terminal RETURNs, and no route bypassing that call. Require a closed singleton effective target, including an indirect site closed by target facts. Disallow no-return or incompatible profile behavior. Allow full-width COPYs into unique temporaries only if their outputs do not overlap any nested call or RETURN operand. Reject local machine writes, memory effects, unsupported operations and post-call branch tests depending on the requested call result. Preserve separate post-call return guards. The structural budget is 256 block/edge/operation rows, with 256 post-call route work items, eight alternatives and a 512-byte guard bound. Fall back when proof fails. A pure cycle supplies no producer. The 10,000-relay fixture exercises a large explicit budget without equivalent native recursion. `recursive_reference` selects the general path for differential tests.

**Grounded recursive returns.** The executable component solver covers more than pure identity recursion. Match complete, locally acyclic, normal-edge functions with terminal returns and closed singleton internal CALL or CALLIND targets. The call ends its block with a single continuation. Distinguish independently reachable returns from recursive continuations. Bound proof work at 256 items, including structural rows and operands, and preflight then recheck peer-body estimates against the 128 MiB default return-component limit. Decline unsafe shapes.

1. Cut internal calls while collecting exits. For unchanged-result routes form `R_i = independent_i ∪ ⋃ R_child`. Ground terminals with literals or exact full-width COPY-from-constant definitions independent of the cycle. Allow branching internal calls and shared returns where each route is proven. Propagate the finite set of grounded producers. The identity summary widens activation-specific predicates to true/may when required. Keep finite call provenance. Without a seed there is no proof.
2. A computed continuation can be a straight sequence ending in RETURN, updating the exact return register with a literal via INT_ADD, SUB, MULT, XOR, AND, OR, LEFT, RIGHT or SRIGHT. Require the initial SSA input to be that site's call effect and each next input to be the preceding output. Size the literal like the register except for 1–8 byte shift selectors. For subtraction and shifts require the value on the left. Verify every operation and final output. Preserve the resulting symbolic producer and operation chain. Do not evaluate an arbitrary number of recursive applications.
3. Seed grounded members at independent base returns, propagate through recursive equations until stable (at most member count plus one rounds), and require every member grounded. In a mixed system traverse simple **identity** routes from the root. Emit base and transform terminals of each reached member with inner-to-outer invocation evidence. A repeated member on an identity path adds `identity_route_cycle_context_widening_required` and retains the finite answers. An ungrounded computed component can return `recursive_component_has_no_independent_return`.

For example, a base COPY of 0x41 and a recursive `RAX = RAX + 1` expose two producers, the COPY and INT_ADD. Treating the addition as identity would lose the recurrence. Enumerating 0x41, 0x42, … would lose termination of the analysis. A backward slice through the ADD still reaches the actual operands and an explicit recursion frontier.

### 4.4 Memory resolution, substitution and recursive memory

Separate the identity of an address from its contents. Require a memory-space identity. A `const` storage offset can be an absolute address. A register number is never interchangeable with that numeric address. A base plus signed displacement is a symbolic query. A region coordinate consists of identity, optional signed byte offset, width, complete-single-target flag, certainty and optional activation owner. Require a matching access width, positive size and nonempty identity. Closed coordinates require **must** and an offset. Two closed coordinates with distinct owners or identities are disjoint. For equal identities classify checked intervals as disjoint, equal or partially overlapping. An open coordinate leaves a possible alias. Static owner-qualified overlay rows are valid at depth zero in their owner only.

A selected or intervening atomic/volatile access in the relevant or unqualified space is a barrier. Emit `atomic_memory_access` or `volatile_memory_access`. There is no concurrency or device-state model.

```mermaid
flowchart TD
  L[Demand bytes at point] --> P[Probe path-local fragments]
  P --> F{Coverage}
  F -- Complete --> M[Coalesce contiguous components]
  F -- Entry holes --> C[Keep fragments and request caller bytes]
  C --> M
  F -- Unsupported --> W[Guarded reaching-store walk]
  W --> X{Store relation}
  X -- Equal --> V[Return stored SSA value]
  X -- Disjoint --> W
  X -- Possible --> A[Unknown write and older alternatives]
  X -- Strong partial --> B[Stop stale whole-value route]
```

**Byte composition.** Probe a complete CFG with local predecessors, then the single-block case, for checked address intervals of 1–4096 bytes. Track block, operation limit, guard, ancestry, incoming edge and one optional source per destination byte. Fork state per predecessor. Read ordinary stores newest first. Use space-qualified absolute addresses, matching normalized symbolic bases or exact overlay coordinates. Check route guards and stop unsafe composition at unsupported effects. Charge exploration against the visited budget.

```text
for each intersecting exact store [s,s+w) on a reverse route:
    for a in intersection([s,s+w), [q,q+n)):
        if source[a-q] is empty:
            source[a-q] = (storedValue, a-s, storeOperation)
    stop when all bytes are filled
```

Coalesce adjacent bytes only with the same source and store and consecutive source offsets. Emit `memory_result` with source ref, destination offset, source offset, size and STORE witness per component. Include defining operations in provenance. Keep a single whole-width source at zero offsets on the ordinary value path. Equal complete fragment lists across all routes collapse to true/must. Different guarded lists remain alternatives. Preserve `memory_reaches_entry` plus an unknown for missing bytes. When substituting caller state fill only holes and discharge only the matching uncovered-entry marker for that normalized path guard. Do not remove an independent unknown from an unresolved target. An outer invocation can supply holes left by several levels of callees.

For an eight-byte A at base, then a two-byte B at base+2 and a one-byte C at base+3, the surviving components are A[0,2), B[0,1), C[0,1), A[4,8) at offsets 0, 2, 3, 4. This is address order. Mapping these bytes to integer bits requires the endianness contract in §5.

**General walk.** Resolve a loaded pointer through the state immediately preceding the relevant LOAD under the dereference cap. Concrete evaluation supports literals, COPY, equal PHIs and checked unsigned ADD/SUB with cycle detection. Apply signed field offsets without wrap. Keep unresolved alternatives alongside known pointers. Reverse-scan guarded program points. Skip proven disjoint writes. A same-width exact store supplies its value with STORE witness and ends the route. A proven partial overlap which cannot be composed invalidates an old whole value. For a possible alias record the offending store as a guarded unknown and continue into older history on the non-alias possibility. Preserve entry uncertainty, exceptional routes, incomplete CFG and distinct reasons for state or alias limits. Stop at calls and resolve their output unless a scoped no-write rule applies. A public call-output memory query first tests whether any CFG successor path returns to this same call block. If so, mark the site active before resolving to guard against reusing a different loop iteration. This rule applies only to a direct exact address named in the memory overlay without an installed body and proves only the absence of writes.

**Rebasing.** For a caller object coordinate `root + d` and a callee pointer port bound to `root + k`, query the callee relative to the incoming port at `d − k`. Prefer the callee's observed memory bases. A transit-only target can use ABI pointer ports. Require full-width identity through copies and checked constant arithmetic. Revalidate incoming roots through equal PHIs and proven preserving effects. Mark a substituted base as entry-rooted so later register reassignment cannot silently switch objects. For a closed indirect target set prove each candidate separately. Retain distinct target guards, source and destination bases and offsets. An ambiguous or missing mapping remains unresolved.

One checked route starts with caller RSP+0x104, passed through relay RCX+4. The relay computes RDX = RCX + 0x10, so the writer sees RDX−0x0c. A two-byte write one byte into the four-byte query must leave caller bytes [0,1) and [3,4) intact. A fifth requested byte without a producer exposes partial coverage. Opening the writer target set retains the concrete fragment map and adds target uncertainty.

For owner-qualified stack memory, verify the exact source binding, caller and target SP contracts, closed site and versions. Translate to target-entry coordinates with the inverse formula in §4.2. The private binding retains owner, current function/revision, current SP, signed offset and an ordered path of (caller, revision, site, callee, revision). Validate every subsequent hop. A separately proven pointer port can carry the object after discharging the static owner on the query-local copy only. If neither path is proven, emit `stack_frame_activation_context_unavailable`, including when recursion happens to use the same static function.

**Preservation and overwrite equations.** Test the reachable call closure with a descending invalidation worklist. Require complete modeled flow, normal return capability, closed targets and no unknown effect, relevant volatile/atomic access or possibly relevant write. An exact absolute query may ignore proven disjoint constant stores. A preserving recursive component can forward pre-call bytes without unrolling. Otherwise inspect guarded callee exits and substitute caller history.

The narrower overwrite proof recognizes a locally acyclic self-call or closed direct cycle of 2–16 members with independent base returns and grounded continuation writes. Limit proof work to 256 items, iterations to 32 for self or 16 for a multi-member cycle and estimated/actual peer bodies to a separate 128 MiB by default. Start with entry history. Add each proven complete overwrite alternative when the child has a state, iterating to stability. The outermost continuation supersedes earlier overlapping writes. Emit the root's base entry alternatives, finite **may** overwrites and a separate `recursive_memory_cycle_frontier` for unbounded activations. Reject changed pointer roots and mismatched profiles. A multi-member symbolic field needs a stable, preserved integer/pointer argument across all members. Up to 256 bytes can be assembled from same-guard exact fragments with constant or proven pure pre-call SSA sources. Reject effects, PHIs, trapping computations, post-call dependencies and incomplete coverage in that proof. In the mutual symbolic-field fixture the eight-byte field at +0x10 contains a low constant 0x11223344 and a high four-byte pre-call ADD fed by SUBPIECE of RDX. Its component provenance and the unresolved recursion frontier coexist.

## 5. Slice, project bits and recover contextual evidence

### 5.1 Traversal states and matched continuations

`backward_slice` and `forward_slice` accept a value, operation or global-memory interval. The corresponding `_many` calls share a LIFO worklist, visited set, context table, snapshot and budget across all roots. Validate the root revision or checked nonempty global interval. Record a frontier for a stale root, missing graph or malformed origin. Global roots can query the interval index without first loading some unrelated function.

A state carries function, node ID, operation and implicit flags, optional demanded storage, depth, context ID, accumulated guard, optional concrete entry node, optional linkage anchor, optional global memory triple and excluded function. Include these in visited identity. An implicit state represents transit through an unmaterialized entry. Its public endpoint is an exact persistent entry if available, otherwise the anchoring CALL. Avoid synthesizing ID 0 as a local value. Add both endpoints for every non-self edge. Orient the public edge **dependency → dependent** in both directions. The search direction only determines which endpoint to expand.

| Current item | Backward expansion | Forward expansion |
|---|---|---|
| Ordinary operation | Enqueue inputs. LOAD/STORE ordinal 1 is address dependence, CBRANCH ordinal 1 control dependence, other operands ordinary def-use. | Enqueue its output. A boundary may also deliver an argument or return relation. |
| Defined value | Enqueue defining operation. Constants terminate. | Follow reverse uses to operation or value consumers. |
| PHI or composed register | Follow value inputs. For PHI conjoin the corresponding incoming edge and mark may. Back edges widen to `unknown(slice_loop_guard)`. | Match the use ordinal on the consumer, retaining the same PHI guard. |
| LOAD / STORE | For a LOAD, resolve contents before the operation, including normalized address, actual stored bytes, memory and call witnesses. Keep unresolved memory explicit. | From a STORE inspect bounded candidate LOADs, confirm provenance through their pre-load resolutions and traverse matching content dependencies. Apply stack and global rules below. |
| Entry / call argument | Convert a local entry to an implicit request. With no frames, inspect incoming callers. With a frame, require the selected callee, pop the matching site and resolve its input. Repeat for transit entries. | Resolve candidate bindings to prove this SSA value or implicit entry reaches that boundary. Gate further input traversal with effective use. Skip proven nonreaders, flag unknowns, emit argument edges and enter selected targets. |
| Call effect / returning producer | Check target coverage and ABI legality. Resolve preserved input or exit producers. For a transitive producer reconstruct the route through witnessed CALLs, including tail transfers. | Match the producer to caller output resolutions and reachable continuation effects. Validate every relay site and return guard. Residual alternatives keep a frontier. |

Use `value_def_use`, `phi_incoming`, `address_dependence`, `control_dependence`, `memory_content`, `global_memory_content`, `call_argument_binding`, `call_effect` and `unknown_external` as applicable. The contract also reserves `return_continuation`, `may_alias` and `must_alias`. Many return edges in this implementation are labeled `call_effect`. Keep the separate CFG control-dependence index distinct from a CBRANCH operand edge.

```mermaid
flowchart TD
  X[Caller value X] --> C1[CALL site 1]
  Y[Caller value Y] --> C2[CALL site 2]
  C1 -->|frame 1| A[Shared callee entry]
  C2 -->|frame 2| A
  A --> R[Shared return producer]
  R -->|match frame 1| E1[Site 1 effect]
  R -->|match frame 2| E2[Site 2 effect]
  E1 --> U1[First continuation]
  E2 --> U2[Second continuation]
```

Intern frames by (parent ID, site, selected callee). Root ID 0 has an empty path. Allocate 1-based 32-bit IDs in parent-before-child order, keeping parent, site, callee and depth. Carry context IDs on edges and frontiers. Within the materialization cap also return the outer-to-inner site vector. Beyond it set `call_chain_truncated`, omit that vector and retain the full parent-linked path. Reconstruct by following decreasing parent IDs, validating each row, then reversing. Keep context in edge deduplication even when both vectors are empty. A route that enters through site 1 cannot use site 2's continuation. A query rooted inside the shared callee can legitimately discover both.

For stack arguments, identify the caller's relevant STORE and callee LOAD through the affine slot transform and the input resolver. Validate each relay target, preserve intervening CALL operations and merge the maximal suffix/prefix overlap of existing and newly reconstructed frames. Retain guards on each argument edge. For a preserved result without a physical caller entry use a frontier at the boundary when there is no concrete value to reconnect.

For absolute addresses, index reachable constant intervals per memory space, conservatively including uncertain blocks. Expand an interval to its transitively overlapping component under the alias cap. Connect an ordinary access to the shared vertex only with an overlapping opposite-kind peer in another function outside an already matched direct caller/callee pair. From a vertex go backward to writers or forward to readers, excluding the originating function where applicable. The vertex identifies the component, each edge retains the actual intersected bytes. A backward STORE contributes a possible stored value. The execution order is unknown, so mark may and `global_memory_order_unknown`. This mechanism cannot establish that an unrelated function ran before a particular LOAD.

Sort materialized results deterministically by qualified endpoints, edge kind, guard, certainty and call route. A snapshot-specific caveat is that final slice node deduplication compares function, version, ID and operation flag even for synthetic global nodes. Multiple global triples can therefore collapse in that node list. Preserve the actual intervals on edges. A port aiming for logical node equality should explicitly test this difference.

### 5.2 Transparent value flow

`forward_value_flow` and `backward_value_flow` operate on a **value** and selected least-significant-bit-first ranges. Require a positive width in bits fitting unsigned 32 bits. An empty range list means all bits. Sort, validate each nonempty in-bounds interval, and merge touching or overlapping intervals. Reject invalid ranges with an incomplete result. Start from the ordinary slice for call and memory evidence. Defer a lone coarse unknown-memory frontier or unbound implicit-entry reason until the more precise traversal can check the selected bits.

Use a worklist of (qualified value, intervals, guard, certainty, site chain). Visit by value, revision, ranges, guard and site chain. Keep source and destination intervals in data-flow orientation. A transition stores optional source, destination, both range lists, semantics, precision, optional fill bit, role, opcode, operand ordinal, guard, certainty, sites, witnesses and a detail string. Merge the operation guard and lower certainty if incomplete. Add unique witnesses in order. A constant-fill transition has no source. A STORE operation can be the terminal consumer. Continue through nonempty ranges on value endpoints. Deduplicate equivalent transitions including witnesses, role, intervals, operator and path. A mapping can be exact under a path whose occurrence is only may.

For a linear relation of length n mapping source start s to destination start d, intersect the selected ranges with [s,s+n) for forward queries, or [d,d+n) for backward queries. Translate each nonempty intersection by d−s or s−d respectively. Preserve direction when emitting the resulting pair. The following rules apply per operand.

| Operation | Transfer |
|---|---|
| COPY, CAST | Map the common low width. COPY is exact identity. CAST is extraction/composition. |
| SUBPIECE, PIECE | A constant SUBPIECE byte offset k selects from bit 8k into bit 0. PIECE places operand 1 at the low end and operand 0 above the low operand's width. |
| INSERT | Operands 2 and 3 must resolve as constant bit offset and positive count, bounded by destination and participating widths. The base contributes only below and above that interval. The inserted operand contributes its low count bits at the offset. Invalid selectors leave unresolved flow. |
| INT_ZEXT, INT_SEXT | Map low bits identically. Backward ZEXT emits exact zero fill for high bits. SEXT maps the original sign bit to all high bits as conservative sign replication. |
| INT_LEFT, INT_RIGHT, INT_SRIGHT | Shift the source window by the bounded literal count, clipping lost bits. Inverse queries emit zero fill for vacated logical positions or sign replication for arithmetic right shift. A dynamic count conservatively relates selected data to the entire opposite width. |
| INT_NEGATE | Exact per-bit inversion when widths match. Different widths are unresolved. |
| INT_AND, INT_OR, INT_XOR | Use the known-bit rules below. Split runs whenever the corresponding dependency or precision changes. |
| INT_ADD, INT_SUB, INT_2COMP | Computed carry/borrow support. Forward [a,b) can affect [a,outputWidth). Backward [a,b) can require [0,min(b,inputWidth)). |
| INT_MULT, INT_DIV, INT_SDIV, FLOAT_ADD/SUB/MULT/DIV | Computed support over the full opposite operand/result width. |
| PHI | Preserve the selected bits on each exact incoming edge under its predicate. Unconditional versus conditional edges affect certainty. |
| Register composition | Place written bytes at 8 × (writtenOffset − fullOffset). Preserve-mode input supplies only the complementary intervals. A zero-extending composition has no dependency on prior high bits. The composition branch emits written and preserved ranges only, without a separate high-fill transition. |
| STORE, LOAD | STORE input 2 consumes payload at equal bit coordinates. LOAD data comes from memory resolution. An enabled address dependency is computed selection of data. |
| Unmodeled opcode | Emit unresolved dependency and a frontier such as `unsupported_value_transfer`. Never upgrade unknown semantics to an exact copy. |

Address, selector and control roles are opt-in and default off. LOAD/STORE operand 1 is an address. Shift and SUBPIECE operand 1 and INSERT operands from 2 onward are selectors. CBRANCH and BRANCHIND are control roles. These flags qualify modeled transfers and do not create a scalar output for an outputless operation.

**Known bits.** Memoize disjoint zero/one masks per qualified SSA value up to 64 bits. Return no facts on a cycle, unsupported definition or wider value. Clip to the result width. Constants give complement/value. COPY/CAST carry facts, NEGATE swaps them, ZEXT adds high zeros, constant logical shifts move masks and add vacated zeros. For equal-width operands use the following bitwise equations.

```text
AND.zero = A.zero | B.zero        AND.one = A.one & B.one
OR.zero  = A.zero & B.zero        OR.one  = A.one | B.one
XOR.zero = (A.zero & B.zero) | (A.one & B.one)
XOR.one  = (A.one & B.zero) | (A.zero & B.one)
```

For backward queries emit known result bits once as runs of equal constant fills. Skip already known input bits. For an unknown input bit, AND with zero or OR with one kills that dependency. AND with one, OR with zero or XOR with zero is exact identity. XOR with one is exact inversion. Otherwise retain same-bit computed support. Coalesce adjacent equal mappings within the selection.

```mermaid
flowchart TD
  P[Packed word] --> A[Mask low three bits]
  P --> B[Shift right by three]
  B --> C[Mask seven bits]
  C --> D[Add one]
  D --> E[Mask seven bits]
  E --> F[Shift left by three]
  F --> G[Combine with OR]
  A --> G
  G --> H[Select bits 3 through 9]
```

A backward selection of bits [3,10) in this example excludes the three-bit field. It maps to [0,7) before the final shift. ADD retains computed carry support. A call returning this result can preserve [3,10) exactly while the arithmetic producing it remains computed.

**Compatibility detail for nonzero subregister offsets.** Let b and e delimit the written interval in **full register** coordinates. The source composition code in both directions intersects a selected [a,z) directly with [b,e), then subtracts b to obtain written-input coordinates. This matches the inverse query. In a forward query from a high subregister, [a,z) is already relative to that narrow input. The same intersection can therefore omit a dependency. Treat the nominal mapping and this implementation detail separately when constructing differential tests.

**Memory and calls.** Resolve candidate LOADs with the range-aware memory query, retaining the actual STORE, LOAD and intervening CALL witnesses. A forward traversal can discover LOADs in callers by a bounded reverse search through installed sites and query-overlay reverse entries. Verify selected targets, track sites to the origin, bound depth and work, and avoid rescanning the same function's loads unnecessarily. Validate that cross-function components belong to the selected route or an exact resolver-proven invocation path. Keep unresolved alternatives beside known ones.

For an equal-width whole transfer, map directly. Otherwise require both source and destination graphs to have the same explicit byte order. For each endpoint with total width W bytes and component (offset o, size n), its scalar start bit is `8*o` for little endian and `8*(W-o-n)` for big endian. Apply the linear relation for 8n bits. A 16-byte STORE at 0x6000 and four-byte LOAD at 0x6004 select [32,64) little endian or [64,96) big endian. Missing or disagreeing order produces unresolved support and `memory_byte_order_unavailable`. An ensuing FLOAT_MULT still computes its output.

For calls, follow argument, effect and continuation evidence through relay operations to actual values. Combine guards and path certainty, preserve the matched chain and CALL witnesses. Map selected bits identically for proven equal-width transport, including ABI-preserved registers. For unequal widths report `unmapped_call_range`. An implicit endpoint lacking a real SSA node, residual target, unsupported memory route or exhausted call-boundary work stays visible as uncertainty.

### 5.3 Context searches and discriminator evidence

`find_contexts_of_access(function, access, policy)` starts with the local guard and normalized object base. An optional root site must target this function and limits the first incoming hop. The default output cap is 256 contexts. Walk incoming sites outward, checking effective targets, entry reachability, depth and visited work. Keep the known path under residual uncertainty. Count and widen repeated sites. Append the site to the inner-to-outer chain and conjoin caller guards. Resolve the object input at each hop, deduplicating mapped storage alternatives and retaining one missing-base case. Visit by current function, site, accumulated guard and mapped storage or absence.

An exact caller guard testing a LOAD through the mapped base can establish object binding. Keep unresolved binding, caller/local guards, compatibility and object proof as separate fields. Intervening calls, base overwrites and possible alias writes may stale the observation. Compare typed route pairs on the same field offset using full-value equality or inequality. Two distinct required equalities conflict, as does requiring and excluding the same value. Any noncontradictory pair with comparable fields supports compatibility. Filter only when **all** pairs contradict with caller completeness and exhaustive route coverage on both sides. Otherwise compatibility is unknown. Across levels, incompatibility dominates, both compatible is compatible, other combinations are unknown. Emit each retained prefix and continue outward. A proven binding can coexist with unknown predicate compatibility.

`analyze_discriminator` accepts a function, candidate base and half-open signed field-offset range. Reject stale revisions or an empty/reversed range. Inspect reads and writes starting inside that range. Normalize typed guard operands through up to 32 COPY or constant AND steps, accumulating masks. Match an actual LOAD on the same normalized base, equal comparison widths and a constant. Reverse comparisons when the constant is on the left. Normalize zero/nonzero to equality/inequality against zero. Preserve route, loaded value, comparison ID, offset, width, mask and predicate.

1. For complete nonempty local typed routes, group constraints per route by offset, loaded SSA value, width and mask. Convert signed and unsigned predicates into allowed raw-bit intervals, splitting at sign wrap when necessary. Intersect intervals. Check whether any value in an interval has all bits outside the mask zero, for example with a high-to-low bit search tracking lower and upper bound tightness. Discard a field as infeasible only if every route is impossible.
2. Emit distinct full-width effective equality observations by (tag offset, value), with LOAD, comparison and field witnesses. A mask or inequality alone cannot name the full discriminator. A potentially relevant guard without a classified tag can leave `unclassified_local_discriminator_guard`.
3. If the prior observation might be stale, require a stable base across local writes and intervening calls, then resolve current tag memory immediately before the field. Accept only resolved literal alternatives backed by matching STORE space, offset and width. For foreign stores verify the exact invocation chain, installed revisions, witnesses and effective targets. Record `exact_reaching_store`, the actual state value, overall state certainty, per-alternative certainty, state guard and invocation guards separately from the original field guard. Complete coverage gives must for the **set**. Incomplete coverage leaves may evidence and a remainder. Never silently reuse the earlier comparison.
4. Also inspect incoming calls with typed guards. Require a resolved base binding, a matching earlier caller LOAD and effective equality, compatible guards and no stale tag in either graph. This direct contextual path checks matching base storage. Retain caller LOAD, comparison, CALL and callee field witnesses. Group contextual same-object evidence by field offset. At least two distinct tags yield a shared-layout observation with `proves_inheritance=false`.

For the vehicle/ped fixture, ID at +0 and type at +4 precede type-specific fields. Tag 1 selects +8 and +12, tag 2 selects +16 and +20. For the common ID access both callers can remain bound while compatibility stays unknown. In the nested fixture, (type 1, flags 3) selects +0x50 and (type 2, flags 4) selects +0x60. The shared function retains both field groups.

### 5.4 Frontier and paging protocol

Every frontier carries the nearest known node if available, selected ranges, reason, predicate, certainty, call chain and optional slice context. Deduplicate by all these fields. Cap distinct frontiers at 256 per result and set `frontiers_truncated` on overflow. Keep overall incompleteness and its reason independently of the sample.

```mermaid
stateDiagram-v2
  [*] --> Start
  Start --> Expand: origin and policy
  Expand --> Done: drained
  Expand --> Save: page boundary
  Save --> Partial: retention unavailable
  Save --> Suspended: issue cursor
  Suspended --> Expand: valid next sequence
  Suspended --> Released: release or expiry
  Suspended --> Conflict: stale or altered
  Done --> [*]
  Partial --> [*]
  Released --> [*]
  Conflict --> [*]
```

Require exactly one origin or cursor. Both page types default to 128 work items and accept 1–4096. Persist compact worklists and stable references, independently bounded per family by 16 sessions and 32 MiB estimated retained state by default. A zero bound disables retention. Use least-recently-used eviction and a five-minute default idle timeout checked on lookup/admission. If no continuation can be retained, expose the pending frontier, mark incomplete and report the continuation-unavailable reason. Release abandoned sessions explicitly with `release_slice_cursor` or `release_value_flow_cursor`.

* `slice_page` pins origin, policy, direction, service, session, target epoch and sequence. Reject replay, changed direction, foreign instance and epoch mutation. Append new nodes, edges, alternatives, frontiers and context records in order. OR completeness warnings, preserve the first reason and replace cumulative counters. Reconstruct deep call routes only after appending all relevant context rows.
* `value_flow_page` also limits **each** output stream independently to 128 records by default, valid 1–4096. Carry separate next indexes for nodes, transitions and frontiers. Verify the cursor against the saved snapshot and all referenced function revisions. Unlike slice paging, unrelated publication alone need not invalidate its saved work. Preserve selected ranges, resolved LOAD routes, witnesses and guards. A first request can include a preparation-coverage token of 1–128 lowercase ASCII letters, digits or underscores. Keep its root frontier and incomplete status across pages. These pages use discovery order, while materialized output uses canonical sorting.
* A page with no transitions can still have work. Continue using the returned cursor while `has_more` is true. Totals and visited counts are cumulative. Do not sum them. A cursor rejected after mutation, expiry, eviction or release requires restarting at the origin.

## 6. Building a Program Semantic Model

The production Class Recovery service accepts a program identity, an installed Global DFG service, a build policy, and an optional source manifest. Its unit of publication is one immutable **Program Semantic Model** (PSM). A client can start at a machine operation, find the pointer and layout candidates, inspect the routes that brought data to a particular field, and change its interpretation without changing the input graph. The service has no prerequisite decompiler analysis, C++ declarations, constructor labels, user-selected seed functions or manually asserted classes.

The word *class* deserves care. A field observation records an access. An object group gathers views rooted at a pointer or storage origin. A shape interns a pattern of observations. Several objects can support one shape and one function argument can participate in several caller interpretations. Even a perfect match of layouts leaves source-language identity, allocation boundaries, full size, inheritance and member names open.

### 6.1 Execution order and ownership

```mermaid
flowchart TD
    A["Pin inventory, images, targets and policy"] --> B["Lease each admitted graph and detach a work projection"]
    B --> C["Index machine occurrences and durable anchors"]
    C --> D["Propagate input demands and classify address operands"]
    D --> E["Partition exact values and semantic quantities"]
    E --> F["Compute lifetime histories and observe local fields"]
    F --> G["Seed machine uses, packed ranges and global transfers"]
    G --> H["Evaluate indirect calls in private overlay rounds"]
    H --> I["Bind calls, returns, callbacks and adjusted views"]
    I --> J["Resolve discriminators and current memory"]
    J --> K["Project nested and caller-relative fields"]
    K --> L["Derive slot constraints, bind memory routes and refine type uses"]
    L --> M["Index use roles, regions, pointer deltas and escapes"]
    M --> N["Intern shapes, normalize guards and hash the generation"]
    N --> O["Build postings and publish immutable facts"]
```

This order matters. For example, the lifetime pass sees the target environment available **before** the build's static dispatch feedback. A newly discovered dispatch target can improve later memory queries without retroactively undoing an early lifetime split. Exact-value partitions are local and established before interprocedural or memory relations exist. A late `exact_bits` fact does not rerun the partitioner.

| Policy field, with `maximum_` omitted | Default | Effect |
|---|---:|---|
| `functions` | 200,000 | Prefix of the canonical function inventory |
| `occurrences` | 100,000,000 | Operations plus SSA values, then any demanded implicit ports |
| `estimated_graph_projection_bytes` | 4 GiB | Admission estimate for detached projections and mapped scratch cap. Zero selects the uncapped heap path |
| `field_observations` | 10,000,000 | Local, packed and projected rows |
| `value_flow_queries` | 1,000,000 | Shared demand for value flow, global slices and current memory |
| `work_items` | 100,000,000 | A bound reused by individual scans and worklists. It is not one globally decremented counter |
| `static_dispatch_feedback_rounds` | 8 | Immutable target feedback epochs, maximum 64 |
| `pointer_depth` | 32 | Recursion bound for static CALLIND value and pointer evaluation. Nested group links themselves are built by joining field contents to roots |
| `pointer_transfer_depth` | 100,000 | Relation transfers for pointer and type-use propagation |
| `address_expression_depth` | 64 | Recursive address decomposition and bounded expression evaluation |

Require a nonempty program identity, positive counts and depths except the special byte cap, and positive Global DFG visit and call-depth limits. Preserve the nested query policy, including exit and return-resolution modes. The source manifest identifies architecture, image set and nonoverlapping module mappings. Validate contracts before scanning. Lifetime and callback contract lists each allow up to 65,536 rows. The no-write list shares the Global DFG overlay bound. Canonicalize contract order and reject ambiguous keys. The policy digest covers deterministic controls separately from the fact identity. Cancellation probes, progress callbacks and process-local preconditions are runtime inputs.

1. Read body-free inventory pages through their continuation cursor. Record total count, service instance, target version and machine-data version. Retain the exact ordered prefix of function entity, address space, entry and graph version. Pin all queries to these values and the selected immutable overlays. Each graph-dependent query also names its body revision. On the validation pass compare the prefix and revisions again. Abort on inconsistent pages or a changed source.
2. Acquire a short lease per function. Before admitting the next projection, check its whole operation-plus-value count and estimated bytes. With `allow_partial_results` (default true), a cutoff leaves a prefix and a diagnostic frontier. With it disabled, inventory, handoff and initial work overruns are errors. Later local uncertainty and analysis budgets still require checking the result's completeness. Cancellation, malformed dense IDs, duplicate durable identities and storage failures are separate errors.
3. Keep graph schema, exact source-body ranges and digests, ABI/effect profiles, endianness, CFG data, Low P-code, operand storage, SSA definitions, PHI edges, call boundaries, local input reads, access descriptors and guards. Flatten operand lists and intern repeated data. A verified block can retain its head and entry and recover membership in operation order. When verification fails preserve explicit membership. Reconstruct elided P-code operands only if identical SSA storage is available. Drop the lease. No published fact borrows a graph pointer.
4. Release temporary structures after their last consumer. Examples include local reads after formal seeding, CFG membership after lifetime and control analysis, the environment after current-memory reads, and the graph corpus after machine-use extraction. Clearing rows in a monotonic mapping does not release the backing bytes. The projection budget does not bound nested vectors, solver worklists, indexes or the final snapshot.

### 6.2 Durable identity versus row number

The model uses zero-based handles, many stored as unsigned 32-bit integers. An absent context or group in a nonoptional handle is `UINT32_MAX`. Never give handle zero a special missing meaning. A durable node reference carries function anchor, function content ID, node kind, local ID, optional global location and node anchor. The machine-local ID is only meaningful with its owner and version. Allocate occurrences in accepted function order, operations first and then SSA values for each function. Verify that local IDs map exactly onto those dense ranges. Record value bit width when representable. The occurrence row is also the identity directory and carries the optional exact-group and domain handles.

Define `frame(x)` as decimal UTF-8 byte count, a literal colon and the bytes of x. Frame integers as decimal strings. Use lowercase SHA-256 hex. Domain strings initialize their respective canonical byte streams.

- An unmapped function starts with `recode.class_recovery.function_anchor.v1` and frames entity, entry space and absolute offset. Mapped v2 frames architecture presence and optional architecture ID, module ID, image content ID, address space, RVA and entity. Prefix the digest with `psm-function-sha256-v1-` or `psm-function-sha256-v2-`.
- The separate v5 function content stream covers graph schema, relocatable entry, source identity when supplied, known/unknown byte order, ABI and machine-effect profiles, ordered machine/synthetic operations, CFG edges, memory accesses and source-body manifest. Include slot ordinal, class and storage, return and preservation rules, shadow and stack conventions, write effects, instruction coordinate, P-code ordinal, opcode, operand storages, memory space and volatile/atomic attributes. Retain edge order, unresolved or external destinations, predicates, cases and back edges. Include normalized memory coordinates, direction, widths and the exact source coverage counts and digests. Assign unique-space storage slots by first appearance of `(offset, size)` in operation order, output before inputs. Retain those ordinals in a sorted range directory and rewrite display guards from `unique:offset:size` to `unique:slotN:size`. Only known address roles qualify for relocation normalization. An internal direct branch can use its local instruction coordinate. An arbitrary scalar that happens to look like an address keeps its bits.
- A node hashes `recode.class_recovery.node_identity.v1` followed by framed function anchor, node-kind ordinal and descriptor, with prefix `psm-node-sha256-v1-`. An operation descriptor includes instruction identity, P-code ordinal and fingerprint. A defined SSA value uses value kind, defining operation anchor, storage and any call-effect marker. Entries use storage. A constant uses a mapped address only when all recognized address uses agree on the mapping, otherwise its bit vector and storage survive. A PHI can use its unique join block head and storage. If the prerequisites fail, retain a marked local-ID fallback. Distinguish canonical, absolute fallback and local fallback stability.
- Persist CFG-edge and global-range identity directories as well. Keep an exact collision audit. Sorting by a digest prefix is an optimization only. Equal prefixes require full comparisons. Merge demand-created port anchors into the audit before publication.
- For a demanded symbolic entry with no local read, intern `(function, storage space, offset, size)`. Give it kind `implicit_entry_port`, local ID `2^63 OR occurrenceIndex` and a descriptor starting `implicit-entry-port.v1` plus storage. Keep the storage fact separately. Port identity survives use in the model even though no source SSA node exists.

The v52 rules use the `psm-model-sha256-v29-` identity family. Hash ordered semantic content, including manifests, contracts, evidence, contexts, unresolved boundaries and resumable state. Exclude process-local revisions, query postings and scratch layout. Normalize generated guard text for temporary renaming. The accumulator starts with state `recode.program_semantic_model.content_chain.v1`. Split the serialized component stream into 65,536-byte chunks, including a final nonempty remainder. Starting at ordinal zero, hash the concatenation of `recode.program_semantic_model.chain_step.v1`, framed previous state, framed hex digest of the chunk and framed ordinal. Increment the ordinal. Finish by hashing final state plus framed chunk count. A separate memory-state epoch label is derived from the full model ID. This is a generation guard, so even a non-memory change can advance it.

### 6.3 The evidence contract

A relation carries kind, directed source and destination occurrence, optional source and destination half-open bit ranges, optional boundary operation, context ID, strength, textual guard, transformation, optional signed byte displacement, optional environment contract ID, and provenance. Use all those fields except provenance as its structural identity, including presence flags. Distinguish `must`, `may`, `hypothesis` and `unknown` in descending order. An exact mapping describes the correspondence of bits **if a route holds**. Its route can still be MAY.

Each derivation stores its own sorted unique support occurrences, rule ID and version, premise composition and explicit premise handles. Independent bundles are alternatives. Only an `all_of` premise list specifies necessary inputs within one bundle. A support witness alone asserts no such dependency. Use unknown composition with no invented premises when unavailable. Classified producers here use version 1. Keep the compatibility union of support handles, a bundle-completeness bit and the separate bundles. Canonicalization groups equal structural keys by stable sort, emits groups in earliest original row order, unions support, sorts and deduplicates bundles. Do this before persisting handles into final relations. Distinct guards, boundaries, strengths, ranges or contract IDs prevent coalescence.

A frontier records a reason, detail, available occurrence and object handles and any available coordinates such as context, role or demand. Preserve positive observations even when a frontier remains. Model coverage, object completeness, exactness of one mapping and exhaustiveness of a target set are independent questions.

### 6.4 Formal demand, pointer exclusion and local partitions

Index incoming direct calls by uniquely identified callee. Seed formal demands from local entry reads overlapping ABI argument registers using the actual read slice. Identify dereferenced formals and distinguish demand for their pointer interpretation. Propagate backwards through caller input resolutions. When a resolved source is a local entry overlapping a caller ABI register argument, add that exact storage to the caller's demands. Requeue a new demand or an upgrade to pointer use only. Bound propagation and cache resolutions by call and requested storage. A relay can therefore forward a register it never reads in local P-code. Resolve pointer actuals and mark the backwards definition cone of these and local memory addresses before interpreting arithmetic as quantity updates.

Use two disjoint-set forests on occurrences. Compress paths and join larger root to smaller root. Materialize only components of at least two graph value members in representative order. Keep the domain's propagation rule codes. For each operation with an output apply the following tests.

| Operation | Exact group | Semantic domain |
|---|---|---|
| Unary COPY, equal known nonzero byte widths | Join source and output | Join, record same-width copy |
| Unary CAST, same test | Join | No union from this instruction |
| INT_ADD, INT_SUB, FLOAT_ADD, FLOAT_SUB, two inputs, exactly one constant | No union | Join nonconstant input and output if both are outside address cones. Exclude constant-left INT_SUB. The implementation applies this exclusion specifically to integer subtraction |
| Other operations, PHIs, memory and calls | No local union | No local union |

Also materialize explicit full-width MUST `exact_bits` rows for valid copies and casts. COPY skips the ordinary dependency loop. CAST can also have a computed dependency. For ordinary input-to-output dependencies record MAY `computed_dependency` with operation support and a transformation (including address calculation when applicable). If both already share a real semantic domain add `semantic_quantity` at hypothesis strength. Keep one `phi_alternative` per incoming source and edge, with its own route context. Each such context references its siblings as alternatives. A PHI is not a union instruction.

For example, let `b = COPY(a)`, `c = CAST(b)` at the same width and `d = b + 1` outside the address cone. The exact component contains a, b and c. The quantity domain contains a, b and d. If d becomes the actual pointer to a helper that dereferences it, the prepass can prevent the b-to-d quantity link. A port that simply unions every edge labelled “related” will fail all three distinctions.

## 7. Recovering objects, fields and packed views

### 7.1 Lifetime histories

Derive one function-level bit `mayEndLifetime`. Seed it from unknown call kinds, unresolved or ambiguous targets, open indirect sets and external functions lacking a matching provider contract or explicitly allowed to end an object lifetime. A unique installed direct body takes precedence over an external assertion. For a closed nonempty indirect set resolve all function and entry candidates, deduplicate them, and include their local call edges. An external lifetime fact contains contract ID, exact target entry and `may_end_any_object_lifetime`. Its scope is independent of memory-write assertions.

Build forward and reverse adjacency. Compute strongly connected components with iterative DFS finish order and reverse traversal, marking multi-node components and self-loops recursive. Propagate the lifetime bit from flagged callees to their callers by reverse queue until stable. A call is a local boundary if any feasible callee can end lifetime or its effect cannot be closed. One bit identifies each distinct such operation within its function.

```text
reachable := closure from the block containing entry
if no such seed, use predecessor-free blocks, falling back to all blocks
queue := reachable blocks
while queue is nonempty:
    b := pop front
    in[b]  := union(out[p] for reachable predecessors p)
    out[b] := in[b] union boundary bits in b
    if the pair changed, queue unqueued reachable successors
for each block b:
    epoch := in[b]
    for op in execution order:
        record epoch BEFORE op
        if op is a boundary, add its bit to epoch
```

Use canonical immutable sets to make equality inexpensive. In the reference, zero is empty, one is a set leaf, the tree depth is the ceiling of log2 of the nonzero boundary count, internal nodes are interned by depth and two children, and union results are memoized. The root handle is a static history ID within the function. It is neither an incrementing event count nor a dynamic heap generation.

Separately flag a block if any reachable predecessor has crossed a boundary and predecessor sets diverge, multiple predecessors arrive, or a nonempty back route enters the function entry. A loop header with nonempty input **or** output is also ambiguous. Propagate ambiguity to successors. Even equal nonempty predecessor sets can mask different execution histories.

```mermaid
flowchart TD
    A["Read p at epoch zero"] --> B{"Branch"}
    B --> C["Opaque call K"]
    B --> D["No call"]
    C --> E["Join with possible K and ambiguous history"]
    D --> E
    E --> F["Read p in a distinct group"]
    E --> G["Frontier preserves uncertain continuity"]
```

The initial root key is `(function index, lifetime epoch, root SSA ID)`. Remember the first epoch observed for each function/root pair. Reuse across a boundary produces `object_lifetime_may_have_changed` and a separate interpretation. A join adds `lifetime_history_join_is_ambiguous`. A recursive frame adds `recursive_stack_activation_identity_unknown`. Mark affected groups incomplete. These diagnostics apply to actual accesses, without claiming that a destructor definitely ran.

### 7.2 Address recursion

Process nonempty accesses with an address value. Return a root, signed constant byte offset, ordered `(index SSA, signed stride)` terms, supporting adjustment operations, a completeness bit, an opaque-root bit and a MAY-preservation bit. Use an active set per recursion and signed checked 64-bit arithmetic, with constants sign-interpreted at their storage width.

| Incoming expression | Reduction |
|---|---|
| Missing value or missing referenced definition | Incomplete. A verified normalized base/offset may still recover the local input |
| Constant, entry, value without definition or LOAD result | Stop at this SSA root. A LOAD changes indirection level |
| Equal-width unary COPY/CAST | Recurse through the input |
| INT_ADD with one constant, INT_SUB with a right constant | Keep equal-width base, add signed delta and retain that individual step. Reject negating the minimum signed value |
| INT_ADD with scaled index | Try the operands as base and recognized index. Fold its constant and append its index term |
| PTRSUB(base, delta) | **Add** the signed byte constant to base |
| PTRADD(base, index, scale) | Scale must be constant. Fold a constant index or multiply a proved affine expression by scale. Otherwise keep the original index occurrence and stride when possible |
| Call effect | Follow a preserved stack-pointer predecessor if proven. An unproven stack-pointer effect is opaque. Other effects can begin new roots |
| Unsupported operation, cycle, depth cut or unsafe width change | Start an opaque view at the result. Its own offsets remain observable |

Use the normalized memory base only for a nonopaque incomplete or unchanged root with a matching local entry. A checked arithmetic failure that remains unresolved gives `address_expression_unresolved`. For stack-pointer preservation require an established effect profile, full coverage by preserved storage, no volatile overlap, and exactly one nonresidual same-owner, same-version, same-storage answer immediately before the call. Accept MUST or MAY and preserve its strength in the full-width exact relation and any rebased access.

The scalar affine recognizer has its own depth 12 and cycle check. It recognizes one source `i` and form `a*i+b`. A local entry or loaded scalar can terminate recursion inside a recognized expression. Accept equal-width COPY/CAST, widening zero extension, constant left shift smaller than both 63 and result width, positive constant multiplication, and checked addition/subtraction of constants or expressions sharing the same source. Require `a > 0`, `b >= 0` and each step to fit the actual unsigned width W of at most 64 bits. For source width S, prove `2^S - 1 <= floor((2^W - 1 - b) / a)` without overflowing. Thus `zext64(i32)+1` can contribute one extra stride. Same-width `i64+1` cannot use that proof. Preserve a computed term where possible instead of assuming a hidden loop bound.

An opaque load-dependent root gets one more chance through the static scalar evaluator in section 8. A complete singleton with address space can be keyed by function, lifetime, space and address. Merge matching resolved roots with a MUST `same_object` row and the union of both operation/read trails. A table-derived INT_ADD or PTRSUB with just one independent parent among the traced LOAD bases can yield a signed subobject delta when the parent also resolves uniquely in the same space. Preserve its support and orient the relation toward the higher address. Multiple parents or arithmetic ambiguity withhold this deduction.

### 7.3 Root groups, contexts and physical access records

- A constant root plus memory space identifies static storage. At epoch zero share by space and absolute **base**, even between functions. At a nonzero epoch also key by function and history. Add new roots to the existing group's root list. Explicit `tls` storage is a template and suppresses the ordinary static MUST `same_object` edge between distinct roots. Unrelated spaces stay separate.
- An unambiguous entry stack pointer identifies a frame scoped to the owner function, with strength weakened by uncertain preservation. When the access is normalized to that register and its offset reaches the ABI first stack-argument threshold, treat it as argument storage and exclude it from the local frame's field scan.
- For other roots preserve the local identity. An opaque view adds `opaque_address_root`. An unknown earlier owner is compatible with a known offset on this view.

Intern local contexts by owner, guard and structural route data. Preserve flat typed atoms for lookup, DNF alternatives for logic and the completeness of each route. A typed atom includes left and optional right occurrences, widths and masks, branch-condition occurrence, optional comparison operation, alternative group, exact controlling edge, operator including signedness/polarity, and strength. Unwrap up to eight steps of compatible COPY/CAST and single-constant INT_AND. Intersect masks at the operand width. Substitute the underlying occurrence when a composed mask exists. Never infer an operator by reading a printed expression.

Deduplicate repeated occurrences of the same atom within a route and identical routes, preserving different controlling edges. Within a local route predicates are AND, between routes OR. Invocation `alternative_contexts` are a separate OR dimension. `conjunctive_contexts` are sorted unique references to independently scoped child contexts. A conjunction across functions must preserve both children's local operand identities.

An unconditional true local context is MUST. A conditional typed formula with complete route coverage, complete alternatives and nonempty complete routes is MAY. Other local contexts are unknown. Keep the field's own evidence strength separate. A grounded access under an ordinary guard can be MUST at that access even if execution is conditional. Unknown or unreachable guard text weakens the field. A missing complete formula on an unknown path adds `field_guard_unresolved`.

Append one physical row with owner, signed offset, width in bytes, ordered index terms, optional stride for a single term, access operation, optional content (LOAD output or STORE input), guard, context, strength and write flag. Record its index in the owner and in a function-local access-ID directory. Keep repeated accesses distinct. Nonconstant roots and effective addresses provide data-pointer evidence with operation provenance. Record each signed adjustment as `address_expression` from original to result, deduplicated by endpoints, boundary, context and displacement. Missing source occurrences or adjustment provenance leave a frontier.

### 7.4 Packed observations

Maintain two coordinate systems. Value bit zero is the numerical least significant bit. Memory bit zero is the low bit of the byte at the lowest address of this access. Intervals are half-open. A packed row supplements its original container access. It names the logical content occurrence and the exact mapping needed to relate it to memory.

```mermaid
flowchart TD
    A["Range consumer inputs"] --> B["Reverse demand through transparent wrappers"]
    B --> C["Forward flow from demanded LOADs"]
    D["Indexed STORE payloads"] --> E["Backward flow from stored values"]
    C --> F["Intersect and translate paired ranges"]
    E --> F
    F --> G{"Valid proper subrange with known byte order"}
    G -->|Yes| H["Packed field with logical content and physical mapping"]
    G -->|No| I["Keep original access and any uncertainty"]
    F --> J["Keep separate exact and computed relation evidence"]
```

1. Seed the nonconstant inputs of SUBPIECE, PIECE, INSERT, INT_AND, INT_OR, INT_XOR, INT_LEFT, INT_RIGHT, INT_SRIGHT and INT_NEGATE. Walk output-to-source through equal nonzero-width COPY/CAST and strictly widening INT_ZEXT/INT_SEXT. Ignore duplicate and constant IDs. Missing values or state overflow make demand incomplete.
2. Ask for forward flow only for demanded LOAD contents. Query backward flow for each eligible indexed STORE payload with a known nonzero representable width. Charge both against the shared query counter. Limit visited states by the smaller of the query and work ceilings.
3. For relation evidence, use the first operation witness as boundary unless the destination is an operation, then use it. Keep all operation witnesses. With grounded endpoints emit one relation per nonempty paired range, or an unqualified relation when ranges are unavailable. Only exact identity or extraction/composition with exact mapping precision yields `exact_bits`. Inversion can map positions while still producing `computed_dependency`. Retain sign extension, inversion, constant fill and other transformations.
4. Compose selected paths with state `(versioned node, origin interval M, current interval V, strength, guard)`. Start at the whole payload. Orient edges by query direction. Intersect V with an edge's input slice S, obtaining interval I. Translate I to `M.begin + I.begin - V.begin` and to `T.begin + I.begin - S.begin` on the paired slice T, preserving length. Walk exact identity, extraction/composition and inversion mappings with equal widths. Deduplicate complete states. Conjoin distinct guards, treating true as neutral. Unknown or more than 512 characters of combined guard text widens the display guard. Use the weaker proof.
5. Stop at computed payload use, INSERT input ordinal 1 or a STORE operation. Project the current slice, except that backward INSERT selects the inserted source slice. A sourceless backward transition can select the covered destination fragment. For forward conservative sign replication by INT_SEXT or INT_SRIGHT, require one source bit, several replicated bits, and a later payload use overlapping that replication. Record support for the **original sign bit**. Never equate all replicated bits with a one-to-one lane.
6. Drop empty, out-of-range or whole-container projections. For little endian retain the positional interval directly. For big endian split at every value byte. Bit `8*q+r` in an N-byte container maps to `8*(N-1-q)+r`. Keep a single physical interval in `logical_bits` and additionally store its mapping if value and memory coordinates differ. For scatter store the list of pairs and leave the single interval unset. Unknown byte order withholds that packed row and marks the group incomplete. Preserve the original operation, combine guards and retain the selected content's evidence.

For instance a 32-bit LOAD followed by extraction of value bits [8,24) into [0,16) covers address bytes 1 and 2. Little endian uses [0,16) → [8,24). Big endian uses [0,8) → [16,24) and [8,16) → [8,16). Collapsing the latter into one ascending interval would reverse the logical bytes.

### 7.5 From access rows to comparable layout candidates

After caller projection and type propagation, group each object's fields by signed offset, width, presence and bounds of selected bits, ordered bit mappings and sorted list of numeric index strides. Collapse repeated slot observations, OR read/write flags, and union sorted unique whole-value type kinds attached to the content occurrence. Do not promote range-qualified interpretations of a wider carrier to whole-value kinds. Serialize ordered slots including kinds and flags under `program-semantic-model.observed-layout-shape.v1`. Intern equal signatures in first-object order, skip empty objects, and keep all member group IDs and sorted unique supporting field indices. The shape's completeness is the conjunction of member completeness. No support occurrence, contextual owner or lifetime is lost from the underlying group tables.

Compute the query envelope independently of pagination as minimum observed displacement and maximum checked displacement plus physical width, with a separate dynamic-index flag. Empty, zero-width or overflowing observations cannot give a complete summary. Even a complete summary deliberately leaves `exact_object_extent_bytes` absent. A gap can be padding, unknown members or simply unobserved space.

## 8. Dispatch, calling conventions and interprocedural field views

### 8.1 Static target evaluation and feedback

The build answers two different questions for CALLIND. Can the target expression be evaluated? Has a producer proved the candidate set exhaustive? Store `expression_resolution_complete` and `residual_unknown` separately. A fully decoded slot can point to a known address and still yield open-world effects.

When no query-local target overlay was supplied, import explicit or resolved producer rows from the pinned shared service through body-free lookups on staged indirect sites. Ignore a bare default unknown. A supplied query overlay isolates the query from that registry. Explicit initial analysis rows override imported rows for the same site. Validate indirect boundaries and candidate identities against the staged inventory, canonicalize and cap each initial site's sorted entries at 10,000, remove function candidates outside the retained entries on truncation and cap the remaining identities at 10,000. Truncation opens the row and reports omitted function and entry counts. Record incomplete coverage for a partial static dispatch inventory.

```mermaid
flowchart TD
    A["Pinned producer or caller targets"] --> B["Private immutable overlay E"]
    B --> C["Evaluate every staged CALLIND against E"]
    C --> D["Merge new addresses into a separate copy"]
    D --> F{"New entry and budget left"}
    F -->|Yes| G["Rebuild reverse index and environment for E plus one"]
    G --> B
    F -->|No| H["Final evaluation, candidate rows and read witnesses"]
    H --> I["Metadata probes and downstream call queries"]
```

For a productive round publish the private copy to subsequent queries only, increment epoch and recompute cache identity. Even the last productive round's discovered information is useful. Bound total feedback evaluations by work items and rounds by the dedicated cap. Record exhaustion separately. Do not mutate shared Global DFG targets. The final evaluation collects operation-level witnesses, known addresses, staged function handles and image-read handles. Canonicalize each set. Skip an entirely unsupported empty row when there is no image evidence or overlay row, retaining its unresolved frontier.

**Compatibility detail.** New automatic rows are open. Feedback unions discovered entries into an existing row and does not itself change that row's residual flag. The final evaluator reopens its published target fact if it sees an address absent from both the current closed overlay's entries and its function candidates. This comparison uses the *current* overlay after feedback. An address already merged during feedback can therefore be present by the time of the check. A closed explicit row can suppress an unresolved-expression frontier without making the expression evaluation complete.

The recursive evaluator returns a set of `(bits, optional address space)`, completeness, diagnostic, earliest unresolved source, supporting image reads and flow edges. Use a recursion-active set and memoize complete subresults. Bound work and depth, using `maximum_pointer_depth` for dispatch. Storage widths must be 1–8 bytes. Mask results to destination width. Limit alternative expansion to 64 and report overflow, without designating an arbitrary surviving singleton as exact.

| Value or operation | Scalar evaluation |
|---|---|
| Constant, callee entry override | Mask the known scalar or substitute the invocation-specific evaluated actual |
| Canonical SSA PHI or MULTIEQUAL | Union alternatives. Retain a known first-entry value even if a loop input is unresolved |
| COPY, CAST, INT_ZEXT, INT_SEXT | Validate widths, require equal sizes for COPY/CAST and explicitly fill the high bits from the sign bit on signed widening |
| INT_ADD, INT_SUB, PTRSUB, INT_MULT, INT_AND, INT_OR, INT_XOR | Evaluate the finite operand product with modular arithmetic. Reject incompatible named spaces. **The static scalar evaluator subtracts for PTRSUB, whereas the field-address normalizer adds its displacement** |
| PTRADD | Base plus index times scale. Reject a scale with an address space |
| Fixed `ram` local entry used directly | Read contents at its fixed address and associate reads with the consuming operations |
| LOAD | Query current function memory before falling through to image data |
| Call effect | Resolve the requested output storage. Keep uncertainty on non-MUST alternatives, unresolved effects, unavailable bodies and missing input overrides |
| Other definitions or unsupported widths | Leave an explicit unresolved dependency |

For a call effect, inspect the returned value's definition cone in its revision-pinned callee. Collect dependent entry values, resolve the corresponding inputs at this call, evaluate the caller operands and re-evaluate the returned expression with those overrides. Preserve image reads from their true owners. A relay returning an object-specific pointer must not share the first caller's actuals with the second.

For LOAD, evaluate possible addresses and ask for state before the operation using the concrete range, or the normalized base and displacement if concrete evaluation is unavailable. Accept returned constants and recursively evaluate exact same-body symbolic sources or a single full-width eligible memory component. Preserve STORE-to-LOAD edges with proof strength. A normalized stack slot with a closed reaching write needs no numeric entry-SP value. If known runtime memory closes all paths, suppress stale initial image contents. An entry-reaching route can still consult the image. An unresolved effect stays unresolved even with an image candidate.

For an image read, retain the operation occurrence, address, requested width, bytes mapped, read-only and executable flags, relocation kind, resolution and digest of the response. Intern by owner occurrence, address and width. Require complete read-only non-executable data. For raw values, reconstruct chunks using request offsets with no gaps or duplicate bytes and consistent known byte order. For fixups require one exact-width relocation at the requested place. Absolute uses checked target plus signed addend. Relative-to-place uses target minus place plus addend in the same space, masked to width. Reject unsupported formulas, missing targets and partial overlaps. Do not decode placeholder bytes under an unresolved relocation.

For example, a first indirect call may write a function pointer that a second indirect call loads. In epoch 0 only the first method slot might be discoverable. In epoch 1 the second query can use the newly available callee write. The surviving residual effect still limits the proof. Testing only a single fixed vtable read misses this dependency.

### 8.2 Optional virtual-table metadata

For one target fact, find an 8-byte exact absolute relocation read pointing to an installed candidate function. This is the selected method slot S. Seek a different 8-byte absolute relocation read for the same fact whose target T is data rather than an installed function. Require the same space and `0 <= S-T <= 0x8000` with an eight-byte-aligned delta. T is the candidate table address point. Use **T − 8**, never S − 8, as the metadata slot. If that slot is wholly unmapped, publish no metadata conclusion. With mapped evidence but insufficient permissions or schema checks keep an unresolved metadata fact.

```mermaid
flowchart TD
    A["Object pointer read"] --> B["Table address point T"]
    B --> C["T plus 8 times slot index"]
    C --> D["Installed method candidate"]
    B --> E["T minus 8 metadata pointer"]
    E --> F["MSVC complete object locator"]
    E --> G["Itanium type info"]
    B --> H["T minus 16 signed offset to top"]
    H --> G
```

Require an exact absolute pointer to a metadata record in the same space. Use separate trial results, so a failing recognizer leaks no decoded fields into the next one. The implemented probes use 64-bit pointers, little-endian numeric record fields and bounded immutable data reads.

- **MSVC x64.** Read a 24-byte locator within one mapped module. Require signature 1, signed object offset at +4, nonzero type and hierarchy RVAs at +12 and +16, and self RVA at +20 pointing back to the locator. Validate all RVA ranges against the module. Read the 16-byte hierarchy record, requiring signature zero, attributes, base count 1–128 and nonzero base-array RVA. Validate the array of 32-bit RVAs, each covering a 28-byte base descriptor, and check the first descriptor's type RVA at +0 and hierarchy RVA at +24 against the locator. Require the 16-byte type descriptor's single exact vtable relocation, probe readable data at its target and read the name at descriptor +16. Accept the supported `.?AV` or `.?AU` prefix with a nonempty body and `@@` ending. Publish signed offset, attributes and base count.
- **Itanium.** Read the signed 64-bit offset-to-top at T − 16. Require a 16-byte type-info object with two exact absolute pointer relocations at offsets 0 and 8, pointing to a readable data vtable and encoded name respectively. Accept a length-prefixed source name or N followed by one or more length-prefixed components and E. Consume the entire name and reject invalid lengths.
- Both paths read at most 96 bytes to find a terminated printable encoded name. Store the validated schema, name and digest-only supporting reads, deduplicating by table point, schema and resolution and attaching all supporting calls. Conflicting evidence remains diagnostic. These probes recognize a narrow structural subset and do not reconstruct a full hierarchy from the encoded string.

### 8.3 Argument, result and callback relations

Use the final query environment to obtain each call-site snapshot. Check caller body and target versions. Map resolved functions to staged bodies, falling back to a unique direct entry when appropriate. Use the resolved residual bit, since the raw boundary starts conservatively open. Missing bodies, empty sets and residual unknown alternatives leave separate diagnostics. Keep known routes.

1. Require the callee ABI profile. Bind demanded overlapping register slices to exact local entries or implicit entry ports. For a stack LOAD normalized to the callee's entry stack pointer at or above the first argument offset, request `(stack, offset, width)` and bind its LOAD result. Deduplicate and sort by space, offset, size, value ID and occurrence.
2. Resolve actuals by caller, call ID and formal storage, reusing the demand cache or a proved entry-only register fast path. Preserve unresolved alternatives. A value-less local entry can be matched by storage or materialized as a symbolic port. Build a caller-scoped invocation context from the call ID, caller anchor, alternative guard and local controlling-edge routes. Pending calls to the same helper at distinct sites must not share the same invocation context.
3. Emit `call_argument(actual, formal)`, with both known full-storage ranges, boundary, guard and strength. When widths agree emit contextual `exact_bits` as well. Resolve the actual's address in the caller and retain signed adjustment steps and any affine receiver expression keyed by the binding. A vector-slot interpretation requires explicit matching vector class, ordinal and storage in both profiles plus actual full-width agreement.
4. Index caller call-effect values once by site. Skip synthetic return binding for tail calls. For each other effect request `resolve_call_output` for its storage. Bind a staged source value to that effect with `call_return` and, for equal known widths, `exact_bits`. Vector returns require agreement with an explicit source return slot and both storages. Call-target, input and output uncertainty are independent.
5. A provider callback contract names registration and dispatch operation references, callback function, registration code-pointer and captured-context slices, dispatch event slice and both callback entry slices. Validate graph references and ABI slices. Resolve the registered callback target as a constant, including a bounded 32-step unary COPY chain, and require support for the selected callback entry. Preserve residual target uncertainty. Resolve each selected payload, trying immediate pre-call storage if the boundary answer has no local origin. Require equal full widths. Emit `external_callback_capture` to the callback context and `external_callback_event` to its event input, both hypotheses supported by registration and dispatch and labelled with the contract ID. Capture also seeds data-pointer interpretations. No synchronous return frame follows from these facts.

### 8.4 Pointer fixpoints and adjusted views

Seed non-unknown whole-value data-pointer evidence with known width. A work state is `(occurrence, width, context, strength, bound kind, capability)`. Traverse full matching zero-based `exact_bits`, `call_argument`, `call_return` and `external_callback_capture` relations or a signed `address_expression` with address-calculation transformation. Lower alternatives travel forward, upper requirements backward. Carry capability, choose the edge context when present, weaken strength and deduplicate states. Stop new states beyond `maximum_pointer_transfer_depth` with a frontier.

Alongside ordinary type propagation, index unique complete adjustment steps from INT_ADD, PTRADD and PTRSUB results. Walk until no pointer-context state changes or work runs out. When the base lacks evidence but the result has it, propagate a reverse upper requirement and mark this reverse seed to avoid treating it as independent forward evidence. Combine identity contexts directly. For one scope, conjoin local routes by bounded Cartesian product, preserving partial routes. For different scopes retain a neutral AND node referencing both children. Keep signed arithmetic and boundary witnesses even when a guard remains unknown. Run pointer and type propagation again after new relations, including memory and slot constraints.

Create views for pointer occurrences missing a group. Where both endpoints have matching pointer widths on an eligible exact transfer, add a `same_object` relation preserving boundary, context, ranges, guard and strength. Link the groups for navigation. For a known nonzero address adjustment with pointer interpretations on both sides, emit `subobject` with positive displacement, swapping endpoints on a negative adjustment when negation is representable. Retain the original signed edge. An adjustment of zero produces no positive subobject edge. A content occurrence that itself roots another group also creates a nested link from the owning field's group and supplies unsized pointer evidence. Navigation links are not a transitive equivalence closure.

### 8.5 Projecting helper accesses into callers

Index local fields by roots in the operation's function. Index argument relations by formal occurrence. Require a valid call and context, MUST or MAY strength, equal positive zero-based ranges and agreement with the formal's first known whole-pointer width. Enqueue the join of these directories as unique `(binding relation, source field)` work items. Skip self-calls. Within a recursive component of size N larger than one, admit at most N−1 successive internal projection hops. This prevents circulation of infinitely many provenance chains.

```text
for each scheduled binding B and field F:
    require B.formal among F.owner.roots
    use a complete saved affine receiver if one exists
    otherwise walk backward from B.actual in the caller:
        follow full-width exact local transfers without changing the delta
        follow eligible address steps for this call and context, adding signed deltas
        deduplicate (occurrence, delta), reject cycles and excessive depth
    require exactly one complete (root, receiverDelta)
    look up its group at the epoch BEFORE this call, else require one unambiguous group
    rebase each callee-local scalar index to a unique compatible actual
    checkedOffset := receiverDelta + rebasedFieldOffset
    combine receiver terms and rebased field terms by index, summing checked strides
    omit zero strides and recompute the optional single stride
    emit a caller view and schedule eligible incoming bindings of its new owner
```

Scalar substitution uses a separate sorted index capped at four million rows. Match formal, boundary, invocation context and guard on an exact full-width call argument. If an intermediate actual reduces to `a*i+b`, multiply its term stride by a and add b times the old stride to the displacement, then bind i at the next outer call. A missing or competing actual, incomplete scalar directory or arithmetic overflow must not leak the callee's index into caller coordinates. Keep the source field and a diagnostic for failed scalar substitutions.

Deduplicate projected rows by source field, caller group, call, context, actual and receiver delta. Preserve original operation, content, direction, packed mappings and immediate source-field handle. Record projection call, actual and signed receiver delta separately. Compose the guards and scoped contexts and take the weakest field, argument, receiver and scalar-binding proof. Bound scheduling, root walks and output fields independently.

For a leaf accessing `formal + 12 + 4*j` and an actual receiver `p + 24` with j bound to caller i, the projected access is `p + 36 + 4*i`. Another site passing `q - 8` yields `q + 4 + 4*k` with its own scalar k. Both point back to the same leaf operation. No observation authorizes merging p and q.

## 9. Current memory, pointer targets and public queries

### 9.1 Three ways to learn about memory

The build keeps three distinct sources of information. Combining them indiscriminately can turn a possible shared global into a fictitious dominating STORE.

| Evidence | Question it answers | Output |
|---|---|---|
| Absolute global-content slice | Can these machine operations communicate through overlapping static bytes? | Range-qualified relation with STORE and LOAD support |
| Discriminator analysis | Does a same-object state or comparison qualify this field access? | Context and, for exact reaching state, a memory observation |
| State immediately before LOAD | Which writes contribute the queried contents on each retained route? | Current-memory alternatives, mappings and invocation evidence |

For an absolute STORE require positive width, a memory space, known payload, normalized constant base and checked base-plus-offset. Forward-slice its payload. Join STORE-operation → global-location and same-location → other-function LOAD edges of kind `global_memory_content`. Check the reader's body version and memory space. Intersect the recorded overlap with both access ranges. Express the overlap relative to each access start in bits, using byte displacements times eight. Choose the LOAD guard if present, else the STORE guard, combine both proofs conservatively, and emit `exact_bits` with transformation `memory_load`, LOAD boundary and both operation supports. This particular path uses byte-order coordinates. It is separate from the endian-aware current-memory composition below.

For each candidate object root with a usable storage coordinate, prefer the normalized base of a local field when available. Bound a Global DFG discriminator request by the minimum offset and maximum exclusive end of physical fields, skipping packed projections. Retain uncertainty if the query was incomplete. Require `same_object_proven` and a usable guard. A comparison qualified by the **caller** must leave the shared helper's local guard intact. Carry caller context through the projected view. For eligible local evidence bind the matching field to the discriminator context. An exact reaching STORE with access, offset and value can contribute a fact about the discriminator bytes **at the observed operation**. Preserve state-level coverage, per-alternative guard and certainty and any invocation trail. Do not infer a tag constant on the opposite branch by negating an arbitrary display string.

### 9.2 Current-memory construction

Preindex unprojected write contexts by operation. Summarize local stores by address and interval so a proved same-base disjoint write does not force a resolver query. Conservatively retain unknown or potentially aliasing locations. Construct a reverse call graph of staged target bodies and propagate may-write information from writers and open effects. Missing, residual, out-of-inventory or failed target resolution keeps the effect open. Provider no-write contracts apply only to their exact absent external direct target. Installed bodies take priority. This permission says nothing about registers, return values, lifetime or exception behavior.

Skip LOADs with no potential local or interprocedural writer. An untouched entry value is a normal source. Otherwise require a matching local LOAD, exact normalized base and signed offset, byte width and space. Resolve the **entire physical byte container** before that instruction, even for a single selected packed bit. Use the pinned environment and charge the shared query budget. Preserve failures, omitted queries and unavailable packed coordinates as frontiers.

```mermaid
flowchart TD
    L["LOAD 4 bytes before operation Q"] --> A["Path A"]
    L --> B["Path B"]
    A --> S1["STORE of low 2 bytes"]
    A --> S2["STORE of high 2 bytes"]
    S1 --> P["One composed alternative"]
    S2 --> P
    B --> S3["One 4-byte STORE"]
    S3 --> R["Separate alternative"]
    P --> F["Fact keyed by Q, field and context"]
    R --> F
```

A fact key is owner group, signed offset, byte width, optional logical interval, bit mappings, access-operation occurrence and context. Its alternatives are disjunctive. The following rules build **one** alternative.

1. Copy the guard and proof. Downgrade a MUST alternative to MAY if the answer has residual uncertainty. Prefer resolver-provided memory components. A bare same-generation SSA source can be recovered only if its provenance contains exactly one matching STORE whose payload operand (ordinal 2) is that value. A computation supplying a STORE is itself the source. Do not substitute its inputs.
2. Require source STORE and SSA value in the same staged function and body revision, actual STORE opcode and write descriptor, matching payload and width, known equal writer and reader endianness, positive fragment length and in-bounds source and destination byte ranges. Missing or invalid fragments weaken coverage.
3. Map each source fragment to physical bits relative to the LOAD. For a store of width W bytes, source address byte s contributes numeric byte s on little endian and W−1−s on big endian. Destination address byte d starts at physical bit 8d. Preserve bit order within each byte. Merge fragments for the same STORE and payload, retain all applicable write contexts, and sort and deduplicate the mappings. Keep different STOREs as separate sources **inside** this alternative.
4. Sort all supplied memory intervals together. Starting at zero require every begin to equal the previous exclusive end and the final end to equal the full container width. Both overlaps and gaps invalidate whole-value coverage. Retain usable fragments when possible. If no source survives, mark the route unresolved.
5. Retain an available resolver constant. Otherwise, for a complete container up to eight bytes, reconstruct it only if every selected source bit is supplied by a constant. Convert address-order memory bits to numeric LOAD bits by reversing byte order on big endian. One nonconstant component prevents constant reconstruction.
6. Reverse the resolver's call-context trail to caller-first order. Store call occurrence when resolvable, display guard, both base storage slices and both signed offsets. Missing sites remain explicitly unbound. Keep the shared path on the alternative and each source's local contexts and mappings on the fragment.

The ordinary state fact is complete when the resolver had alternatives without residual uncertainty and each retained route has exact components, full nonoverlapping coverage and non-unknown certainty. That means the alternatives collectively account for the bytes. They may disagree on the value. The fact is MUST when complete and MAY otherwise. With identical fact keys append alternatives and AND completeness. Retain an incomplete frontier for mixed known and unresolved routes. A candidate writer that could not be proved reaching is different from a read with no candidate writer.

**Check with numbers.** Two 16-bit little-endian stores of `0x1122` at p and `0x3344` at p+2 supply one 32-bit read at p. Expect one alternative with two fragments, physical intervals [0,16) and [16,32), constant `0x33441122`. The same two stores and read all using big endian produce `0x11223344`. A competing branch performing a single 32-bit write is a separate alternative. A writer using an incompatible byte order cannot participate in this proof.

### 9.3 Invocation proof and admission of memory transfers

Keep the state proof, call-binding proof and derived transfer separate. A memory fact can be useful when the requirements for a new type-carrying exact relation fail.

- A purely local alternative needs no invented call substitutions. For remote sources identify the unique terminal writer after excluding intermediate functions that themselves own route calls. Several sources can lie on one linear path. Competing terminal endpoints are ambiguous.
- Bind each caller-scoped CFG context before considering a no-write shortcut. Nontrivial textual guards without durable caller context leave a frontier. For a normal hop require both bases of equal nonzero size and both offsets. The first caller must own the access and the next call's owner, or terminal writer, determines the expected callee. Use call-boundary postings to collect matching MUST/MAY argument rows with zero-based full widths and the correct callee storage. The coordinate proof can survive without a materialized argument row.
- For each operand of each typed caller predicate, follow read-field postings by content. Retain a guard-field binding only where an owner root's actual storage equals this hop's caller base. Keep route index, predicate index, side, field, root and optional corroborating argument relation. Equal field offsets on unrelated objects fail this test.
- A missing range substitution can be excused on a preserving leaf only. The body must be present, CFG-complete, free of unmodeled control and calls, and have no write, unknown memory effect, volatile or atomic access. Use a unique direct target or an exact guarded installed candidate from a unique complete-expression indirect row. This proves preservation on that route only.
- For local transfer require an unprojected physical LOAD field and a single same-function source without hops, matching whole widths, one mapping spanning both entire ranges and matching source context when the read has one. Take the weakest field, fact and alternative proof. An incomplete fact can contribute at most MAY. Reject unknown or hypothetical transfer strength.
- For interprocedural transfer require a complete MUST fact and MUST alternative, completed invocation route, ordinary LOAD with correct normalized offset and width, actual remote STORE, same space and byte order, and unconditional source contexts. At each hop require a complete base pair, offsets, caller context, **one** validated full-width argument relation and contiguous caller-to-target ownership. A direct CALL must name that target. CALLIND needs one closed target fact containing both candidate identity and address. Preserve target markers only for their selected functions.
- Admit unconditional routes, or a first caller's matching complete single local typed guard with identical atoms and CFG edges. A joined read can also retain a guarded alternative if multiple alternatives exist, the alternative carries the route guard, the caller has a complete single local guard and a same-base guard-field binding exists. Intermediate guards must be unconditional except for validated indirect target selection. Reject incompatible argument guards. Keep the outer argument context, using the LOAD context when equivalent typed evidence proves it safe.
- Compose each source-to-memory map with the full LOAD-to-memory map by intersection in physical coordinates. Validate nonempty equal-length in-bounds pairs and disjoint value and memory intervals. The strict composer requires full memory coverage on both sides. The fragment composer permits partial source coverage but still requires full destination coverage. Default limit is 4,096 input and output segments per map/composition. Sort by source, reject source overlap and coalesce only pairs adjacent on **both** value axes. Emit one `exact_bits` relation per resulting segment with LOAD transformation, source operand, STORE, LOAD and call-argument provenance. A MAY argument keeps the resulting transfer MAY.

For a four-byte LOAD of bytes 2–5 of an eight-byte little-endian STORE, the transfer is [16,48) → [0,32). Equality of entire operands would assert four extra bytes. For separate fragment writers, no single relation needs to cover the entire destination. When a required test fails, retain underlying observations without adding the unsupported implication.

### 9.4 Machine-use observations, regions and escapes

Materialize explicit roles after relation normalization. Each use has subject, provenance operation or fallback occurrence, role, optional operation input ordinal, optional ABI argument ordinal, optional related occurrence and relation index, selected bits, storage width, context and strength.

- Inspect every operation input. Mark matching memory address and STORE content separately, even when one value serves both. Mark the call target or CALL/CALLIND operand zero, CBRANCH operand zero as destination and operand one as condition, BRANCH/BRANCHIND targets, and MULTIEQUAL alternatives. Only otherwise use the generic operand role. Add the LOAD output as read value.
- Include field-level read/write roles with selection and context. From canonical relations project call argument, returned value, PHI alternative, callback context and callback event using the relation source as subject and boundary or destination as provenance. Only use an unambiguous ABI argument ordinal. Sort and deduplicate by full observation identity.
- Infer missing frontier coordinates from matching fields, relation endpoints, type evidence and context subjects only when there is one candidate for that coordinate. Keep the sentinel for competing contexts.

Create an always-present shared unknown-external region. Derive the others from canonical absolute storage coordinates, TLS template coordinates, or stack function anchor and epoch with a recursive-ambiguity marker when applicable. Intern by stable region digest and assign IDs in digest order. Global and TLS regions remain open-world. Stack regions describe a static frame. Region openness and exhaustiveness of a particular pointer membership are different flags.

A points-to row has pointer occurrence, region, optional target object group, context, strength, open-target flag, optional signed byte displacement and sorted support. Intern by all but support and union supports. A grounded root starts at offset zero with its group and origin strength. An unknown root starts open, strength unknown, no target group and no offset. Seed field content that itself roots a view from that view's region and the field context. Any other pointer-valued field may point into the unknown region. The owner of a pointer slot and the object addressed by its contents are different entities.

For escapes, intersect occurrence and compatible context with points-to rows. Emit the **pointee** region, pointer, sink, boundary, context, weakest strength, open flag and displacement. Without a matching target use unknown external when the occurrence is pointer-valued. Sinks include writes into process globals or TLS, returns, selected explicit non-target argument operands of opaque calls and callback capture. The opaque operand pass specifically checks the graph boundary's residual flag and nonzero generic operand ordinal. It does not infer all hidden ABI arguments. Sort and deduplicate escape rows.

### 9.5 Delta propagation and snapshot resume

Use deterministic adjacency in canonical relation order. Directed `address_expression` edges with a signed displacement transfer region coordinates between value-like nodes. For `exact_bits`, `call_argument`, `call_return` or `memory_value` require pointer occurrences on both sides and equal positive zero-based ranges. Add the reverse direction only for `exact_bits`. Skip incompatible concrete contexts. If one context is unspecified, retain the concrete one.

```text
schedule(fact, startOrdinal):
    find first compatible outgoing edge at or after startOrdinal
    if found, append ONE cursor for this membership to FIFO

for each initial points-to membership:
    schedule(membership, 0)
while FIFO has work and the delta budget permits:
    cursor := pop front
    source := copy of the source membership
    schedule(source, cursor.ordinal + 1)
    displacement := source.displacement
    if edge is an adjustment and displacement is known:
        displacement := checked signed sum, or absent on overflow
    strength := weaker(source.strength, edge.strength)
    open := source.open OR edge.strength differs from MUST
    candidate := destination with inherited region, group, context and these facts
    if this destination state has already been visited, continue
    support := source pointer plus edge support and any boundary
    if insertion creates a new membership, schedule(candidate, 0)
```

Advancing **before** duplicate/overflow checks avoids losing later high-fan-out edges. Overflow preserves possible region membership, drops the exact coordinate and issues `points_to_coordinate_overflow` once per offending relation in the pass. With work remaining, save the queue in order, including the complete source membership key, relation index, destination, demanded source bits, use role, context, optional memory-state fact index and outgoing ordinal. Keep the pinned session identity on the model. For a memory event use the first context-compatible state row matching the boundary. Queue space scales with pending memberships, not all remaining edges.

```mermaid
flowchart TD
    A["Immutable model and extra work budget"] --> B{"Digest, epoch and handles valid"}
    B -->|No| C["Reject resume"]
    B -->|Yes| D{"Pointer cursors present"}
    D -->|Yes| E["Reconstruct adjacency and advance FIFO"]
    E --> F["Widen existing escape rows"]
    D -->|No| G{"Deferred relation roles"}
    G -->|Yes| H["Advance the relation cursor"]
    G -->|No| I["Return unchanged model copy"]
    F --> J["Keep pending suffix and unrelated frontiers"]
    H --> J
    J --> K["Rehash, rebuild indexes and publish"]
```

`resume_pending_dependencies` requires positive additional work and a valid immutable generation. Validate the memory-state epoch against model ID and recompute the model digest. Validate every cursor's source membership, handles, direction, eligibility, bit demand, role, compatible context, memory event and ordinal-to-edge correspondence. Reject duplicate membership cursors or pending pointers without a session identity. Resume in a private copy without acquiring graph bodies. Rebuild the same adjacency, transfer and role lookup tables. Widen a snapshot of preexisting escape rows over the newly available compatible targets.

Pointer work takes precedence. When only the relation-use cursor remains, scan from the saved canonical relation index and charge the additional work for scanned relations, including kinds without a use role. A resumed use retains relation provenance, range, context and strength. Its graph-only storage width is zero and ABI refinement remains absent. Omitted local operation and field scans are not reconstructed from this cursor.

Remove only the drained worklist's budget frontier. Completeness can return only if the build marked the cause recoverable and no frontier remains. The two resumable reasons are `points_to_propagation_budget` and `use_observation_relation_budget`. A changed graph, provider, target set or binary needs a new build. This API continues bounded work on existing facts. It does not reanalyze arbitrary changed machine code.

### 9.6 Alias answers and memory-region overlays

`query_memory_alias` compares **physical access footprints**. Two disjoint packed selections of the same container can still alias as machine accesses. Validate generation and field/group handles. For equal owners compare signed byte intervals if the stride and ordered occurrence/stride terms match. For separate absolute or TLS origins, distinct spaces prove disjointness at the coordinate level. In the same space check unsigned base plus signed field offset and both ends for overflow. Separate stack views require matching function scope, epoch and a shared root. Different symbolic indices on comparable origins yield MAY. Independent ungrounded roots, zero width or unrepresentable coordinates yield unknown.

For comparable [a,b) and [c,d), use `s = max(a,c)` and `e = min(b,d)`. If s ≥ e return `no_alias`. Equal intervals give `must_alias` and other nonempty intersections give `must_overlap`. Return the overlap as [8(s−a),8(e−a)) and [8(s−c),8(e−c)). For example, [4,8) and [6,10) map left [16,32) to right [0,16). Apply qualifications **after** comparing coordinates.

| Condition | Qualification |
|---|---|
| Unknown field strength | Unknown, clear mapping |
| Weaker than MUST with exact coordinates | MAY, including candidate-relative disjointness, clear mapping |
| Distinct TLS observations with overlapping template coordinates | MAY without a thread token. Disjoint ranges can remain disjoint |
| Both recursive stack views in the same scope and epoch | MAY even for candidate-relative disjointness, clear mapping |
| Incomplete owner group | Do not report a complete answer merely from precise static coordinates |

`create_memory_region_overlay` validates a nonempty caller label, model/index match and pinned inventory versions. Select MUST nonprojected, positive-width, unindexed fields of MUST origins whose region agrees with the coordinate. Admit matching absolute storage and TLS from complete groups. A stack field can survive group incompleteness if static owner, function, region and epoch match exactly. Keep its activation owner and limit both considered stack candidates and admitted stack bindings to 65,536. Re-lease each relevant body, verify content and locate the exact machine access by operation, width and direction. Key the coordinate by versioned access. If views disagree, remove the row and suppress later attempts to choose a winner.

Recheck service, count, targets and images after the scan. Export deduplicated no-write target entries, the pinned target revision, epoch 1 and a session ID derived from caller label, **full model ID**, target and image versions. A new generation with the same caller label must miss old query caches. Synchronous TLS propagation can use the template without claiming a thread instance. Frame offsets can cross calls only through the Global DFG resolver's exact per-hop activation binding.

### 9.7 Query behavior and provenance

Require a matching query-index generation. Validate all explicit filter handles. A page defaults to offset zero and limit 256, with legal limits 1–4,096. Filter before paging, report total matching count on fact pages and return an empty suffix past the end. A small page limits the output. Several reference queries gather matches before slicing, so it is not a guaranteed upper bound on temporary work.

| API | Retrieval contract |
|---|---|
| `resolve_source_node` | Accept graph-backed operations or values only. Look up the durable node, check function anchor and content, lease the live body and recompute the content digest. Verify the indexed local ID is still present. Return the live graph version or a conflict. Implicit ports cannot be reloaded as machine nodes |
| `query_fields` and `query_memory_state_facts` | Intersect optional group and occurrence filters. Keep separate access, content and source provenance |
| `query_relations` and `query_context_call_bindings` | Filter by occurrence and/or kind, or use the context posting range restricted to call argument and return rows |
| `query_use_observations` | Find roles by subject, provenance or related occurrence |
| `query_points_to_facts` and `query_escape_facts` | Optional occurrence filter, plus optional region for escapes. Resolve flat support handles to owned values |
| `get_group` | Return roots, neighbors, origin, shape, abstract region and flags. Gather operations, contents and memory-source occurrences. Page fields, current memory, targets, region-matching escapes, relations, type evidence and frontiers independently |
| `get_observed_layout_shape` | Page shape fields, supporting groups and field IDs independently. Compute the envelope over all rows |
| `find_node_views` | Return a page of context-qualified interpretations of one stable node |
| `explain` | Start with the requested view page, deduplicate referenced handles and page the resulting fact families. Include target facts, directly referenced image reads, reads reached through those targets and table metadata. Distinguish a missing source from a present node with no known interpretation |

**Invocation routes.** Gather direct contexts from relation, field, type and use postings and inherit incoming argument/return contexts from relevant object roots. Include an unconditional view when warranted. Preserve local field contexts alongside invocation evidence. Track group, field, state, points-to, escape, relation, type, role and frontier handles. Mark a node explicitly unknown when no interpretation or supporting fact applies.

Walk incoming call arguments backward from relevant group roots. Require a MUST/MAY argument transfer with matching ranges for exact qualification. With no incoming binding, follow one eligible local exact-identity or address-calculation origin. Multiple local origins, an unsupported dependency, a nonexact mapping, a cycle or a depth cut preserve an incomplete prefix. An indexed computed object root with only address-calculation inputs can terminate a route without mistaking its base and scalar index for alternative aliases. Limit combined local and call depth to 64 and alternatives to 256. Reverse the collected relation/context lists to caller-first order and deduplicate by call and local relation sequences. Keep weakest strength separately from route completeness. Strip sibling invocation contexts from a copy of the matching leaf view and add only the exact route's contexts. Preserve the base summary if the alternative search was cut off.

**Tags.** `build_tag_overlay` returns bindings tied to the model ID without modifying facts. Validate nonempty seed labels, occurrences and optional contexts. Start each seed at MUST with propagation kind `semantic_tag`. Process FIFO and retain the strongest binding per `(tag, occurrence, context, seed occurrence, propagation kind)`. Default policy follows exact groups and explicit `exact_bits` edges and requires MUST. Optional same-object and same-type traversal is bidirectional. Optional semantic-domain traversal is hypothetical, so it requires relaxing MUST-only. Refuse unknown strength and incompatible concrete contexts. Inherit or adopt context and take the weaker path strength. The implementation propagates labels at occurrence granularity even on selected-range exact edges. It does not prove every bit of the destination equivalent. Sort by tag, seed, context, occurrence and propagation kind.

## 10. Type evidence, shared storage and directional propagation

### 10.1 Keep interpretations as data

A variable can have several incompatible interpretations. The stored result is the set of supported uses, including their directions, widths, routes and proofs. Choosing one C++ declaration would lose information. For example, reading an integer at offset 8 after writing a float there may carry a representation between the two operations without making an integer and a float interchangeable throughout the program.

Use a dense occurrence table and a width side table in bits. Width zero means unavailable. The type row has the following logical components.

| Component | Meaning |
|---|---|
| Subject and evidence site | Value occurrence and the occurrence explaining this use. These can belong to different functions. |
| Kind | `unknown_bits`, `integer`, `floating_point`, `data_pointer`, `code_pointer`, `vector_value`, `aggregate`, `boolean_value` |
| Evidence width | Width of the interpretation. An unsized code-pointer role can have width 0. |
| Strength and context | Ordered from strongest to weakest as MUST, MAY, HYPOTHESIS, UNKNOWN. An absent context is represented internally by `UINT32_MAX`. |
| Bound | `lower_alternative` for a produced possibility, `upper_requirement` for a consumer demand, `legacy_symmetric` for older undirected facts |
| Pointer capability | `none`, `read_pointee` or `write_pointee`. Absence of a capability never proves its prohibition. |
| Range and logical view | Optional half-open subject bit interval and optional anchor occurrence with a logical starting bit in a wider interpretation |

For each memory access with a resolvable nonconstant address and a valid nonzero storage size, look up all distinct field contexts by the pair (operation, write flag). Emit a data-pointer upper requirement on the **address** for each matching strength/context. With no field match emit one unqualified MUST use. Its width is eight times the address storage size, even for a one-byte LOAD through a 64-bit pointer. The access operation supplies provenance. A read and a write through the same address supply independent requirements.

```mermaid
flowchart TD
    W["Stored value W"] -->|"lower alternative"| L["Loaded value L"]
    L -->|"upper requirement"| W
    R["Second read R"] <-->|"compatible type"| L
    U["Dereference of L"] -->|"read or write capability"| L
    W -.-> P["Proof with both field operations"]
    L -.-> P
```

### 10.2 Construct shared-slot constraints

Field observations alone do not prove a reaching STORE. This pass derives MAY-level **type** edges even where there is no exact memory route. It runs after field projection. If it creates edges, refresh the inventory budgets, run type propagation again and synchronize pointer views before publication.

1. Scan observations in model order. Require a valid owner, operation, nonconstant value from the operation's function, known value width, positive physical access width convertible to bits and MUST or MAY strength. A symbolic entry port can participate in address or guard normalization, but the content endpoint here must be a real value.
2. For an unpacked observation, value width must equal physical width. A logical interval must be nonempty and fit the access. Without a mapping it must fit the value too. A single explicit mapping must change coordinates and have its memory interval equal to the declared logical interval. Multiple mappings require an absent single logical interval. Require sorted mappings, equal positive source and destination lengths in bounds, consecutive source intervals and disjoint destination intervals. A shared byte container does not identify a shared packed field.
3. Reject a stride without index terms. One term requires a matching summary stride, several require no single stride. Each term needs a nonzero signed byte stride and a valid semantic value index. The shape stores the **sorted multiset of strides**. Preserve the actual index occurrences in the proof. Thus two observations at `base + 8 + 32*i + 4*j` and `base + 8 + 4*k + 32*m` can constrain element interpretation without asserting that they access one runtime element.
4. Normalize the guard as described below. Group by owner, signed byte offset, **content** width, guard partition, logical interval, complete mapping sequence and stride multiset. Break ties by scoped function, content occurrence, operation occurrence, write flag and field row. Skip slots having a single distinct value. Unguarded rows may share a slot within or across functions. For a guarded projected candidate use the projection callsite's function as the scope. When an equivalent partition contains a local context, prefer its smallest local context ID for every member. Do not connect remaining guarded partitions with multiple function scopes.
5. Use a star per function. Connect its first observation to each other distinct value. Connect the first representative of the slot to each other function representative. This edge selection matters because mixed read/write edges are directed. Replacing the stars with every pair changes possible paths and the cutoff at a finite budget.
6. For read/read or write/write, emit `compatible_type` from the lower to the higher occurrence number. For opposite directions, emit `type_assignability` from the written value to the loaded value. Neither edge carries a bit map. Include both operations, both values, index terms, callsites, actuals, matching formal roots and rebased scalar-guard supports. Sort and deduplicate the handles. Preserve an explicit version-1 all-of premise bundle for the applicable field-slot rule. Take the weakest of MAY and the contributing evidence.

**Guard qualification.** Unconditional contexts, including a proven neutral callsite marker, may collapse to the unguarded partition. Retain nontrivial complete typed routes as disjunctive normal form (DNF). Canonicalize by structured predicate operator, strength, widths, masks and operands. Sort and deduplicate atom and route keys. Ignore rendered display text as an equivalence proof. A local guard route must involve a field read from the relevant owner and function. An arbitrary nearby branch cannot type a particular slot.

At each projection hop require the recorded parent field, callsite, actual and full-width exact receiver binding to the parent's owner. A COPY alias can be an actual. Rebase field operands through unique matching field projections for that source, call and actual. For a guarded array operand the **specific indexed selection** must match after rebasing. Equal strides alone are insufficient. Scalar operands require a unique full-width actual for the callsite and formal at every hop. Resolve equivalent complete contexts in the same function if context numbers differ. A zero side-table width can defer to equal complete ranges on the binding. A known conflicting width vetoes it. Support transit-only ABI ports. Use a same-width exact-value alias only when its width agrees. Preserve each hop's proof.

The scalar resolver can walk up to 16 same-width `INT_ADD` or `INT_SUB` definitions with exactly one constant. Reject constant-minus-variable and cyclic normalization. Accumulate displacement modulo the width. For unmasked equality or inequality against an adjustable numeric literal, move the displacement to the literal modulo the width. For unsigned order comparisons with widths 1–64, the supported sufficient bounds are narrower. For positive displacement and less/less-equal, subtract the displacement if the threshold will not underflow. For negative displacement and greater/greater-equal, add the magnitude if the threshold will not overflow. For example, caller `x < 7` proves the required `x + 3 < 10`. This is an implication check. Modular wrap means the converse is unsafe. Keep unsupported forms opaque.

For each guarded ancestor, every outer caller route must prove **some** source route, and every atom on that source route must be entailed. Accept exact atom identity or containment of a nonempty unsigned comparison interval on an identical unmasked subject of equal width and matching MUST/MAY strength. This is deliberately narrower than a general theorem prover. An unresolved protected projection keeps its observations and the frontier `guarded_interprocedural_field_slot_type_constraint_unsupported`.

**SameType owner transport.** Build a sorted root-to-owner directory. For a non-UNKNOWN, rangeless `same_type` relation between equal known-width semantic values, require each endpoint to identify exactly one owner. Ambiguity records `same_type_field_owner_ambiguous`. Skip missing or identical owners. Sort owner pairs in increasing order, retaining the strongest proof per pair and context with row ordinal as tie-break. Merge their sorted slot lists on the same key minus owner. For a scoped link require both matching contexts. Connect the first distinct pair per shared shape, trying the first left value against the right run and then the first right value against the left. Add the SameType endpoints and supporting provenance, retaining explicit premises separately. Use `same_type_field_slot_type_transport` and weaken by link strength. Owner groups, exact bits and identities remain separate.

Hard ceilings for this stage are 2,000,000 each for field, bit-mapping, candidate call-binding relation and SameType relation scans, 1,000,000 each for candidates, affine terms, retained bindings, owner-root rows and guard work tokens, 250,000 interned guard identities with 8 MiB text, and 100,000 emitted relations. Caller limits can reduce work. Skip building the call index for entirely local input. Preserve explicit partial status on exhaustion, including `field_slot_type_constraint_budget`, `field_slot_type_call_binding_budget` or `same_type_field_slot_index_budget` as appropriate.

### 10.3 Propagate without widening a fragment

Build incident relation lists in canonical row order for both endpoints using prefix sums and a flat array of 32-bit row handles. Exclude UNKNOWN strength, invalid endpoints and endpoints other than ordinary value nodes. Computed dependencies and address expressions are absent from this transfer list. The pointer-view pass has its own rules.

| Relation | Shape check | Traversal |
|---|---|---|
| `exact_bits`, `call_argument`, `call_return`, `phi_alternative`, `external_callback_capture`, `external_callback_event` | Two positive, equally long, in-bounds bit intervals | Lower forward, upper backward, legacy both |
| `type_assignability` | No ranges, equal known machine widths | Lower forward, upper backward, legacy both |
| `compatible_type`, `same_type` | Same rangeless check | Both directions for every bound |

A seed carries subject, kind, evidence width, current slice width, context, polarity, capability, selected interval, logical anchor and logical start. These fields form the state key. Strength and depth belong to the best known record for the key. Reject unknown kinds, unknown certainty, invalid intervals or an invalid anchor. An anchored fragment requires an explicit interval and must fit its logical width. With no anchor require zero logical start and an evidence width matching the selection, except that an unsized code-pointer use can traverse a matching machine interval while keeping its evidence width zero.

For a ranged edge oriented in the chosen direction use this transition.

```text
I = intersection(current.subjectBits, edge.inputBits)
if empty(I) then reject
out.begin = edge.outputBits.begin + I.begin - edge.inputBits.begin
out.end = out.begin + length(I)
anchor = current.anchor
logicalStart = 0
if anchor exists or length(I) < current.sliceWidth
    anchor = current.anchor or current.subject
    logicalStart = current.logicalStart + I.begin - current.subjectBits.begin
    require logicalStart + length(I) <= current.evidenceWidth
next.sliceWidth = length(I)
next.subjectBits = out
next.context = edge.context if present else current.context
next.strength = weaker(current.strength, edge.strength)
if unqualified PHI then next.strength = weaker(next.strength, MAY)
```

The branch implementation returns here for mapped transfers. Its explicit unequal-present-context veto occurs on the **rangeless** path. In particular a scoped mapped edge can replace an existing context in this helper. Preserve this distinction when checking parity. Rangeless edges also require an unanchored full-width interpretation starting at zero with equal evidence and storage widths. They cannot promote a partial or unsized interpretation to a whole value.

For example, a 32-bit use on A transferred only through A[8,16) → B[0,8) yields a view of the original 32-bit use anchored at A with logical start 8. A later B[4,8) → C[12,16) produces logical start 12. It cannot prove a 32-bit use of all of C. Persist the selected interval when partial or when needed by an anchor. Elide a redundant anchor on a full return to its own subject at logical offset zero.

Index direct seeds per occurrence, sorting by state key, strongest first, then row. Do not queue an isolated seed or a seed whose every viable transition is already supported by equal or stronger direct evidence. Use the same transition helper for pruning and propagation. Process a FIFO queue, skipping superseded entries. Reject a destination already covered by equal or stronger direct evidence or by the best known state. Queue a stronger arrival again. For a new derived row take provenance from the boundary occurrence, else the first support, else the destination. Append generated evidence after the walk. A MAY loop returning to a MUST seed cannot create an endless series of weaker copies.

The depth limit is the policy's pointer-transfer depth (default 100,000). Exceeding it adds `type_transfer_depth` once per omitted destination. Direct-pass defaults are 2M relation rows scanned, 1M eligible edges, 2M seed rows, 250k states, 1M pruning visits and 1M propagation visits. For whole-model calls, with F functions, H field observations, R relations and S seed rows, use the following inventory scaling.

```text
scan = clamp(R, 2_000_000, 25_000_000)
edges = clamp(R, 1_000_000, 25_000_000)
seeds = clamp(S, 2_000_000, 15_000_000)
states = clamp(max(8*F, 64*H), 250_000, 2_000_000)
pruningVisits = propagationVisits = max(1_000_000, 2*scan)
```

Use saturating arithmetic before allocation. Record separate relation-row, eligible-relation, seed-row, state and transition budget frontiers with the first omitted handle when available. Keep all previously accepted evidence. The capability tests exercise directed STORE/LOAD bounds, recursive convergence, split ranges, unsized code targets, guard-preserving helper relays and the 200,000-function budget calculation.

### 10.4 Trace the guards and type uses in the checked-in reports

These observations are checkpoints for a port. The O, G and C numbers are local to each example.

- In `SharedCrossFunctionFieldSlotCarriesTypeUse` the caller invokes a reader at 0x846800 **before** a writer at 0x846900. The reader uses four bytes from RCX+0x10 in FLOAT_MULT with 0x40000000. The writer stores four bytes from XMM1 to RCX+0x10. Local rows 0 and 1 become projected fields 2 and 3 of G6. The actual fact table and GTest require a MAY `type_assignability` relation from O7 to O31, producer rule 17, despite the report's closing oracle calling it compatible type. The MUST floating-point upper requirement on O31 reaches O7 as MAY. There are no current-memory-state rows. The ordering makes it especially clear why this relation cannot prove the load read that store.
- In `PointeeReadWriteCapabilitiesAcrossMatchedCalls`, O27 acquires a 64-bit read upper requirement under C2 and a separate write upper requirement under C3. These are two MAY routes even though both helpers use RCX. The direct uses in the two helpers are MUST in their own contexts.
- In `ScalarGuardUnsignedRangeRebasesAcrossCallOnlyRelay`, the leaf requires a selector below 7. Passing `x+1` under `x<6` or `x<=4` works. Passing `x+2` under `x<7` is insufficient, and the near-maximum wrapping route remains unresolved. Expect two symbolic entry ports and a partial model with five frontiers, four concerning missing implicit callers and one aggregate guard failure.
- In `UnguardedWriterThroughGuardedRelayKeepsFrontier`, an unconditional writer reaches a reader through a relay checking that a tag equals one. Retain seven field observations across three functions. Withhold the unconditional type edge and preserve the one guarded-projection frontier.

## 11. Regular type graphs and recursive pointer constraints

A regular type is represented by a finite graph of reusable variables. A list whose link points back to a previously visited candidate can be expressed without selecting a class name or unfolding another copy on each traversal. This is a **query result** over the published model. It does not mutate object membership.

### 11.1 Expand reachable field shapes

`query_regular_type_graph` accepts a root object group, optional context and four positive budgets. Defaults and hard maxima are respectively 256/4,096 nodes, 1,024/16,384 edges, 4,096/65,536 type annotations and 1,024/16,384 type constraints. Return `invalid_argument` for a stale model/index pair, empty model ID, invalid root/context or bad budget. An underlying failed row read is a query error. A valid but incomplete walk returns a graph and the reason.

Start a FIFO queue with the root at MUST. Intern the pair (group, context) into an ordinal. An existing node retains the stronger observed path strength and is not enqueued twice. Context combination accepts two equal IDs or either absent ID, choosing the present one. For each node, binary-search owner-to-field postings, visit matching rows in ordinal order and combine contexts.

| Condition | Edge to emit |
|---|---|
| Content equals a root occurrence of this object | `same_root_value` to the same group under the combined context. Retain any distinct points-to alternatives as well. |
| No compatible points-to row and no same-root edge | `field_contents`, with no target. Mark open if a content occurrence exists. |
| Each compatible points-to fact | `points_to_target` with field, value, target region, optional target group/node, points-to row and open-set flag. Combine path, field and points-to strength by weakest. |

Check the edge cap before interning a new target to avoid an unreachable node. If the node cap intervenes a route can still retain its target group without a query node. For a projected field, follow strictly decreasing source-field indices to the original machine access. Keep its local context separately from the caller context. Attach evidence by content occurrence under the route context or matching original context. For the latter, allow equivalent structured formulas in the same function. Compare alternatives, route completeness, ordered atoms, operand and controlling edge IDs, masks, widths, predicate and strength. Empty route lists fall back to predicate equality after checking owner and alternatives. An exhausted evidence budget suppresses further annotations while preserving structural edges.

### 11.2 Project variance and decompose recursively

Let `W → L` denote assignability from a stored pointer W to a loaded pointer L. For a usable pair of represented pointees A and B, a read through L asks whether A can supply a value for B. A write through L asks whether A can accept what B permits. This reverses the direction of the constraint.

```mermaid
flowchart TD
    W["W"] -->|"assignable"| L["L"]
    W -->|"points to"| A["A"]
    L -->|"points to"| B["B"]
    A -->|"read covariant"| B
    B -->|"write contravariant"| A
    A -->|"field +8"| C["C"]
    B -->|"field +8"| D["D"]
    C -->|"read under read"| D
    D -->|"write under read"| C
```

1. Index represented points-to routes by content and by source node/field. Deduplicate attached type rows by content and by node/field. Collect relation postings for sorted unique represented content occurrences, charging at most 16 times the constraint budget **before** deduplication. Only `type_assignability` can start a variance constraint.
2. Enumerate stored target × loaded target × loaded type evidence, charging each attempted combination against the constraint budget even if rejected. Require a whole-value data-pointer upper requirement with read or write capability. Combine all contexts and weaken by relation, both routes and evidence. An open target set limits confidence to MAY or weaker. Emit one directed constraint per key. Keep both the original stored/loaded fact IDs and the normalized source/destination IDs.
3. The key is (root relation, directional source node, destination node, capability row, context, variance, root source and destination points-to rows). Use zero for both root fact coordinates in derived keys. Reuse an existing constraint even if reached through another parent. This is how finite equations close. Keep the additional proof in the dependency table.
4. For every represented pointee field, index fixed, non-affine slots by **physical** offset and access width, optional logical interval and map count/hash. Recheck complete maps for equality. Hash the four 32-bit coordinates of each ordered mapping in little-endian byte order with 64-bit FNV-1a, offset basis 14695981039346656037 and multiplier 1099511628211. Keep at most 1,048,576 map rows. This structural pass intentionally excludes affine slots even though section 10 admits matching stride shapes.
5. Visit the growing constraint vector by increasing ordinal. Match corresponding slots of the parent's **directional** source and destination, then compatible routes. Inspect the destination slot's own capability evidence. Require nonzero evidence width. Plain slots must equal that width, logical intervals and all mapped value ranges must fit. Combine parent, route and evidence strengths and contexts as before. A nested write reverses the currently oriented pair. Two write reversals restore the original orientation.
6. Add or reuse the child. Emit a dependency keyed by parent, child, normalized source/destination fields, normalized points-to rows, capability and context. Swap field, value and points-to provenance together for a write. Retain the strongest equivalent dependency. Charge each attempted route pair and each evidence visit. Closure work and dependency count are each bounded by four times the selected constraint budget.

Run three separate iterative strongly connected component passes. Build forward and reverse lists, record DFS finish order, then walk predecessors in reverse finish order. Assign a dense component number only to a multi-member SCC or a singleton with a self-edge. The three adjacency definitions are structural node-to-node routes, directed variance constraints between nodes, and parent-to-child proof dependencies **between constraints**. A structural cycle need not imply either other cycle. This finite closure exposes equations and their support. It leaves nominal and polymorphic type selection open.

Concatenate applicable reasons in order with `+` — `recursive_type_constraint_mapping_budget`, `recursive_type_constraint_work_budget`, `source_model_partial`, `node_budget`, `edge_budget`, `type_evidence_budget`, `type_constraint_budget`. The last includes relation-scan exhaustion. Completeness is exactly an empty reason string. Regression checks include finite self-reference with an open alternative, a contravariant parent containing another write, disjoint packed slots, mutually recursive equations, a sibling CFG edge with a different guard and a zero-budget request.

### 11.3 Finite self-pointer oracle

In `RegularRecursiveTypeGraphSelfPointer` the nine-operation machine fixture at 0x9c0000 supplies this sequence. Use the arithmetic offsets from Low P-code. The short source sketch omits layout padding.

```text
linkAddress = p + 8
STORE64(linkAddress, p)
link = LOAD64(linkAddress)
valueAddress = link + 16
value = LOAD64(valueAddress)
updated = value + 1
destination = p + 32
STORE64(destination, updated)
RETURN updated
```

The exact root-value reference and the unresolved region alternative coexist. The recorded query from the unrestricted root reaches its context-qualified view. The two nodes yield twelve field routes, seventy type annotation links and one recursive component. The model has four unresolved frontiers, including unknown memory endianness. Preserve `source_model_partial` even though the recursive query itself terminates.

## 12. Source identity, snapshot encoding and durable publication

### 12.1 Reconstruct the PE adapter independently of graph residency

The PE source manifest and the machine-data payload answer different questions. The former identifies the input artifacts and maps addresses. The latter supplies exact mapped bytes and relocation expressions for analysis. Keep the distinction through reload.

**Manifest.** Accept 1–4,096 module rows and either partial or exhaustive coverage. Require a unique nonempty module identity up to 256 bytes, 64 lowercase hexadecimal SHA-256 digits for the source file, nonempty file and image, valid architecture and pointer size, matching code space, and a representable load base plus size. Require one architecture. Sort mappings by space name, load offset and module identity and reject overlap. Each image content ID is `pe-file-sha256-v1-` followed by the supplied file digest.

For the following two hashes start with the literal domain bytes, then append each component as ASCII decimal byte length, a colon byte, and its exact bytes. Format integers as unsigned decimal strings before framing. Use lowercase hexadecimal SHA-256 output.

| Output prefix | Domain and ordered components |
|---|---|
| `pe-target-architecture-sha256-v1-` | `recode.psm.pe_architecture_identity.v1`, machine, language ID, compiler spec ID, architecture ID, pointer size, big-endian flag 0/1, code-space name |
| `pe-image-set-sha256-v1-` | `recode.psm.pe_image_set_identity.v1`, architecture identity, module count, then (module identity, image content ID, image size) in **module identity** order |

Only an explicit exhaustive inventory gets the second identity. Neither formula contains the load base. Rebasing modules or changing their load-address order preserves the file-set identity while changing the address lookup.

**Mapped data.** Compare the loader and immutable provider's exact sorted inclusive region ranges and read/write/execute flags. Require at least one region per module, at most 65,536 per module, 262,144 total and 1,000,000 relocations. Check source extent, data space, containment and all address arithmetic before reading. For each region the initial safe byte count is `end - start + 1`.

1. Parse `IMAGE_REL_BASED_` plus a decimal type. Skip type zero padding. Locate every other relocation place in a source range. At each unknown **width** truncate that region's safe prefix at the place. Mark coverage `partial_unknown_relocation_extent`, count unknown fixups and omitted bytes. This quarantines the entire remaining suffix, including any unmodified placeholder bytes.
2. Check known widths 1–16 and full containment. Ignore fields entirely in a quarantined suffix. An intersecting field straddling the cutoff is a conflict. Translate region starts and fixup places by `loadBase + (sourceAddress - preferredImageBase)`. Check total safe bytes against the configured cap, at most 256 MiB. No silent truncation for budget overflow.
3. Read only safe nonempty prefixes in exact chunks of at most 64 KiB. Preserve byte order, readable and executable flags, and set read-only to the inverse of writable. A short read is an I/O error. Keep bytes as supplied. Decode type 3/width 4 (HIGHLOW) and type 10/width 8 (DIR64) as little-endian absolute targets, adding the base delta modulo the pointer width and using zero addend. For any other known-width formula preserve the addend with unknown kind and no target. Sort fixups by space and place, rejecting overlap.
4. Submit the resulting regions and expressions together via `replace_machine_data`. The PSM retains digests and mapped facts. Complete machine-derived module coverage requires the entire declared extent and stable relocation equations. An exhaustive **file** inventory cannot fill missing mapped bytes.

**Collision audit.** For graph-backed nodes add handles in dense occurrence order. Retain one unsigned 32-bit handle and one 32-bit sort prefix per node. Parse the first eight lowercase hex digits following `psm-node-sha256-v1-` or pack the first four arbitrary anchor bytes most significant first with zero padding. If formats mix compare complete anchors on every comparison. Otherwise compare prefixes, then complete byte strings on ties, then occurrence handles. Adjacent equal full anchors identify a duplicate. A shared prefix is harmless. Drop prefix scratch after validation and retain sorted handles for merging late symbolic ports. The prefix in this revision is 32 bits even where older notes describe 64. Never use the prefix as durable identity.

### 12.2 Portable generation schema

Keep four independent version axes. The semantic rule string is `program-semantic-model.rules.v52` in the current model. The emitted semantic schema is **58**, the compact container version is **2**, and the file repository quota database schema is **1**. A locator hashes the encoded artifact. A model ID identifies semantic content. Encoding a model in JSON and CBOR generally yields two locators.

Both encoders validate the model and serialize the same value tree. Preserve integer widths and signed displacements, distinguish optional nulls from numeric sentinels and retain row order. JSON uses compact UTF-8 with lexicographically ordered keys inside maps. Emit the initial header properties in lexical order, then the named arrays in the order below, then `statistics`. Graph bodies, image byte buffers, reverse postings, leases, query-local graphs and spill-file names are excluded.

The root header contains `schema`, `model_id`, `memory_state_epoch_identity`, `program_identity`, `source_manifest`, `complete`, `target_snapshot_version`, `machine_data_snapshot_version`, `pending_dependency_session_identity`, `pending_dependency_drain_restores_completeness`, nullable `pending_use_observation_relation_index`, `pending_use_observation_drain_restores_completeness`, `data_manifest`, `rule_set_version` and nullable `build_policy_manifest`.

- `source_manifest` records optional target architecture identity and image-set content ID, `module_mapping_is_complete` and modules with identity, image content ID, space, load base and image size.
- `data_manifest` records manifest and snapshot versions, Global DFG, exact, relocation-normalized and derived image-set content IDs, mapped byte count, `relocation_inventory_complete`, `all_modules_fully_covered`, regions, relocations and modules. Each region has absolute space/start, optional module/RVA, byte count, exact and normalized IDs, read-only, executable, optional endianness and stability. A relocation stores place, optional target, both optional module/RVA pairs, width, addend and kind. Each module summarizes its identity, size, covered bytes, region and relocation counts, complete coverage, optional normalized ID and whether identity is module-relative.
- The policy stores its ID and deterministic maxima for functions, occurrences, field observations, value-flow queries, work, dispatch feedback rounds, pointer/transfer/address depth, query states/call depth/materialized chain depth/alias candidates/dereference depth, unknown remainder selection, exit and return modes and partial results. Emit `maximum_estimated_graph_projection_bytes` only when nonzero.
- `statistics` stores functions, operations, values, memory accesses, value-flow transitions and queries, call input/output queries and pointer propagation depth.

The following compact schema uses brackets to denote lists and parentheses for nested records. A bit range is `{begin,end}`, an address is `{space,offset}`, storage adds `size`, and a bit mapping is `{value_bits,memory_bits}`. STORE fragments use `source_value_bits` instead of `value_bits`. Optional coordinates remain null when unproven.

| Array in emission order | Row keys and nested values |
|---|---|
| `external_lifetime_effect_contracts` | `id, space, entry, may_end_any_object_lifetime` |
| `external_memory_no_write_contracts` | `id, space, entry` |
| `functions` | `key(entity,space,entry), anchor, anchor_material, content, source_body_manifest_id, source_body_content_id, source_instruction_count, source_exact_instruction_count, source_observed_byte_count, source_body_bytes_complete, source_body_ranges[], module_identity, module_relative_entry, operations, values, calling_convention_profile, machine_effect_profile, memory_big_endian` |
| `node_index` | `function, kind, local_id, occurrence, stable_anchor, canonical_identity, stability, exact_group, semantic_domain, value_width_bits` |
| `implicit_entry_port_address_spaces` | One address-space string |
| `implicit_entry_ports` | `occurrence, space, offset, size` where space is a dictionary index |
| `cfg_edge_identities` | `function, local_id, stable_anchor, canonical_identity, stability` |
| `global_storage_identities` | `stable_anchor, canonical_identity, memory_space, module_identity, module_relative_start, absolute_start, size_bytes, stability, access_operation_occurrences[]` |
| `exact_value_groups` | `id, members[]` |
| `semantic_domains` | `id, members[], rules[]` using the spellings `copy.same-width.bits.v1`, `float.constant.quantity_update.v1`, `integer.constant.quantity_update.v1` |
| `tag_assignments` | `tag, domain, context, strength` |
| `object_groups` | `id, roots[], fields[], related[], memory_state_facts[], abstract_region, lifetime_epoch, stack_activation_ambiguous, incomplete, observed_layout_shape, origin(kind,address,function_scope,strength)` |
| `abstract_regions` | `id, kind, stable_identity, address, function_scope, lifetime_epoch, open_world` |
| `observed_layout_shapes` | `id, fields[(offset,width,bits,bit_mappings[],strides[],value_kinds[],read,write)], object_groups[], support_fields[], all_member_groups_complete` |
| `fields` | `owner, offset, width, bits, bit_mappings[], array_stride, address_terms[(index,stride)], operation, content, guard, strength, context, write, projection_source_field, projection_call_occurrence, projection_actual_occurrence, projection_byte_displacement` |
| `memory_state_facts` | `owner, offset, width, logical_bits, bit_mappings[], access_operation, context, alternatives[], complete, strength` |
| `points_to_facts` | `pointer, region, target_group, context, supports[], strength, target_set_open, region_displacement` |
| `pending_dependencies` | `source_pointer, source_region, source_target_group, source_context, source_strength, source_target_set_open, source_byte_displacement, relation, destination, bit_demand, role, context, memory_epoch_fact, transfer_ordinal` |
| `escape_facts` | `region, pointer, sink, boundary, context, strength, target_set_open, region_displacement` |
| `relations` | `kind, source, destination, source_bits, destination_bits, boundary, context, supports[], support_bundles[(rule_id,rule_version,premise_composition,occurrences[],premises[])], support_bundles_complete, strength, guard, transformation, environment_contract_id, byte_displacement` |
| `machine_data_reads` | `load_occurrence, space, address, width, mapped_bytes, read_only, executable, relocation_kind, resolution, image_content_id` |
| `indirect_call_targets` | `call_occurrence, image_reads[], value_flow_edges[(source,destination,kind,strength)], candidate_functions[], candidate_entries[], residual_unknown, expression_complete` |
| `virtual_table_metadata` | `call_occurrences[], table_address_point_space, table_address_point, metadata_slot_space, metadata_slot, metadata_record(space,address), schema, resolution, object_offset, encoded_type_name, hierarchy_attributes, base_class_count, unresolved_reason, reads[]` where reads omit the LOAD handle |
| `type_evidence` | `subject, kind, width, provenance, strength, context, bound, pointer_capability, subject_bits, logical_view_anchor, logical_view_begin` |
| `use_observations` | `subject, provenance, role, operation_input_ordinal, abi_argument_ordinal, related, relation, subject_bits, width, context, strength` |
| `contexts` | `id, subject, predicate, strength, alternatives[], conjunctive_contexts[], function_index, typed_predicates[], guard_alternatives[(complete,predicates[])]` |
| `frontiers` | `reason, occurrence, object, explanation, context, bits` |

A function source range stores `space, absolute_start, module_identity, module_relative_start, size_bytes, instruction_count, content_id, stability`. The ABI profile contains ID and compiler spec, argument and return lists of (ordinal, value class, storage), preserved storage, shadow space, first stack-argument displacement, alignment and variadic float mirroring. Machine effects carry ID, optional return-address size and stack pointer, preserved and volatile storage arrays, write rules (written storage, full storage, mode) and the established-convention flag.

Each memory alternative stores `sources[(operation,value,contexts[],source_bit_mappings[])], constant, guard, strength, invocation_routes[], invocation_routes_complete`. Each hop stores `call, guard, caller_context, caller_memory_base, caller_memory_offset, callee_memory_base, callee_memory_offset, bindings[], guard_field_bindings[(alternative,predicate,left,field,base_root,argument)], complete`. Preserve source order, hop order and indices into the final relation array. Guard atoms have `left, right, branch, comparison, alternative_group, edge, operator, strength, left_width_bits, right_width_bits, left_operand_mask, right_operand_mask`.

For interoperable rows, the following sequences enumerate integer codes starting at zero. Preserve gaps in the producer-rule table.

| Code family | Declaration order |
|---|---|
| Node / stability | `value, operation, global_memory, implicit_entry_port` / `canonical, local_fallback, absolute_fallback` |
| Relation | `exact_bits, computed_dependency, same_object, may_alias, subobject, points_to, same_type, compatible_type, semantic_tag, call_argument, call_return, phi_alternative, memory_value, address_expression, semantic_quantity, external_callback_capture, external_callback_event, type_assignability` |
| Transformation | `unspecified, exact_identity, extraction, composition, inversion, sign_extension, zero_extension, constant_fill, mask, computed, memory_load, memory_store, call_argument, call_return, phi_alternative, address_calculation, unresolved` |
| Producer rule | `unclassified, preserved_call_effect, address_adjustment, resolved_same_object, resolved_subobject, static_storage_identity, global_dfg_value_flow, memory_reaching_definition, local_exact_transfer, local_computed_dependency, semantic_quantity_transfer, phi_incoming_edge, call_argument_binding, call_return_binding, external_callback_binding` occupy 0–14. Skip 15. Codes 16–18 are `field_slot_type_compatibility, field_slot_type_assignability, same_type_field_slot_type_transport`. |
| Premises / strength | `unknown, all_of` / `must, may, hypothesis, unknown` |
| Type kind / bound / capability | Kinds follow section 10.1 in order. Bounds are `legacy_symmetric, lower_alternative, upper_requirement`. Capabilities are `none, read_pointee, write_pointee`. |
| Use role | `operation_operand, memory_address, memory_write_value, memory_read_value, call_target, call_argument, returned_value, branch_target, branch_condition, phi_alternative, callback_context, callback_event` |
| Guard predicate | Equal, unequal, signed less/less-equal/greater/greater-equal, unsigned less/less-equal/greater/greater-equal, nonzero, zero |
| Origin / region | `unknown, absolute_storage, thread_local_storage, stack_frame` / `unknown_external, absolute_storage, thread_local_template, stack_frame` |
| Escape sink | `global_storage, thread_local_storage, function_return, unknown_call_argument, callback_capture` |
| Relocation / read resolution | `absolute, relative_to_place, image_relative, unknown` / `unresolved, read_only_bytes, absolute_relocation, relative_to_place_relocation` |
| Indirect edge / metadata schema / resolution | `ssa_dependency, memory_store_to_load, target_to_call` / `unknown, itanium_type_info, msvc_complete_object_locator` / `unresolved, schema_validated` |

### 12.3 Compact encoding and strict reload

The compact artifact starts with a fixed **48-byte** header. All fixed container and directory integers are little-endian.

| Offset | Width | Content |
|---:|---:|---|
| 0 | 8 | ASCII `RCPMSNP1` |
| 8 | 4 | Container version 2 |
| 12 | 4 | Semantic schema 58 |
| 16 | 8 | Payload offset 48 |
| 24 | 8 | Payload byte length |
| 32 | 8 | Absolute directory offset, exactly offset plus length of payload |
| 40 | 4 | Directory table count, at most 256 |
| 44 | 4 | IEEE CRC-32 of the directory through EOF |

Emit an indefinite CBOR root map (`BF`), literal text header keys and values, each table name followed by an indefinite array (`9F`, rows, `FF`), statistics and a final `FF`. Use definite lengths for nested containers, canonical shortest unsigned arguments, major type 1 for negative `-1-n`, finite binary64 for floats and UTF-8 text. CBOR multibyte arguments use network byte order. Replace **map keys inside table rows only**, including nested maps, with text tokens `@0`, `@1`, etc. Allocate IDs in order of first encounter over lexically ordered map keys. Keep the same dictionary across all arrays. For each array checksum the exact bytes starting at the encoded table-name key through the array break, including both. Use reflected polynomial `0xedb88320`, initial state all ones and final bitwise complement.

Directory layout in order follows.

```text
"RCPTBL02"      u32 tableCount   u32 keyCount
repeat keyCount
    u16 keyLength    keyBytes
repeat tableCount
    u16 nameLength   u16 zero   nameBytes
    u64 payloadRelativeStart    u64 length   u32 crc32   u32 zero
```

Patch the header after writing the directory. Bound the dictionary to 4,096 distinct nonempty names, 256 bytes per name and 1 MiB combined. The reader restricts directory identifiers to ASCII letters, digits and underscore. Check magic, version, nonempty payload, arithmetic, repeated counts, unique names, zero reserved fields, ordered nonoverlapping nonempty in-bounds ranges, correspondence of table names to CBOR keys, all CRCs, exact end of directory and matching semantic version. Reject an out-of-range token or duplicate expanded map key. CRCs cover directory and indexed sections. The repository also hashes the entire file, including the header.

**Decoder behavior at this revision.** The explicit JSON schema allowlist is 2–54, 56 and 58. Compact format 2 allows 49–54, 56 and 58. Values 55 and 57 are skipped even though there are version comparisons at those thresholds. For old rows progressively restore only available facts. Pre-27 models lack use observations, pre-29 region displacements stay unknown, pre-30 bounds remain symmetric and pre-31 capabilities are absent. Pre-40 current-memory rows may use the older single-source representation. Schema 46 bundles become unclassified. Schema 47 retains producer identity but downgrades premise composition to unknown. Schema 48 adds independent premise arrays. Before 49 join legacy occurrence membership by handle, then rebuild the reverse directory. From 49 reject a second occurrence table. Version 53 adds symbolic ports, 54 conjunctive contexts, 56 logical type fragments. Schema 58 requires relocation-inventory completeness and value widths. Reject a version-4 machine-data manifest in an older schema. Preserve unsupported evidence as absent.

```mermaid
flowchart TD
    X["Encoded bytes"] --> F{"Compact magic?"}
    F -->|Yes| C["Verify directory and checksums"]
    F -->|No| J["JSON parser"]
    C --> H["Read header and table shapes"]
    J --> H
    H --> B["Decode bounded row batches"]
    B --> V{"Dense links and proofs valid?"}
    V -->|No| E["Return diagnostic"]
    V -->|Yes| I["Rebuild postings and apply spill policy"]
    I --> P["Publish immutable model"]
```

Limit input and output to 256 MiB and nesting to 512. Poll cancellation at 256-row/parser-event intervals and 64 KiB output boundaries. Never return a partial encoding. The first parse retains known metadata and empty table containers. Reject duplicate known root properties and wrong types, skip unknown extensions. The second converts recognized arrays, including source and data manifest arrays, in batches up to 8,192 rows or an estimated 4 MiB of JSON objects. Use saturating addition of 96 bytes per accounted parser event plus twice the key or string payload length. Accept one larger row up to an estimated 64 MiB. Rebase flat arenas as batches append and defer whole-model handle validation until assembly. These are staging bounds. A caller-provided input string and the resulting model can coexist.

Validation must include the following cross-table checks.

- Reconcile machine-data version, source mappings, function digests and byte coverage. Verify stable anchor preimages against owning functions. Detect duplicate canonical anchors and digest collisions separately. Require correctly ordered, unique symbolic port facts and matching address spaces.
- Validate dense IDs, endpoint kinds, reverse membership, sorted unique member/rule ranges and complete arena coverage. Check object roots, regions, stack activation flags and consistent field projections. Reconstruct layout descriptors from supporting fields.
- Check memory sources, disjoint fragments, exact coverage for complete selections, route bindings, constant width and exactly one owner membership. Match pending dependencies to source membership and directed relation, validate epochs, pinned session and pending cursor/frontier consistency.
- Check rule versions, sorted unique provenance and premises, and complete support unions. Known bundles of an incomplete relation must be contained in its support union. Directed field assignability requires explicit derivation evidence. Require coherent branch scopes, earlier conjunctive contexts and matching use roles, types and ranges.
- Validate read permissions, relocation evidence and digest provenance. Reject foreign indirect-call reads, unmatched candidate addresses and ungrounded ABI metadata. A resolved MSVC locator requires hierarchy evidence. Unknown metadata cannot publish a schema or type name.

Transfer the single mutable decoded owner to index reconstruction and expose an immutable generation only after success. Invalid schema/handles, exhausted resources, cancellation and backing-store errors are distinct outcomes. A partial **semantic** model may be a valid snapshot. A structurally corrupt snapshot may never be accepted as a partial model.

### 12.4 Immutable file store, quota and crash recovery

The normal build-and-publish path produces a model, streams compact bytes into a store-supplied seekable output with a 64 KiB buffer, releases the model at callback completion and returns generation identifiers and counts. The string APIs remain useful for diagnostics and interchange. The file store also handles opaque bytes independently of semantic decoding. The compact codec regression exercises a fixture with 96 independent 64-bit copies of one register into temporaries and a final copy into the return register, requires byte-identical encoding after reload, compares streaming and string locators, recreates the store and flips a bit in the encoded functions key. The altered table must fail validation.

Use `psm-snapshot-sha256-v1-` plus exactly 64 lowercase hex digits of SHA-256 over the complete artifact. Validate the grammar before constructing any filesystem path. The committed file is `<locator>/snapshot.psm`. Default maximum artifact size is 256 MiB, also the hard cap. Default aggregate quota is 4 GiB. Require both positive and the aggregate representable by signed 64-bit SQLite arithmetic.

Combine a static in-process reader/writer mutex with a repository lock file `.semantic-snapshot-store.lock` using Windows LockFileEx or POSIX flock. Retry the native lock every 5 ms for up to 30 seconds with cancellation checks. Steady-state reads share locks. Initialization, journal repair, publication, page enumeration and erasure take exclusive ownership. Release shared locks before reacquiring exclusive access when repair is needed. A producer must not re-enter this store while its callback holds the lock.

Use SQLite `.semantic-snapshot-index.sqlite3` with 2 MiB connection cache, file-backed temporary storage, DELETE journaling and FULL synchronous writes. Three tables share the prefix `semantic_snapshot_store_`.

| Suffix | Fields and invariant |
|---|---|
| `state` | Singleton 1, schema version 1, initialized flag, total bytes and legacy untracked bytes. Totals include outstanding reservations. |
| `generations` | Primary key locator, positive snapshot bytes and state 0 reserved, 1 committed, 2 erasing |
| `journal` | At most one singleton with operation 1 publish or 2 erase, locator, positive bytes and staging directory name |

One-time migration streams pre-existing files, indexes valid generation payloads and charges other applicable files as legacy untracked bytes. Exclude store metadata. Subsequent quota checks read the singleton. The bounded streaming scratch file, SQLite metadata and rollback journal occupy additional disk space beyond the committed quota.

```mermaid
stateDiagram-v2
    [*] --> Scratch
    Scratch --> Existing: identical generation
    Scratch --> Reserved: add quota and intent
    Reserved --> Staged: place payload
    Staged --> Renamed: atomic directory rename
    Reserved --> Aborted: discard reservation
    Staged --> Aborted: remove staging
    Renamed --> Committed: finish ledger
    Committed --> Erasing: record erase intent
    Erasing --> Removed: delete and debit once
    Existing --> [*]
    Aborted --> [*]
    Removed --> [*]
```

1. Under writer lock, remove a stale regular `.semantic-snapshot-stream.tmp`, initialize or repair the ledger, run the bounded producer, flush, close and verify the measured file length. Hash in 64 KiB chunks. For a committed identical locator verify bytes before deduplicating. A differing payload at that locator is a conflict. The already-encoded string variant can hash before locking and write directly to staging after reservation.
2. In a transaction check remaining quota with overflow-safe subtraction, require a clear journal, insert a reserved row, increment total and insert a publish intent naming `.pending-<locator>`. Create that sibling directory and install `snapshot.psm` there.
3. Check cancellation before atomically renaming the entire staging directory to the final name on the same filesystem. This is the publication point. Set state 1 and delete the journal together. A post-rename ledger failure can be reconciled later. Before rename, remove staging and roll back the reservation. Preserve the journal if cleanup fails.
4. On recovery validate the journal locator and derived staging name. If the final directory exists require a real directory and a regular file of the reserved size, remove staging and finalize the reservation. If absent remove staging and cancel the reservation. On actual load require committed state, enforce the read cap, hash all bytes and compare the locator before returning.
5. For erase, journal the intent and mark state 2 before removing the directory. Finish by deleting the row and debiting its bytes once in a transaction. Retry an interrupted deletion even if the directory already disappeared. Enumeration uses an empty or valid exclusive locator cursor, ordered `locator > cursor`, default 64, allowed 1–256, fetching one extra row to set `has_more`. This page returns metadata without reading artifacts.

Fault tests distinguish failure during flush, close, staging creation, promotion or final rename from a crash **after** rename. Also check cancellation during legacy migration, repeated identical publication, two processes competing for quota, unsafe locator text and on-disk corruption.

## 13. Query indexes, result pages and memory bounds

### 13.1 Rebuild postings deterministically

After build, resume or decode, construct a fresh index over finalized facts. Set the index model ID to the nonempty generation ID. Collect pairs of 32-bit key and fact ordinal, deduplicating the same key within one row. Sort by key then fact ordinal. A failed authoritative read must abort rebuilding. Replace the old index only after the new one is ready.

| Table | Posting keys |
|---|---|
| Relations | Each distinct source, destination and optional boundary. A provenance-only occurrence is not a relation endpoint. |
| Call bindings | Valid context ID of a primary `call_argument` or `call_return` relation |
| Fields | Operation and optional content occurrence, plus a separate owner group index |
| Current memory | Access operation and every fragment's STORE operation and value across alternatives |
| Points-to | Pointer occurrence and every retained support occurrence. A consumer looking for actual pointees must recheck the pointer field. |
| Escape | Pointer and optional boundary |
| Type evidence / use observations | Type subject only / distinct subject, provenance and optional related occurrence |
| Frontiers / object groups | Present affected occurrence / each root |
| Data reads / indirect targets / virtual metadata | LOAD / CALLIND / every supporting CALLIND occurrence |

In addition sort nonempty stable-anchor row ordinals in three directories. Node order is (function anchor, node anchor, node kind), CFG edge order is (function anchor, edge anchor), global storage order is storage anchor. To bind an old node or edge first locate the function by anchor and require equal content ID. A stable digest can then resolve a renumbered local ID. A node reference without the digest uses the content-qualified triple (function index, kind, local ID) in the canonical node table. If the fallback receives a digest too, require equality. Global storage also checks canonical verification material and stability class. Do not reuse an occurrence number as a cross-generation key.

For occurrence and context lookups use lower and upper bounds over **ordinals** and checked reads. A generic binary search on a forward iterator can make linear numbers of iterator increments. The returned interval can be read lazily. Some paths still use a linear function-manifest lookup or generic bounds. Estimate query work from the actual lookup plus the matching rows.

### 13.2 Distinguish three kinds of page

| Page | Selection | Guarantees |
|---|---|---|
| Client fact page | 64-bit zero-based `offset`, 32-bit `limit` default 256, allowed 1–4,096 | Original offset, full filtered count, owning rows in canonical order |
| Snapshot maintenance page | Exclusive locator, 1–256 rows | Keyset enumeration of durable artifact metadata |
| Temporary backing page | Logical byte page ordinal and a short-lived lease | Checked copy of fixed rows or selected payload bytes |

For a fact page set `begin = min(offset,total)` and `count = min(limit,total-begin)`. Offsets beyond the end return no rows without changing the reported total. Validate generation and supplied filter handles. Apply filters **before** paging. For example, a field query with both occurrence and group uses occurrence postings and tests the owner, a group-only query follows its membership list, and an unrestricted query traverses the table. For the group or shape envelope, inspect the complete physical field set even when the requested page is empty. Preserve lowest signed offset, highest representable exclusive end, dynamic-index presence and incomplete status for empty, zero-width or overflowing cases. The exact allocation size remains unknown.

A call-binding page is restricted to primary arguments/returns under the requested context. Typed role, current-memory, points-to and escape queries collapse repeated row ordinals. Result limits bound returned rows. Several methods, including unrestricted field and relation queries, first build a vector of all matches, so the limit alone supplies no working-memory guarantee. Indexed page construction can instead copy only the final slice when the matching count is already known.

### 13.3 Physical representation and spill decision

Use fixed-width immutable header rows with offset/count references into flat numeric or UTF-8 arenas. Examples include object membership vectors, evidence bundles and their premise arrays, compact field coordinates, context predicates, points-to supports and the occurrence-to-sorted-row permutation. Keep authoritative variable payloads beside the corresponding headers. The memory-state family reconstructs nested routes from a checked byte segment. Rebuilding the postings must leave these facts unchanged.

```mermaid
flowchart TD
    V["Resident tables and flat arenas"] --> Q{"Capacity above threshold?"}
    Q -->|No| R["Resident reads"]
    Q -->|Yes| B{"Aligned total within caps?"}
    B -->|No| D["Return resource diagnostic"]
    B -->|Yes| S["Partition by family policy"]
    S --> M["Contiguous file mapping"]
    S --> P["Stream compressed extents"]
    P --> L["Sealed page store and LRU"]
    L --> T["Checked logical row access"]
    M --> T
    R --> T
    T --> O["Owning query result or snapshot"]
```

Defaults in `SemanticQueryIndexSpillOptions` are 64 MiB resident **capacity** threshold, 2 GiB spill allowance, OS temporary directory, 64 KiB pages and 4 MiB frame budget per page store. Process-wide atomic reservations limit all simultaneously live temporary backing files to 16 GiB of logical payload and all cached frames to 64 MiB. These totals are separate from the durable snapshot quota. A zero resident threshold forces nonempty selected resident data through spill. A zero spill allowance is invalid. With any paging policy enabled require a positive page size and at least one full page fitting a cache no larger than the process cap.

1. Require compacted object-group storage. Account the ordinary vector capacities of the selected resident segments, logical used bytes and aligned storage separately. Keep existing backing where applicable. Return zero if within the threshold. Release unused capacity instead of creating an empty file when there is no logical data.
2. Split the payload by family into a contiguous mapping and a separately streamed page store. Both contribute to the aligned spill allowance. Reject overflow, impossible host sizes and excess budget before installation. Reserve process bytes atomically and return them on every failure or final release. Treat cancellation as a failed publication and a throwing cancellation callback as invalid input.
3. All family page policies default on, including **derived postings**. The options independently control type evidence, use observations, pending dependencies, points-to, value-relation indexes, escapes, fields, relations, node identities, memory states, contexts (headers and payloads), image reads, frontiers, indirect targets, source ranges, regions, global storage, CFG edges, implicit ports, function manifests, program data, tags, layout shapes (headers and payloads), object groups (headers, memberships and origin text), virtual metadata (rows and text), and external contracts. Disabling a family selects contiguous backing when spill occurs. It does not remove facts.
4. Write segments in bounded chunks up to 1 MiB. Resident bytes can be copied directly. For a paged source reconstruct bounded ranges. Stage and check the backing before exposing new views. Release replaced vector allocations. The same physical policy can be reapplied after reload without affecting portable encoding or model identity.
5. Two early releases reduce overlap. Once identity membership and its permutation are finalized, release the interning dictionary. If identity capacity exceeds the resident threshold, spill it immediately, honoring page backing only through 1 MiB and using contiguous mapping for larger random-access directories. After the final type producer and pointer-width lookup, the type table can spill before rebuilding the full index.

### 13.4 Extents, leases and safe ownership

The paged writer does not need a writable mapping of the full file. Split each logical write into independent extents of at most 64 KiB. Use zlib at best-speed level and keep raw bytes when compression fails to shrink the data. A compression error aborts the write. Append physically and record a 24-byte descriptor with two 64-bit offsets (logical and physical) and two 32-bit lengths (stored and logical). Keep physical bytes within the reserved logical size. At seal, sort by logical start, reject overlap and invalid lengths or physical ranges, flush, release writer mappings and enable reads. Unwritten padding reads as zeros.

On a miss allocate a zero-filled frame of `min(pageSize,logicalBytes-pageStart)`. Binary-search the first intersecting extent, including the previous extent if it crosses the start. For each overlap read its physical bytes, inflate when stored size is smaller, verify exact decoded length and copy just the intersection. A short read or damaged compressed extent is an error. Page boundaries and extent boundaries are independent.

Use a per-provider lock, monotonic access clock and LRU replacement among **unpinned** frames. A cache hit refreshes the clock and returns a lease. At capacity evict only a frame whose sole owner is the cache. On process-wide pressure snapshot weak callbacks of other providers in rotating order, release the registry lock and use nonblocking provider locks for reclamation. Retry reservation and reclaim local unpinned frames if needed. When all eligible frames are pinned, return `resource_unavailable`. Never evict a frame through a live lease. Track page loads, evictions, rejected pins, peak/current residency and payload usage.

For a row at byte offset `segment + ordinal*rowSize`, pin the containing page, verify returned ordinal and expected byte count, copy the available fragment, drop the lease and repeat until the row is complete. Even a row crossing many pages needs only one live pin. An inconsistent provider result is `resource_mismatch`. An invalid row ordinal is `invalid_argument`. Avoid exposing a pointer to an evictable page. A lazy range retains its source descriptor and an iterator-owned row copy valid until advance or another dereference. A contiguous range borrows from its owner. For compound paged views copy the selected text and numeric payloads or use lazy subranges. A mutation of backed storage must detach the affected segments first. Release temporary files when the last backing owner disappears.

**Build scratch is a separate lifetime.** A nonzero graph-projection policy (default 4 GiB) enables a monotonic file-backed allocator for selected detached graph arrays and flat operands. A zero policy keeps the heap path. Map lazily, preferring at most 64 KiB for the first extent and 64 MiB subsequently. When the current extent cannot satisfy an aligned request, require room for `bytes + alignment - 1`, grow the preferred extent to fit if necessary and clip to remaining capacity. A single allocation cannot cross extents. Clearing an array does not reclaim the underlying monotonic mapping. Destroy the arena after the last graph consumer. Heap worklists, nested records, allocator overhead, compression descriptors, temporary copies and OS file residency remain separate costs. None of the page or mapping budgets alone bounds whole-process RSS.

The generated `ThousandFunctionInventoryEncodesCompactSnapshot` fixture uses 45 copies, two address additions, a four-byte LOAD and STORE at offsets 0x20 and 0x28 and a return per function. Its manifest records 50,000 operations, 53,000 values, 2,000 fields, 104,000 relations, 57,000 type uses and zero frontiers. A sampled table in the Markdown report has fewer rows than the underlying model. The test retains stable answers after graph handles are dropped and exact graph sources reload from the body store.

**Regression probes.** Force spill with a zero resident threshold, compare the same query and encoded generation before and after reload, hold an owning text view while evicting its source, toggle just one family's paging policy, exercise a row across a copy-chunk boundary and cancel before installation. The cross-provider test uses five live providers with one 16 MiB page each. Exactly four such full frames fit globally. Admitting the fifth must evict at least one unpinned page, and re-reading the first provider must recover its original value. The scratch test with a 512-byte cap obtains 192 payload bytes in two extents totaling 382 mapped bytes and rejects a further 200-byte request without increasing mapped capacity. Check that destruction removes all temporary artifacts.

## 14. Integrating the services with a live project

A graph handle, a canonical input locator, a viewer page, a PSM snapshot and a published bundle are five different objects. The runtime must be able to open a large project, answer a small query, outlive a crashed writer and reject stale input without rebuilding an entire generation in the foreground.

### 14.1 Source admission and reuse

1. Read a revision-pinned function page with a keyset cursor (address space, entry offset, function ID). A task processes eight functions per DFG batch. The project enumeration page cap is 512.
2. Require owned ranges, a usable function identity and a positive source sequence. Bound the sum of body spans to 64 MiB, instruction rows to 250,000 and Low P-code operations to 2,000,000 per function by default. Check for wrap before adding. Page discontiguous ranges. A nonterminal page must advance. Reject inconsistent counts, out-of-body rows, empty bodies, zero lengths, inconsistent available bytes or mismatched P-code addresses.
3. Compute `source_body_revision` as the maximum of function and instruction row event sequences. Reuse validation reads metadata without decoding operations. Source navigation changes need not change the number. Instruction, byte, processor context or Low P-code edits must invalidate affected input.
4. Prefer persisted P-code. For an empty sequence require a decoder and full bytes. Start with the default processor context, override matching names with per-instruction values and append new names. Decode and check address, length and bytes against the persisted instruction. Return a detached input. The adapter initially declares CFG successors complete. The builder still checks for unmodeled transfers.
5. Enumerate initialized regions as metadata. Check overlap, permissions and holes. Use lazy integrity-checked reads. The project provider bounds one read at 1 MiB as well as the caller budget. PE data is little-endian. An unchanged loaded PE memory epoch permits importing supported relocations. Unsupported forms, missing source metadata or later memory writes prevent an exhaustive relocation claim. Exact surviving bytes remain usable.

For each runtime fingerprint start with the literal domain below. Append each component as decimal byte length, a colon character and its bytes without a terminator. Format numbers in decimal. Compute SHA-256 and use its hex digest.

| Domain | Ordered components |
|---|---|
| `recode.runtime.global_dfg.effect_profile.v1` | If absent, only `no-resolved-profile`. Otherwise profile ID, compiler spec, shadow bytes, first stack offset, alignment, mirror flag as 1 or 0. Then argument list and return list separately, each sorted by ordinal, class number, space, offset and width. Append count then those five fields per record. Finally count and each validated preserved space, offset and width. |
| `recode.runtime.global_dfg.source_profile.v1` | Artifact format, architecture hint, language ID, compiler spec ID, artifact SHA-256, effect digest, algorithm ID (default `global-dfg-local-v2`), body schema (7), source-provider schema (1). Reject missing effect or algorithm identity and zero schemas. |
| `recode.runtime.global_dfg.machine_data_identity.v1` | Nonempty machine-data manifest content ID. |

### 14.2 Checkpoint and publication protocol

```mermaid
flowchart TD
  Q["Admit or coalesce build"] --> A{"Fresh matching DFG for requested PSM?"}
  A -->|"no"| D["Build or reuse local bodies in pages"]
  D --> R["Reconcile member revisions"]
  R --> F{"Fence and checkpoint valid?"}
  F -->|"no"| X["Reject staging result"]
  F -->|"yes"| P["Publish DFG-only bundle"]
  P -->|"DFG alone"| Z["Serve active generation"]
  A -->|"yes"| H["Restore DFG members for PSM"]
  P -->|"PSM requested"| H
  H --> S["Acquire slot and build PSM"]
  S --> I["Stage query rows and snapshot"]
  I --> C{"Same DFG and valid writer?"}
  C -->|"no"| X
  C -->|"yes"| B["Publish paired bundle"]
  B --> Z
```

The durable task's version-1 payload carries product (`dfg` or `dfg_psm`), revision, generation ID, inventory cursor, membership cursor and stage. Accept consistent stage/product pairs. Stages beyond `build_dfg` require an existing generation. A saved function cursor says nothing about the contents of an in-process semantic solver.

- **`build_dfg`.** Reuse an active compatible generation for a PSM request at the same revision. Otherwise claim a staging writer with its attempt fence and lease owner. Skip checkpointed rows. Record external functions explicitly. Attempt exact reuse under matching profile, source revision, built predecessor membership and canonical locator/graph revision. Copy sealed page references and reverse postings. Missing reusable pages require construction. An integrity or storage error must propagate. When building, record the exact locator and graph revision and write viewer sections. Keep unavailable frontiers for admissible missing inputs. Count built, external and unavailable members. Recheck projection revision during work and before yielding.
- **`reconcile_graph_revisions`.** Walk staged membership by exclusive key in batches of 128. Compare latest locator and graph revision for each built member. Late no-return information can revise an earlier caller. Refresh changed identities only when the source-body revision agrees. A changed source invalidates the attempt. Recount coverage before publication.
- **`restore_dfg_for_psm`.** Page through sealed membership and restore built inputs at their exact graph revisions. Preserve missing/external coverage. Continue after the last membership key. A cold restore passes through the canonical graph builder.
- **`build_psm`.** Check for an already fresh result. Acquire a nonblocking process-wide exclusive PSM slot. Supply the graph service, source manifest and cancellation callback. Emit normalized query rows in bounded transactions under the PSM stage fence, verify counts and seals, and publish the compact snapshot through the snapshot store.

DFG and PSM publication each check `projection_checkpoint` and the expected writer inside the SQLite `BEGIN IMMEDIATE` transaction that swaps the active pointer. The PSM transaction also requires the DFG on which it was built. Publish a DFG-only bundle first, then a paired bundle when ready. Last-good PSM metadata may be visible as stale after a DFG replacement. Never use its proofs to warm the new DFG. A crash between file publication and catalog commit can leave an orphan. No active reader should see a partially indexed product.

Runtime limits detached graph estimates to 1,536 MiB, functions to 200,000, occurrences and work items to 100 million each. Per-snapshot limit is 256 MiB and aggregate snapshot-store limit is 4 GiB. Compare sampled positive process-private growth with the smaller of 6 GiB and available physical memory above a 4 GiB reserve when host counters exist. Low initial headroom or a busy slot defers admission. Runtime pressure can yield for retry after ten seconds. Breaching the fixed growth ceiling fails with `resource_limit_exceeded`. Sampling can miss peaks and includes other work in the same process.

### 14.3 Objects, pages, reader pins and cleanup

For traversal, look up an exact member in the fresh active DFG. External/unavailable is a resource failure. Reject a stale generation or revision. Obtain a scoped lease or read the checked canonical input and restore that revision. Resolve direct entries via generation, space, offset and availability. Preserve multiple matches.

For inspection, serve `blocks`, `cfgEdges`, `operations`, `values`, `memoryAccesses` and `callBoundaries` from an immutable directory keyed by generation, function, section and revision. Encode contiguous groups of at most 64 rows. Batch at most 64 references and 8 MiB of encoded payload. Verify only the objects overlapping the requested interval. A missing directory requires a rebuild. Viewer pages do not load an entire graph.

A writer registers pending object IDs under a durable fence before exposing new packs. Commit locator or page reference, reverse ownership posting and deletion of the pending marker together. Backfill and orphan scans are bounded to batches of at most 1,024 during background work. Reclaim only after excluding every current reference and live pending owner.

```mermaid
sequenceDiagram
  participant U as Reader
  participant C as Catalog
  participant W as Writer
  participant G as Collector
  U->>C: Pin bundle B and read page
  W->>C: Activate newer bundle C
  G->>C: Test eligibility of B
  C-->>G: Keep while pinned or in grace
  U->>C: Release pin or allow expiry
  G->>C: Recheck roots and detach B
  G->>C: Commit retirement fence and journal
  G->>G: Erase only unshared artifacts
  G->>C: Advance durable cleanup phase
```

A reader pin protects retention. Freshness and generation checks still apply. Paged reads echo the opaque `{pinId, ownerId, bundleId}` while more results exist. Renew the five-minute lease on continuation. Release on completion and use short pins for point reads. Cap active pins at 4,096. Preserve a maximum expiry watermark per bundle for the 15-minute grace rule. Value-flow cursors additionally retain process-local state.

The collector scans at most 512 historical bundle rows per candidate page by publication order. A page with no eligible bundle can still advance. Recheck active/staging products, sharing, reader grace and writer fences before detaching. Durably fence a generation before external deletion. Distinguish already-removed and shared files. Remove unshared PSM snapshots through the store journal, normalized PSM rows in batches of at most 4,096 (up to eight batches per claim), then DFG page references, section directory and function membership incrementally. Restrict deletion to analysis-owned, unreachable packs. Reconcile obsolete pending markers and quota-ledger orphans under fresh ownership checks. Project open performs bounded probes and schedules work.

### 14.4 Query protocol

Use `programAnalysis/` for the first table. All DFG submethods except release require `generationId`. Use `programSemantics/` and `psmGenerationId` for the second. Cursors are exclusive unless described as offsets. Large response pages are capped at 1 MiB. Surface malformed paging arguments as invalid parameters (`-32602`). Keep stale, unsealed or corrupt product errors distinct from an empty valid result. N/M denotes default and maximum page sizes.

| Method | Required selection and paging | Result |
|---|---|---|
| `build` | Optional unique, nonempty subset of `global_dfg`, `program_semantic_model`. Default DFG. PSM adds its prerequisite. | `taskId`, `coalesced`, `newRun` and effective products. Work continues asynchronously. |
| `status` | No parameters | Active product identities, freshness, bundle, task phase, progress, pause state and last error. |
| `dfg/functions` | Optional `afterFunctionKey`, `pageSize` 64/128 | Membership, coverage and revisions, `nextFunctionKey`. |
| `dfg/functionForId` | `functionId` | Exact metadata and membership key. |
| `dfg/functionSummary` | `functionKey` | Revision, counts and completeness. |
| `dfg/functionPage` | `functionKey`, section, zero-based offset, pageSize 64/128 | Rows, total, revision and next offset. |
| `dfg/valueFlowPage` | `functionKey` and one positive `valueId`, or opaque cursor. Direction defaults forward. At most 32 half-open `{beginBit,endBit}` u32 ranges. `limit` 128/256 and `workItems` 128/512. | Nodes, range transitions, guards, chains, witnesses and frontiers, optional next cursor. |
| `dfg/valueFlowReleaseCursor` | Exact cursor | Idempotent `releasedOrAlreadyExpired`. |

For a new traversal walk reachable calls from the leased root. Bound preloading to 128 graphs, depth 8, 256 distinct entry lookups, 4,096 boundaries and 256 dispatch candidate addresses per call. For an indirect boundary query the paired sealed PSM by **function key and graph-local operation ID**. Construct a private target overlay with the original residual uncertainty. Restore candidate bodies through the entry index. Missing evidence leaves the call open. If expansion is cut, seed `call_target_expansion_limit` into the canonical query so every page remains partial. Continuations retain that environment. Restart or eviction expires the process-local worklist regardless of a remaining reader pin.

For PSM reads store large local IDs as exact decimal text in endpoint indexes. JSON may carry safe integers as numbers. Preserve full-width IDs and address offsets beyond that range as canonical unsigned decimal strings. Avoid a floating-point map key.

| Method | Selection and continuation | Indexed meaning |
|---|---|---|
| `nodeViews` | functionKey, nodeKind, localId, afterGroupId, 64/128 | Groups with this root or direct field operation/content endpoint. An endpoint-only membership can have zero roots. This projection is narrower than the service's full occurrence view. |
| `functionGroups` | functionKey, afterGroupId, 64/128 | Group summaries for one function. |
| `group` | groupId, afterFunctionKey, 32/32 | Group and contributing functions with root counts. |
| `groupFields` | groupId, afterFieldIndex, 64/128 | Physical bytes, bit maps, stride, guards and stable operation/content references. |
| `fieldEvidence` | anchorKind operation or content, stableAnchor, cursor (groupId, fieldIndex), 64/128 | Reverse seek. Write up to two postings per field. Resolve dense function ordinals via the generation dictionary. |
| `groupRelations` | groupId, afterRelatedGroupId, 64/128 | Distinct directed neighbor groups. |
| `relations` | functionKey, nodeKind, localId, incoming/outgoing, optional relationKind, afterCursor (relationKind, relationIndex), 8/16 | Separate source and destination indexes. Keep bit maps, transformation, certainty, guard, context, boundary and proof count. |
| `proofs` | relationIndex, afterProofIndex, 8/16 | Relation-local support items, each at most 8 KiB. Missing relation yields an empty page. |
| `explain` | Same as proofs | Claim or null plus proof items with explicit relation/bundle parents. Expansion covers one relation per request. |
| `context` | contextId | Typed guards, operand identities, caller alternatives and conjunctive references. |
| `dispatch` | functionKey, at most one of callsiteAnchor and afterCallsiteAnchor, 32/128 | Candidate entries and bodies, backing reads, relocation and flow evidence, residual. |
| `tags` | Optional exact tag, afterAssignmentIndex, 64/128 | Snapshot assignments carry source `psm_generation` and null overlayId. User-seeded overlays are separate service results. |
| `frontiers` | At most one filter from functionKey, groupId or reason, afterFrontierIndex, max 128 | Unknowns indexed by scope, with anchors, contexts and optional bits. |

All projections are generation-local and sealed. Never interpret a missing index or seal as evidence that a field or relation does not exist. A practical UI route starts at a DFG value, follows `nodeViews` to `groupFields`, returns via the exact operation anchor, follows `relations` to `explain` and expands a `context` or `dispatch` only when needed.

## 15. The separate candidate-driven recovery example

`GlobalDfgClassRecoveryAnalyzer` lives under `global_dfg/tests/simple_class_recovery`. Its test-local contracts expose `recover(candidates, policy)`. Port it separately when reproducing the Global DFG acceptance tests. Supplying its family keys to production recovery would leak the answer into the input.

### 15.1 Candidate prepass and field scan

Reject an empty candidate set, missing service, malformed candidate, excess candidates or a zero work limit. Defaults are 256 candidates, 16,384 scanned/retained evidence rows, pointer depth 8 and 4,096 transparent value-flow queries, plus the nested DFG policy. Each candidate needs an opaque nonempty family ID, function, exact nonempty base storage, increasing signed half-open byte interval (default 0 to 256), and optional revision pin. A missing or stale requested graph is a request failure.

```mermaid
flowchart TD
  C["Explicit family roots"] --> P["Pin graphs and collect discriminator evidence"]
  P --> F["Family tag and offset sets"]
  F --> A["Resolve each local access"]
  A --> B["Physical evidence with guard and path"]
  A --> R["Exact terminal bit selections"]
  B --> S["Check self stores and overwrites"]
  S --> V["Base and tag variants"]
  S --> N["Nested paths and constructor evidence"]
  R --> V
  R --> N
  V --> O["Layouts plus separate partial flags"]
  N --> O
```

**Pass one.** Load and retain every graph and its `analyze_discriminator` result. Pin the query to the loaded graph and after the first call to the first target epoch. A changed epoch adds `target_snapshot_changed`. Retain discriminator incompleteness. Only same-object-proven observations contribute known tag values and offsets to each family's sets. Doing this first lets an earlier constructor use tags discovered by later methods.

**Pass two.** Build access-ID postings for each candidate. Walk memory accesses with an operation cursor. The scan counter is shared across candidates. Charge even unrelated accesses. Exhausting either scanned or retained capacity adds `class_recovery_evidence_budget`. Skip missing operation/address and zero width. Resolve the address as follows.

| Definition | Result |
|---|---|
| Candidate storage with no defining operation, or selected `unique` operation output | Root with zero displacement and empty path. |
| Constant | Signed displacement from 1–8 bytes. Alone it has no root. |
| Unary COPY | Recurse with a path-local visited set. Reject repeated IDs and expression depth greater than 64. |
| INT_ADD or INT_SUB | Combine a rooted expression with a checked signed literal. Permit the literal on the left for addition. Reject negating minimum signed 64-bit value. |
| Addition of scaled index | Try either operand order. Require binary INT_MULT with a positive integer factor fitting u32 and an identified index storage. Record one stride and storage. |
| Pointer LOAD | Spend one level, resolve the LOAD address, require a rooted non-indexed parent, append its current offset to the pointer chain, check the depth bound, reset the local offset to zero. |
| Unresolved | Fall back to the access's normalized offset only if its normalized base equals the exact candidate slice. Mark a still-unresolved candidate-dependent expression partial. Ignore an unrelated expression. |

Filter by **starting displacement** in the candidate interval. Retain family, function, graph revision, access/operation IDs, width, direction, local guard, pointer path, optional index/stride and provenance. Collect same-object tags for this access, sort and deduplicate. Conflicting offsets or incomplete contexts weaken the record. The constructor shortcut requires one known family offset and known values. Clear the active tag on a different block, a skipped direct CALL or a write of that discriminator. After recording the write, activate the stored tag only for a known equal-width constant, a complete local guard and a modeled, complete CFG. Retain the STORE witness on following qualifying accesses. This is a local shortcut with weaker coverage than the PSM memory solver.

### 15.2 Logical fields and identity tests

For a rooted LOAD, run forward value flow on the whole content value. Build inverse adjacency only for local, same-revision payload transitions with a value source, exact mapping and identity, extraction/composition or inversion semantics. Candidate terminals are stored-width local SSA values with incoming exact edges, excluding the container itself, sources of further exact edges and values stored as complete containers. Seed the destination ranges of each terminal. Walk backward with visited (node kind, ID, interval). Pair source and destination ranges only when the lists align and each pair has equal width. For a nonempty intersection `[l,h)` with destination `[d,d+w)`, request `[s+l-d,s+h-d)` from its source beginning at `s`. Coalesce overlapping/touching demand within that route. Keep proper nonempty, in-bounds container subranges and their witnesses. Sort selections by begin, end and terminal.

On a same-width STORE, reuse earlier logical read intervals only for the same function, revision, displacement, container width, pointer path and discriminator set. Remove duplicates but **keep touching fields separate**. Query backward for each interval. Count queries and transitions, retain known witnesses and record any partial reasons separately from byte-layout completeness. A missing exact extraction does not justify creating a named source bitfield.

A full pointer-width root STORE can establish a self link if the stored expression resolves to that same root, displacement zero, empty path and no index. Any non-self write to that family/offset blocks self rebasing. To rebase a nested observation for aggregation require a complete context and one self tag at the first path step. Check all its tags against that tag. For a tagless nontrivial known guard require matching guarded root evidence in the same function and revision. Inherit the supporting tag and provenance, then remove just the first path component. Preserve the original path in raw evidence. A single unambiguous tagged link may point back to the matching variant. An untagged self link can point to the base.

A stored direct call result can supply a stronger nested-layout key. Require full pointer width, nonempty resolved outputs and no unresolved remainder. Each non-unknown alternative must lead to a callee revision and value forwarding the **same** exact input storage. Resolve that input at the matching site. Require nonempty alternatives with no unknown value, unknown certainty, unresolved remainder or foreign caller. Merely returning memory from a common allocator is insufficient.

### 15.3 Aggregation and expected outputs

1. Aggregate root bytes by (offset, width, indexed flag, stride), preserving read/write counts and tag sets. Aggregate logical fields by offset, container width and exact bit range. Separate widths and overlaps remain observable.
2. A split requires at least two tag values and exactly one offset. Multiple offsets with enough tags add `conflicting_discriminator_offsets`. Create `recovered:<family>` and its `:variant:<decimal tag>` children. The discriminator itself, multiply tagged fields and fields with untagged uses stay on the base. Only an exclusively single-tag non-discriminator moves to its child.
3. Aggregate other observations by family and pointer chain. Use the chain plus ordered structural signature of offset, width, indexed/scalar and stride, or replace the signature with the unique proven forwarding target at the first path step. Combine matching nested views across families. Assign ordered IDs `recovered:nested-pointer-target:N` or `recovered:shared-pointer-target:N` and connect parent pointer slots. This shape-based sharing is specific to the example.
4. Return layouts, raw byte and bit evidence, target revision, visited states, query and transition counters, deduplicated incompleteness lists and both flags.

| Fixture | Concrete acceptance test |
|---|---|
| `InterproceduralClassRecovery` | 11 layouts, 47 physical evidence rows, 20/20 oracle ranges matched, no extras, 26 flow queries, 134 visited states. Entity and Actor share a forwarding-constructor target through +0x10 with child fields +0x20 and +0x24. The indexed camera access begins at +0x40 with stride 4. |
| `PackedStructBitFieldClassRecovery` | Two physical observations of a two-byte slot at +0x20. Exact logical intervals [0,3), [3,10), [10,16). Six logical evidence rows, four queries, 42 transitions. Byte recovery succeeds while bit analysis records unmodeled dependence and unresolved memory content. |
| `OverwrittenSelfLinkKeepsDistinctObjectProvenance` | +0x28 receives three writes and one read. The later four-byte +0x50 read remains under pointer path [0x28]. The constructor's old self store cannot absorb it. |
| `CommonAllocatorDoesNotEstablishNestedTypeIdentity` | Both parents use +0x10 and a common allocator. One child reads four bytes at +0x20 and the other reads eight. Return two distinct nested targets even if both also use +0x30. |

## 16. Reproduce the evidence and test a new implementation

### 16.1 Seven bits out and back

The `SevenBitFieldRangeTraversesCallReturn` fixture is a useful small counterexample to full-register taint. Use eight-byte data operands and constant direct targets. Functions A and B have two and one basic blocks respectively.

```text
A  0x1d000  RCX = COPY RDI          B  0x1e000  u500 = INT_AND RCX, 0x7f
   0x1d001  CALL 0x1e000               0x1e001  u508 = INT_LEFT u500, 3
   0x1d002  u510 = COPY RAX            0x1e002  RAX = COPY u508
   0x1d003  RETURN 0                   0x1e003  RETURN 0
```

```mermaid
flowchart TD
  A["A before call, RCX bits 0 to 6"] -->|"match site"| B["B entry RCX"]
  B --> M["AND 0x7f"]
  M -->|"source 0 to 6"| L["Shift left by 3"]
  L -->|"destination 3 to 9"| R["B exit RAX"]
  R -->|"same site"| C["A call effect RAX"]
  C --> U["u510 bits 3 to 9"]
  Z["Constant zero fill"] -.->|"other output bits"| L
```

Forward demand `[0,7)` at A's RCX reaches B's masked temporary at `[0,7)` and the shifted temporary, RAX and A's use at `[3,10)`. Run backward from that use. Require the same call boundary, reverse interval translation and caller RDI. Asking further back than the installed caller inventory can add `no_caller_for_implicit_entry`. It cannot justify an additional origin at some other call site. In the reference report B has four operations and seven values, A four and six. Mutating the shift to a variable count should invalidate exact positional recovery.

### 16.2 A narrow write inside a larger caller object

Reconstruct `CallsiteNestedStackAddressTranslationComposesPartialByteFragments`. The caller initializes four bytes of a stack object and passes a pointer. Arrange the arguments so caller `RSP+0x104`, relay `RCX+4` and writer `RDX-0x0c` refer to the same byte. The writer replaces two bytes one byte inside the interval. Resolve the post-call four-byte range at the caller.

| Destination bytes | Source | Source bytes |
|---|---|---|
| [0,1) | Caller V11 via O3 STORE | [0,1) |
| [1,3) | Writer V5 via O2 STORE | [0,2) |
| [3,4) | Caller V11 via O3 STORE | [3,4) |

All three fragments retain origin identity. They are in address order. For an illustrative little-endian run, initialize to `0x44332211` and write `0xbbaa`. The recomposed scalar is `0x44bbaa11`. Requesting five bytes keeps the three fragments and adds `partial_memory_byte_coverage`. Change the writer's target set from closed to known-plus-residual. The route remains explainable alongside an unknown modifying alternative. Both mutations are required checks.

### 16.3 Dispatch after construction

Reconstruct `ConstructorStoredVptrCallindResolution` with the following data. Include two installed bodies at `0xa50000` and `0xa51000`. Initial object data suggests an older table. The active table slot at `0xa60008` has an eight-byte absolute relocation to `0xa51000` in read-only non-executable data.

```text
0xa40000 #0  p = INT_ADD RCX, 0
         #1  STORE space1, p, 0xa60000
         #2  table = LOAD space1, p
         #3  slot = INT_ADD table, 8
         #4  fn = LOAD space1, slot
0xa40001 #0  CALLIND fn
```

```mermaid
flowchart TD
  E["Initial object image"] --> J{"Current object pointer source"}
  W["Local vptr STORE"] --> J
  J -->|"reaching write"| T["Reload table 0xa60000"]
  T --> S["Read table slot 0xa60008"]
  S --> D["Indirect call"]
  D --> K["Candidate 0xa51000"]
  D -.-> U["Residual unknown target"]
```

Match the STORE to the first LOAD. Consult the image for the second LOAD. The image-read row belongs to operation 5 and the target expression to operation 6. Preserve the six local flow edges. The candidate set contains only the new method. The expression is complete, yet residual target uncertainty survives. The checked-in model has no ordinary current-memory facts and three frontiers (`call_target_residual_unknown`, `unknown_memory_endianness` and `local_store_not_proven_reaching`). This separates static target evaluation from full memory-state admission. Reading the initial object vptr from the image or converting a singleton candidate set into an exhaustive dispatch is incorrect.

### 16.4 Composed fixture

Use `ProgramSemanticModelMegaInterproceduralRecovery` after the smaller gates. Build one common reader with object-relative fields, an inline access at +0x38, a pointer slot at +0x10, a read at child +0x20 and an affine element. Send tag-one and tag-two callers through direct, relay and adjusted paths alongside an unguarded caller. Add an independent device family with tags three and four, two untagged layouts, a fifth-argument stack relay, a three-function recursive component with a zero-counter stop and a four-lane vector update. Keep all source names in the oracle.

- Recover conditional fields at +0x50 and +0x58 for the first family and +0x20 and +0x24 for the second. Preserve the tag-one guard through the unchanged relay. Do not apply the parent's tag-two guard to an adjusted child.
- The two nested +0x20 pointee views can share a candidate shape. Keep distinct roots. Retain the inline access on the parent. The untagged configuration has a four-byte read and eight-byte write.
- Demand the fifth pointer from incoming RSP+0x28 and match its outgoing STORE. For the 16-byte vector keep the floating [32,64) read/compute/write independent of neighboring lanes. Do not assert whole-vector identity.
- The baseline has 18 functions, 136 operations, 215 values, seven symbolic ports, 30 accesses, four transparent queries, 20 call-input and eight return queries. It records 439 relations, 74 field observations, 374 type uses and 16 frontiers. It is partial. Distinct unresolved causes include missing outer callers, non-return storage and a recursive call-depth/cycle cut.

### 16.5 What the tests actually compare

The pinned service test trees contain 624 distinct GoogleTest declarations counted statically. The split is 266 Global DFG, four candidate-driven examples and 354 production recovery tests. This count includes opt-in cases. It is not a passing-test count.

| Target and scope | Acceptance work |
|---|---|
| `global_dfg_tests` | 180 core tests, 67 integration, 10 bit-range, nine boundary and four test-only recovery cases. Check canonical graph shape, queries, evidence, cache invalidation, telemetry, cursors and full reports. |
| `class_recovery_tests` | The main aggregate links the shared DFG support and report generator. It covers the solver, integration families, mutation, scale, capabilities, recursive types, snapshot codec/store and invalid input. |
| `class_recovery_query_index_spill_tests` | Eight independent page-store cases. Exercise indirect target storage, reads and ownership separately from the aggregate suite. |
| `class_recovery_source_node_tests` | One focused check on resolution of content-qualified provenance. |
| `class_recovery_loader_identity_tests` | Seven tests with the PE loader for image identity and source mapping. |
| Runtime and core tests outside that count | Project source, native decoding, machine data, graph pages, body packs, catalog fencing, process pressure, crash recovery, sealed RPC results, cross-generation reads and cold CALLIND after reopen. |

The independent fixture oracle has 73 mandatory catalog identities. S1 covers 16 static-flow and memory cases, S2 covers 11 virtual-dispatch mechanisms, S3 covers 14 adversarial cases, M covers 22 mutations and L covers ten scale obligations. Each row has a nonempty ID, summary, family and known dimension bits. Enforce uniqueness, family counts, machine prerequisites and family-specific mutation/scale checks. A plan identity can have several fixture files or epochs.

```mermaid
flowchart TD
  O["Independent fixture manifest"] --> M{"Raw machine anchors present?"}
  G["Build isolated graphs"] --> M
  M -->|"no"| X["Fail the fixture before recovery"]
  M -->|"yes"| B["Build semantic generation"]
  B --> F["Assert fields and routes"]
  B --> N["Reject forbidden relations"]
  B --> U["Require scoped unknowns"]
  F --> R["Render both views"]
  N --> R
  U --> R
  R --> V["Compare Markdown and parse diagrams"]
```

1. Construct raw inputs before examining any recovered output. Anchor a machine operation by function, instruction address and P-code ordinal. Check expected opcode, access kind, width, space, target or call kind when specified. Assert the raw validation result before building a model. Sketches of reconstructed C/C++ are explanatory, never input.
2. Resolve expected fields by operation occurrence and compare byte offset, physical width, logical bits, direction and strength. Resolve relation endpoints, compare kind, direction, optional exact bit intervals and requested transformation. A reversed endpoint order is accepted only for explicitly symmetric expectations.
3. The typed oracle's MUST requires a matching row. Its MAY requires a matching row or an explicit frontier touching an endpoint. MUST NOT rejects a matching kind and endpoints under supplied range filters regardless of claimed strength. Check required frontier reasons and optional function anchor independently. Do not parse the prose bullet headings to infer polarity. Some negative examples are themselves written as negative sentences.
4. Rebuild after replacing/removing a body, widening/closing an overlay, changing a relocation, invalidating one call, swapping argument roles or exhausting one budget. Compare a clean build with an independently ordered replay. Prove that old supports disappear and unaffected proofs survive. Keep a handle to the old model and verify it remains unchanged.
5. Run the same queries against warm, cold, evicted, paged and reloaded representations. Concatenate every page, detect duplicate or missing rows, release early, race a stale revision, repeat a consumed cursor and try another service's cursor. Inject cancellation, truncated payloads, digest mismatches, short writes and invalid cross-table handles. The previous published product must remain usable.

### 16.6 Report generation and verification

The baseline roots contain **497 diagram-bearing reports** plus two README indexes and one performance artifact. Standalone DFG has 83 diagram-bearing cases (8 ABI, 5 bitfields, 6 control flow, 46 interprocedural, 14 memory and 4 SIMD). The small analyzer adds four pairs. The PSM adds 203 pairs of raw DFG and semantic reports. Across the PSM baselines 82 are complete and 121 partial. All 3,741 Mermaid fences in the 497 reports passed the repository's parser during this documentation audit.

- Global DFG renders the call graph, analysis boundary, ABI assumptions, inventory and query observations, then per-function source sketch, raw P-code, CFG, canonical operation/value graph, input requirements, memory and call facts. Separate traversal diagrams highlight the selected origin, direction, guard, call scope, mapped intervals, witnesses and stop reasons. Preserve local IDs and qualify diagram IDs by function. Escape labels, distinguish literal addresses from dereferences and enforce each fixture's configured diagram-size limit.
- The companion semantic report shows the program and source manifests, aggregate counts, provenance, profiles, dispatch/image evidence as applicable, physical observations, exact groups, semantic domains, projected fields, shapes, origins, current memory, uses, contexts, guard atoms, relation graph, ports, independent expectations and frontiers. Some large reports sample detail. For N rows and K allowed samples, take all if K ≥ N, none for zero, index floor(N/2) for one, otherwise index floor(i × (N−1)/(K−1)) for i from 0 to K−1. Manifest totals remain unsampled.
- Write generated Markdown under the build tree's `test-reports/global_dfg`, `test-reports/simple_class_recovery` or `test-reports/class_recovery`. Compare against the corresponding source `reports` directory. The shared helper writes generated output first. VERIFY compares the full text after BOM/CR normalization and any declared normalizer, reporting the first differing line. **A missing baseline can be created even in VERIFY mode.** Check the working tree for unintended additions. REWRITE deliberately updates baselines. The sibling-set helper, when called, reports obsolete Markdown in verify mode and removes obsolete direct Markdown siblings in rewrite mode.
- Parse each Mermaid block in a DOM initialized before importing Mermaid. The pinned validator uses jsdom 26.1.0 and Mermaid 11.12.2 with strict security. The CTest validator is conditional on Node and installed test dependencies. Its success checks syntax independently of golden text equality.

Example commands for a configured Windows C++23 build, run from the repository root. Adjust the build directory and configuration together. Use `RECODE_ENABLE_STRESS_TESTS=ON` for the opt-in stress filter. VERIFY is the default. The documentation audit used static source and report checks, without executing these native builds.

```sh
npm ci --prefix services/class-recovery/tests/mermaid_validation
cmake -S . -B build -DBUILD_TESTING=ON -DRECODE_TEST_SNAPSHOT_MODE=VERIFY -DRECODE_ENABLE_STRESS_TESTS=OFF
cmake --build build --config RelWithDebInfo --target global_dfg_tests class_recovery_tests class_recovery_query_index_spill_tests class_recovery_source_node_tests class_recovery_loader_identity_tests
ctest --test-dir build -C RelWithDebInfo -R "^(global_dfg_tests|class_recovery_.*)$" --output-on-failure
```

**Scale gates.** The standalone performance artifact records 500,000 operations and 1,000,001 graph nodes. The cold query visited one state, followed by 1,000 cache hits. The recorded wall times and process bytes describe one Windows build. They are unsuitable golden values for another runtime. PSM scale examples include a million repeated field observations with distinct operation provenance, 100,000 call sites at one handler, 10,000 functions with 500,000 operations, 2,000 recursive members before/after seed removal, 5,000 three-candidate sites with residuals and a 200,000-function inventory. Measure peak private growth, graph residency, leases, disk bytes, expanded states and answer size separately. None of these synthetic shapes certifies all interacting limits on an arbitrary executable.

## 17. Language-neutral service and record dictionary

Use this appendix as a checklist when defining interfaces. It transcribes the public value fields, enumerators, selected storage rows and service operations into compact notation. Read the algorithm sections before assigning meanings to labels. The order here follows declaration order. Persistence uses the separate encodings in sections 3 and 12.

- `field:type=value` denotes a nonempty initializer or explicit default. Unspecified numeric and Boolean value initializers are zero and false, optionals are absent and collections are empty. Required fields still need valid values before a call. Enum alternatives are in declaration order unless a numeric assignment overrides the ordinal. `max(u32)` commonly encodes absence. Handle 0 is often valid in a semantic table.
- `uN` and `iN` are unsigned and signed N-bit integers. `size` is a checked host count. Strings used for encoded snapshots and byte spans are binary-safe. `opt` permits absence, `list` preserves order, `span` borrows a sequence, `ref` holds shared lifetime, `map` and `set` are logical lookup collections. Specify deterministic ordering separately when enumerating unordered storage. A function field denotes a callback. `Result<T>` is success with T or a typed diagnostic. `Fact` denotes the type argument in a fact page.
- `AddressSpaceId` names a space. `Address` is (space, u64 offset). `FunctionKey` is (entity, entry). `FunctionSnapshot` and `Instruction` use the machine inputs in section 1 and serialized fields in section 3. `GlobalDfgId` is u64 and `GlobalDfgCallSiteId` is a string. `GlobalDfgMemoryAccessRefLess` orders the complete access key. A `GlobalDfgLocalGraphLease` is a scoped graph and release token.
- `SemanticSharedProfile<T>` holds an optional shared immutable profile. `SemanticRowTable<T>` and other `Table` names denote indexed sequences with checked spans and possible external backing. `SemanticProgramDataTextSpan` holds u64 byte offset, u32 size and u32 presence in the owning text arena. Presence distinguishes empty from absent. Region, relocation and module tables contain the respective identity rows. Implementation-specific iterators, view wrappers, constructors, hashers and allocator layouts are intentionally outside this notation.
- The two service interfaces are `IGlobalDataFlowService` and `IClassRecoveryService`. The body store, data provider, streaming output and snapshot store are adapter interfaces. An immutable graph returned from a method can be backed by a lease or equivalent lifetime mechanism in the target language. A port must preserve isolation and accounting.

### Machine vocabulary

```text
AbiValueClass = integer_or_pointer | floating_point | vector
AbiRegisterSlot { ordinal:u32, value_class:AbiValueClass=AbiValueClass::integer_or_pointer,
    storage:StorageLocation }
AbiCallingConventionProfile { id:string, compiler_spec_id:string,
    argument_register_slots:list<AbiRegisterSlot>, return_register_slots:list<AbiRegisterSlot>,
    callee_preserved_registers:list<StorageLocation>, shadow_space_bytes:u32,
    first_stack_argument_offset_from_entry_sp:u32, stack_argument_alignment:u32,
    variadic_float_register_mirror:bool }

PcodeOp { opcode:PcodeOpcode=PcodeOpcode::unknown, output:opt<StorageLocation>, inputs:list<StorageLocation>,
    memory_space:opt<AddressSpaceId>, volatile_access:bool, atomic_access:bool, sequence_index:size,
    source_operand:opt<size> }
PcodeSequence { instruction:Address, operations:list<PcodeOp> }

StorageLocation { space:AddressSpaceId, offset:u64, size:u32 }

PcodeOpcode = unknown = 0 | copy = 1 | load = 2 | store = 3 | branch = 4 | cbranch = 5 | branch_ind = 6 | call
    = 7 | call_ind = 8 | call_other = 9 | return_op = 10 | int_equal = 11 | int_not_equal = 12 | int_sless =
    13 | int_sless_equal = 14 | int_less = 15 | int_less_equal = 16 | int_zext = 17 | int_sext = 18 | int_add
    = 19 | int_sub = 20 | int_carry = 21 | int_scarry = 22 | int_sborrow = 23 | int_two_comp = 24 | int_negate
    = 25 | int_xor = 26 | int_and = 27 | int_or = 28 | int_left = 29 | int_right = 30 | int_sright = 31 |
    int_mult = 32 | int_div = 33 | int_sdiv = 34 | int_rem = 35 | int_srem = 36 | bool_negate = 37 | bool_xor
    = 38 | bool_and = 39 | bool_or = 40 | float_equal = 41 | float_not_equal = 42 | float_less = 43 |
    float_less_equal = 44 | float_nan = 46 | float_add = 47 | float_div = 48 | float_mult = 49 | float_sub =
    50 | float_neg = 51 | float_abs = 52 | float_sqrt = 53 | float_int_to_float = 54 | float_float_to_float =
    55 | float_trunc = 56 | float_ceil = 57 | float_floor = 58 | float_round = 59 | multiequal = 60 | indirect
    = 61 | piece = 62 | subpiece = 63 | cast = 64 | ptradd = 65 | ptrsub = 66 | segment_op = 67 | cpool_ref =
    68 | new_op = 69 | insert = 70 | zpull = 71 | popcount = 72 | lzcount = 73 | spull = 74

```

### Global DFG interface and records

```text
IGlobalDfgFunctionBodyStore
  write_function_body_record(string locator, string encoded_record, bool aggregate_telemetry = false) ->
    Result<void>
  write_function_body_record(string locator, string encoded_record, string stable_function_key, u64
    body_revision, bool aggregate_telemetry = false) -> Result<void>
  write_function_body_record(string locator, string encoded_record, string stable_function_key, u64
    graph_revision, u64 source_body_revision, bool aggregate_telemetry = false) -> Result<void>
  read_function_body_record(string locator, bool aggregate_telemetry = false) -> Result<string>
  erase_function_body_record(string locator) -> Result<void>

IGlobalDfgMachineDataProvider
  snapshot_version() -> u64
  get_machine_data_manifest(opt<u64> expected_snapshot_version = default) ->
    Result<GlobalDfgMachineDataManifest>
  read_machine_data(Address start, u32 size, GlobalDfgMachineDataReadPolicy policy = default) ->
    Result<GlobalDfgMachineDataReadResult>

IGlobalDataFlowService
  build_function(GlobalDfgFunctionInput input) -> Result<ref<GlobalDfgLocalGraph>>
  restore_function_at_revision(GlobalDfgFunctionInput input, u64 expected_graph_revision, u64
    source_body_revision) -> Result<ref<GlobalDfgLocalGraph>>
  build_functions(span<GlobalDfgFunctionInput> inputs) -> Result<list<ref<GlobalDfgLocalGraph>>>
  remove_function(FunctionKey function) -> Result<void>
  save_portable_snapshot() -> Result<string>
  load_portable_snapshot(string encoded_snapshot) -> Result<void>
  get_local_graph(FunctionKey function, opt<u64> expected_graph_version = default) ->
    Result<ref<GlobalDfgLocalGraph>>
  lease_local_graph(FunctionKey function, opt<u64> expected_graph_version = default, GlobalDfgGraphLeasePolicy
    policy = default) -> Result<GlobalDfgLocalGraphLease>
  get_function_inventory_snapshot() -> GlobalDfgFunctionInventorySnapshot
  get_function_inventory_page(GlobalDfgFunctionInventoryPageRequest request = default) ->
    Result<GlobalDfgFunctionInventoryPage>
  replace_machine_data(list<GlobalDfgMachineDataRegion> regions, list<GlobalDfgMachineDataRelocation>
    relocations = default) -> Result<u64>
  get_machine_data_manifest(opt<u64> expected_snapshot_version = default) ->
    Result<GlobalDfgMachineDataManifest>
  read_machine_data(Address start, u32 size, GlobalDfgMachineDataReadPolicy policy = default) ->
    Result<GlobalDfgMachineDataReadResult>
  replace_machine_data_provider(ref<IGlobalDfgMachineDataProvider> provider) -> Result<u64>
  update_call_targets(string call_site, list<FunctionKey> candidates, bool residual_unknown_target, opt<u64>
    source_change_sequence = default) -> Result<u64>
  replace_analysis_call_targets(string producer_id, list<GlobalDfgAnalysisCallTargetFact> facts) ->
    Result<u64>
  update_call_targets_at(FunctionKey caller, Address call_instruction, list<Address> candidate_entries, bool
    residual_unknown_target, opt<u64> source_change_sequence = default) -> Result<u64>
  get_call_targets(string call_site, GlobalDfgQueryPolicy policy = default) ->
    Result<GlobalDfgCallTargetSnapshot>
  get_call_site_snapshot(string call_site, GlobalDfgQueryPolicy policy = default) ->
    Result<GlobalDfgCallSiteSnapshot>
  resolve_value_at(FunctionKey function, GlobalDfgProgramPoint point, GlobalDfgLocation location,
    GlobalDfgQueryPolicy policy = default) -> Result<GlobalDfgResolutionResult>
  resolve_call_input(string call_site, GlobalDfgLocation callee_location, GlobalDfgQueryPolicy policy =
    default) -> Result<GlobalDfgResolutionResult>
  resolve_call_output(string call_site, GlobalDfgLocation caller_location, GlobalDfgQueryPolicy policy =
    default) -> Result<GlobalDfgResolutionResult>
  local_may_read_input(FunctionKey function, StorageLocation storage, opt<u64> expected_graph_version =
    default) -> Result<GlobalDfgInputSummaryResult>
  effective_may_read_input(FunctionKey function, StorageLocation storage, GlobalDfgQueryPolicy policy =
    default) -> Result<GlobalDfgInputSummaryResult>
  get_local_guard(FunctionKey function, GlobalDfgId operation, opt<u64> expected_graph_version = default) ->
    Result<GlobalDfgGuardResult>
  backward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = default) -> GlobalDfgSliceResult
  backward_slice_many(span<GlobalDfgSliceOrigin> origins, GlobalDfgQueryPolicy policy = default) ->
    GlobalDfgSliceResult
  forward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = default) -> GlobalDfgSliceResult
  forward_slice_many(span<GlobalDfgSliceOrigin> origins, GlobalDfgQueryPolicy policy = default) ->
    GlobalDfgSliceResult
  slice_page(GlobalDfgSlicePageRequest request) -> Result<GlobalDfgSlicePage>
  release_slice_cursor(GlobalDfgSliceCursor cursor) -> Result<void>
  backward_value_flow(GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = default) ->
    GlobalDfgValueFlowResult
  forward_value_flow(GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = default) ->
    GlobalDfgValueFlowResult
  value_flow_page(GlobalDfgValueFlowPageRequest request) -> Result<GlobalDfgValueFlowPage>
  release_value_flow_cursor(GlobalDfgValueFlowCursor cursor) -> Result<void>
  find_contexts_of_access(FunctionKey function, GlobalDfgId memory_access, GlobalDfgContextSearchPolicy policy
    = default) -> Result<GlobalDfgContextSearchResult>
  analyze_discriminator(GlobalDfgObjectFamilyCandidate candidate, GlobalDfgQueryPolicy policy = default) ->
    GlobalDfgDiscriminatorEvidenceResult
```

```text
GlobalDfgRegisterWriteMode = preserve_unwritten_bits | zero_extend_high_bits
GlobalDfgRegisterWriteRule { written_storage:StorageLocation, full_storage:StorageLocation,
    mode:GlobalDfgRegisterWriteMode=preserve_unwritten_bits }
GlobalDfgMachineEffectProfile { id:string, return_address_size:opt<u32>, stack_pointer:opt<StorageLocation>,
    preserved_storage:list<StorageLocation>, volatile_storage:list<StorageLocation>,
    register_write_rules:list<GlobalDfgRegisterWriteRule>, convention_is_established:bool }
GlobalDfgEdgePredicate = unconditional | branch_taken | branch_not_taken | switch_case | switch_default |
    unknown
GlobalDfgControlTransferKind = normal | exceptional | non_returning
GlobalDfgPredicateOperator = equal | not_equal | signed_less | signed_less_equal | signed_greater |
    signed_greater_equal | unsigned_less | unsigned_less_equal | unsigned_greater | unsigned_greater_equal |
    nonzero | zero
GlobalDfgTypedPredicate { branch_condition_value:GlobalDfgId, comparison_operation:opt<GlobalDfgId>,
    left_value:GlobalDfgId, right_value:opt<GlobalDfgId>, predicate:GlobalDfgPredicateOperator=nonzero,
    left_width_bits:u32, right_width_bits:u32 }
GlobalDfgControlSuccessor { source_instruction:Address, target_instruction:opt<Address>,
    predicate:GlobalDfgEdgePredicate=unknown, case_value:opt<u64>, guard_expression:string="unknown",
    transfer_kind:GlobalDfgControlTransferKind=normal }
GlobalDfgSourceBodyRange { start:Address, size_bytes:u64, instruction_count:u64, content_id:string }
GlobalDfgSourceBodyManifest { manifest_id:string, complete_content_id:opt<string>, instruction_count:u64,
    exact_instruction_count:u64, observed_byte_count:u64, exact_byte_coverage_complete:bool,
    exact_ranges:list<GlobalDfgSourceBodyRange> }
GlobalDfgFunctionInput { function:FunctionSnapshot, instructions:list<Instruction>,
    explicit_successors:list<GlobalDfgControlSuccessor>, body_revision:u64=1,
    cfg_successors_complete:bool=true, effect_profile:opt<GlobalDfgMachineEffectProfile>,
    calling_convention_profile:opt<AbiCallingConventionProfile>, memory_big_endian:opt<bool>,
    source_body_manifest:opt<GlobalDfgSourceBodyManifest> }
GlobalDfgServiceOptions { default_calling_convention_profile:opt<AbiCallingConventionProfile>,
    function_body_store:ref<IGlobalDfgFunctionBodyStore>,
    machine_data_provider:ref<IGlobalDfgMachineDataProvider>, maximum_active_graph_leases:size=128,
    maximum_external_graph_pin_handles:size=65536, maximum_external_graph_pin_bytes:size=2 * 1024 * 1024 *
    1024, maximum_compatibility_snapshot_graphs:size=256, maximum_compatibility_snapshot_body_bytes:size=128 *
    1024 * 1024, maximum_value_flow_cursor_sessions:size=16, maximum_value_flow_cursor_bytes:size=32 * 1024 *
    1024, maximum_slice_cursor_sessions:size=16, maximum_slice_cursor_bytes:size=32 * 1024 * 1024,
    cursor_idle_timeout:chrono::milliseconds=chrono::milliseconds{chrono::minutes{5}},
    maximum_resident_graph_body_bytes:size=512 * 1024 * 1024,
    maximum_recursive_return_component_peer_body_bytes:size=128 * 1024 * 1024,
    maximum_recursive_memory_component_peer_body_bytes:size=128 * 1024 * 1024 }
GlobalDfgValueKind = constant | operation_output | local_entry | phi | call_effect | register_composition |
    memory_result | unknown
GlobalDfgEdgeKind = value_def_use | phi_incoming | address_dependence | memory_content | control_dependence |
    call_argument_binding | call_effect | return_continuation | may_alias | must_alias | unknown_external |
    global_memory_content
GlobalDfgProofState = proven_no | may | must | unknown
GlobalDfgGuardPrecision = exact_under_cfg | conservative | unknown
GlobalDfgCallKind = direct | indirect | tail | unknown
GlobalDfgPointPosition = before | after
GlobalDfgExitPolicy = all_reachable_paths_including_divergence
GlobalDfgReturnResolutionMode = iterative_relay_summaries | recursive_reference
GlobalDfgGlobalMemoryLocation { memory_space:string, start_address:u64, size_bytes:u64 }
GlobalDfgNodeRef { function:FunctionKey, graph_version:u64, id:GlobalDfgId, is_operation:bool,
    global_memory_location:opt<GlobalDfgGlobalMemoryLocation> }
GlobalDfgUseRef { consumer:GlobalDfgId, input_ordinal:u32, consumer_is_value:bool }
GlobalDfgRegisterComposition { written_storage:StorageLocation,
    mode:GlobalDfgRegisterWriteMode=preserve_unwritten_bits }
GlobalDfgValue { id:GlobalDfgId, kind:GlobalDfgValueKind=unknown, storage:opt<StorageLocation>,
    defining_operation:opt<GlobalDfgId>, constant_value:opt<u64>, inputs:list<GlobalDfgId>,
    register_composition:opt<GlobalDfgRegisterComposition>, phi_incoming_edges:list<GlobalDfgId>,
    call_site:opt<GlobalDfgCallSiteId>, uses:list<GlobalDfgUseRef>, persistent:bool=true }
GlobalDfgOperation { id:GlobalDfgId, low_pcode:PcodeOp, instruction_address:Address, pcode_ordinal:u32,
    parent_block:GlobalDfgId, inputs:list<GlobalDfgId>, output:opt<GlobalDfgId>,
    memory_access:opt<GlobalDfgId>, synthetic:bool }
GlobalDfgBlock { id:GlobalDfgId, instructions:list<Address>, operations:list<GlobalDfgId>,
    predecessors:list<GlobalDfgId>, successors:list<GlobalDfgId>, is_loop_header:bool }
GlobalDfgControlDependency { controller_block:GlobalDfgId, controlling_edge:GlobalDfgId,
    guard_expression:string="unknown", complete:bool }
GlobalDfgCfgEdge { id:GlobalDfgId, source:GlobalDfgId, outgoing_ordinal:u32, destination:opt<GlobalDfgId>,
    external_target:opt<Address>, incoming_ordinal:opt<u32>, predicate:GlobalDfgEdgePredicate=unknown,
    transfer_kind:GlobalDfgControlTransferKind=normal, case_value:opt<u64>, guard_expression:string="unknown",
    typed_predicate:opt<GlobalDfgTypedPredicate>, is_back_edge:bool }
GlobalDfgMemoryAccess { id:GlobalDfgId, operation:GlobalDfgId, memory_space:opt<AddressSpaceId>,
    address_value:opt<GlobalDfgId>, content_value:opt<GlobalDfgId>, size_bytes:u32, is_write:bool,
    volatile_access:bool, atomic_access:bool, may_reach_accesses:list<GlobalDfgId>,
    normalized_base:opt<StorageLocation>, normalized_offset:opt<i64>, has_unknown_effect:bool }
GlobalDfgMemoryComponent { source_value:GlobalDfgNodeRef, destination_byte_offset:u32, source_byte_offset:u32,
    size_bytes:u32, source_store:opt<GlobalDfgNodeRef> }
GlobalDfgMemoryRegionCoordinate { region_identity:string, byte_offset:opt<i64>, size_bytes:u32,
    complete_single_target:bool, certainty:GlobalDfgProofState=unknown, activation_owner:opt<FunctionKey> }
GlobalDfgMemoryAccessRef { function:FunctionKey, graph_version:u64, access_id:GlobalDfgId }
GlobalDfgCallBoundary { id:GlobalDfgCallSiteId, operation:GlobalDfgId, block:GlobalDfgId,
    kind:GlobalDfgCallKind=unknown, target_value:opt<GlobalDfgId>, direct_target:opt<u64>,
    before_operation:GlobalDfgId, after_operation:GlobalDfgId, residual_unknown_target:bool=true,
    target_set_version:u64 }
GlobalDfgLocalInputRead { storage:StorageLocation, operation:GlobalDfgId, input_ordinal:u32 }
GlobalDfgInputSummary { storage:StorageLocation, state:GlobalDfgProofState=unknown }
GlobalDfgGuardAtom { predicate:GlobalDfgTypedPredicate, controlling_edge:GlobalDfgId }
GlobalDfgGuardAlternative { atoms:list<GlobalDfgGuardAtom>, complete:bool=true }
GlobalDfgGuardResult { expression:string="true", precision:GlobalDfgGuardPrecision=unknown, complete:bool,
    typed_alternatives:ref<list<GlobalDfgGuardAlternative>>, typed_alternatives_complete:bool,
    typed_route_coverage_complete:bool }
GlobalDfgLocalGraph { function:FunctionKey, graph_version:u64,
    schema_version:u32=global_dfg_local_graph_schema_version,
    source_body_manifest:GlobalDfgSourceBodyManifest, blocks:list<GlobalDfgBlock>,
    cfg_edges:list<GlobalDfgCfgEdge>, operations:list<GlobalDfgOperation>, values:list<GlobalDfgValue>,
    memory_accesses:list<GlobalDfgMemoryAccess>, call_boundaries:list<GlobalDfgCallBoundary>,
    local_input_reads:list<GlobalDfgLocalInputRead>, input_summaries:list<GlobalDfgInputSummary>,
    effect_profile:opt<GlobalDfgMachineEffectProfile>,
    calling_convention_profile:opt<AbiCallingConventionProfile>, memory_big_endian:opt<bool>,
    operation_guards:map<GlobalDfgId, GlobalDfgGuardResult>, operation_blocks:map<GlobalDfgId, GlobalDfgId>,
    operation_index:map<GlobalDfgId, size>, operation_ordinals:map<GlobalDfgId, size>,
    value_index:map<GlobalDfgId, size>, memory_access_index:map<GlobalDfgId, size>,
    load_operations_by_output_storage:map<string, list<GlobalDfgId>>, immediate_dominators:map<GlobalDfgId,
    GlobalDfgId>, dominance_frontiers:map<GlobalDfgId, list<GlobalDfgId>>,
    immediate_post_dominators:map<GlobalDfgId, GlobalDfgId>, control_dependencies:map<GlobalDfgId,
    list<GlobalDfgControlDependency>>, dominance_complete:bool, post_dominance_complete:bool,
    call_site_index:map<GlobalDfgCallSiteId, size>, cfg_incomplete:bool, has_unmodeled_control_flow:bool }
GlobalDfgProgramPoint { operation:GlobalDfgId, position:GlobalDfgPointPosition=before, graph_version:opt<u64>
    }
GlobalDfgStackActivationStep { caller_function:FunctionKey, caller_graph_version:u64,
    call_site:GlobalDfgCallSiteId, callee_function:FunctionKey, callee_graph_version:u64 }
GlobalDfgStackActivationBinding { owner_function:FunctionKey, current_function:FunctionKey,
    current_graph_version:u64, current_stack_pointer:StorageLocation,
    address_offset_from_entry_stack_pointer:i64, invocation_path:list<GlobalDfgStackActivationStep> }
GlobalDfgLocation { storage:StorageLocation, memory_contents:bool, memory_space:opt<AddressSpaceId>,
    memory_base:opt<StorageLocation>, memory_offset:opt<i64>,
    semantic_memory_range:opt<GlobalDfgMemoryRegionCoordinate>, memory_base_is_entry_value:bool,
    stack_activation_binding:opt<GlobalDfgStackActivationBinding> }
GlobalDfgQueryPolicy { maximum_visited_states:size=4096, maximum_call_depth:size=8,
    maximum_materialized_call_chain_depth:size=64, maximum_alias_candidates:size=128,
    maximum_pointer_dereference_depth:size=8, include_unknown_remainders:bool=true,
    expected_graph_version:opt<u64>, expected_target_snapshot_version:opt<u64>,
    expected_service_instance:opt<u64>, analysis_target_overlay:ref<GlobalDfgQueryAnalysisTargetOverlay>,
    memory_region_overlay:ref<GlobalDfgQueryAnalysisMemoryOverlay>,
    target_environment:ref<GlobalDfgQueryTargetEnvironment>,
    exit_policy:GlobalDfgExitPolicy=all_reachable_paths_including_divergence,
    return_resolution_mode:GlobalDfgReturnResolutionMode=iterative_relay_summaries,
    aggregate_call_boundary_query_telemetry:bool }
GlobalDfgGraphLeasePolicy { aggregate_telemetry:bool, release_cached_body_after_acquire:bool }
GlobalDfgSymbolicValue { kind:GlobalDfgValueKind=unknown, function:opt<FunctionKey>, graph_version:opt<u64>,
    value_id:opt<GlobalDfgId>, storage:opt<StorageLocation>, constant_value:opt<u64>, detail:string,
    memory_components:list<GlobalDfgMemoryComponent>, memory_reaches_entry:bool }
GlobalDfgInvocationGuard { call_site:GlobalDfgCallSiteId, expression:string="unknown",
    caller_memory_base:opt<StorageLocation>, caller_memory_offset:opt<i64>,
    callee_memory_base:opt<StorageLocation>, callee_memory_offset:opt<i64> }
GlobalDfgResolutionAlternative { value:GlobalDfgSymbolicValue, guard:string="true",
    certainty:GlobalDfgProofState=unknown, provenance:list<GlobalDfgNodeRef>,
    call_context_guards:list<GlobalDfgInvocationGuard> }
GlobalDfgResolutionResult { alternatives:list<GlobalDfgResolutionAlternative>, has_unresolved_remainder:bool,
    visited_states:size, summary_cache_hits:size, incomplete_reason:string, graph_version:u64,
    target_snapshot_version:u64 }
GlobalDfgSliceOrigin { function:FunctionKey, node:GlobalDfgId, is_operation:bool, graph_version:opt<u64>,
    global_memory_location:opt<GlobalDfgGlobalMemoryLocation> }
GlobalDfgSliceCallContext { id:u32, parent_id:u32, call_site:GlobalDfgCallSiteId, callee:FunctionKey,
    depth:u32 }
GlobalDfgSliceEdge { dependency:GlobalDfgNodeRef, dependent:GlobalDfgNodeRef,
    kind:GlobalDfgEdgeKind=unknown_external, guard:string="true", certainty:GlobalDfgProofState=unknown,
    call_chain:list<GlobalDfgCallSiteId>, global_memory_location:opt<GlobalDfgLocation>, call_context_id:u32,
    call_chain_truncated:bool }
GlobalDfgBitRange { begin_bit:u32, end_bit:u32 }
GlobalDfgTraversalFrontier { node:opt<GlobalDfgNodeRef>, ranges:list<GlobalDfgBitRange>, reason:string,
    guard:string="unknown", call_chain:list<GlobalDfgCallSiteId>, certainty:GlobalDfgProofState=unknown,
    call_context_id:u32, call_chain_truncated:bool }
GlobalDfgSliceResult { nodes:list<GlobalDfgNodeRef>, edges:list<GlobalDfgSliceEdge>,
    alternatives:list<GlobalDfgResolutionAlternative>, frontiers:list<GlobalDfgTraversalFrontier>,
    frontiers_truncated:bool, incomplete:bool, incomplete_reason:string, visited_states:size,
    summary_cache_hits:size, target_snapshot_version:u64, call_contexts:list<GlobalDfgSliceCallContext> }
GlobalDfgSliceCursor { service_instance:u64, session_identity:u64, target_snapshot_version:u64, forward:bool,
    page_sequence:u64 }
GlobalDfgSlicePageRequest { origin:opt<GlobalDfgSliceOrigin>, cursor:opt<GlobalDfgSliceCursor>,
    policy:GlobalDfgQueryPolicy, work_items:u32=128, forward:bool=true }
GlobalDfgSlicePage { result:GlobalDfgSliceResult, next_cursor:opt<GlobalDfgSliceCursor>, has_more:bool,
    work_items_processed:size, continuation_unavailable_reason:string }
GlobalDfgValueFlowSemantics = exact_identity | extraction_or_composition | inversion | sign_replication |
    constant_fill | computed_dependency | unresolved_dependency
GlobalDfgValueFlowPrecision = exact_mapping | conservative_support | unresolved
GlobalDfgValueFlowRole = payload | address | selector | control | unknown
GlobalDfgValueFlowOrigin { function:FunctionKey, value:GlobalDfgId, graph_version:opt<u64>,
    ranges:list<GlobalDfgBitRange> }
GlobalDfgValueFlowTransition { source:opt<GlobalDfgNodeRef>, destination:GlobalDfgNodeRef,
    source_ranges:list<GlobalDfgBitRange>, destination_ranges:list<GlobalDfgBitRange>,
    semantics:GlobalDfgValueFlowSemantics=unresolved_dependency,
    precision:GlobalDfgValueFlowPrecision=unresolved, constant_bit_value:opt<bool>,
    role:GlobalDfgValueFlowRole=unknown, operation:PcodeOpcode=PcodeOpcode::unknown, input_ordinal:opt<u32>,
    guard:string="true", certainty:GlobalDfgProofState=unknown, call_chain:list<GlobalDfgCallSiteId>,
    witnesses:list<GlobalDfgNodeRef>, detail:string }
GlobalDfgValueFlowPolicy { query:GlobalDfgQueryPolicy, include_address_dependencies:bool,
    include_selector_dependencies:bool, include_control_dependencies:bool }
GlobalDfgValueFlowResult { nodes:list<GlobalDfgNodeRef>, transitions:list<GlobalDfgValueFlowTransition>,
    frontiers:list<GlobalDfgTraversalFrontier>, frontiers_truncated:bool, incomplete:bool,
    incomplete_reason:string, visited_states:size, target_snapshot_version:u64 }
GlobalDfgValueFlowCursor { service_instance:u64, session_identity:u64, target_snapshot_version:u64,
    forward:bool, next_node_index:u64, next_transition_index:u64, next_frontier_index:u64, page_sequence:u64 }
GlobalDfgValueFlowPageRequest { origin:opt<GlobalDfgValueFlowOrigin>, cursor:opt<GlobalDfgValueFlowCursor>,
    query_preparation_incomplete_reason:opt<string>, policy:GlobalDfgValueFlowPolicy, limit:u32=128,
    work_items:u32=128, forward:bool=true }
GlobalDfgValueFlowPage { nodes:list<GlobalDfgNodeRef>, transitions:list<GlobalDfgValueFlowTransition>,
    frontiers:list<GlobalDfgTraversalFrontier>, frontiers_truncated:bool,
    next_cursor:opt<GlobalDfgValueFlowCursor>, total_node_count:u64, total_transition_count:u64,
    total_frontier_count:u64, incomplete:bool, incomplete_reason:string,
    continuation_unavailable_reason:string, visited_states:size, target_snapshot_version:u64, has_more:bool,
    work_items_processed:size }
GlobalDfgContextSearchPolicy { query:GlobalDfgQueryPolicy, maximum_contexts:size=256,
    root_call_site:opt<GlobalDfgCallSiteId> }
GlobalDfgContextCompatibility = compatible | incompatible | unknown
GlobalDfgContextualAccess { function:FunctionKey, memory_access:GlobalDfgId,
    call_chain:list<GlobalDfgCallSiteId>, caller_guard:string="true", local_guard:GlobalDfgGuardResult,
    compatibility:GlobalDfgContextCompatibility=unknown, object_binding_proven:bool, unresolved_context:bool,
    graph_version:u64, target_snapshot_version:u64 }
GlobalDfgContextSearchResult { contexts:list<GlobalDfgContextualAccess>, filtered_incompatible_contexts:size,
    cycle_edges_widened:size, incomplete:bool, incomplete_reason:string, visited_states:size,
    target_snapshot_version:u64 }
GlobalDfgObjectFamilyCandidate { function:FunctionKey, base_storage:StorageLocation, first_field_offset:i64,
    end_field_offset:i64, graph_version:opt<u64> }
GlobalDfgDiscriminatorEvidenceKind = guarded_load_comparison | exact_reaching_store
GlobalDfgDiscriminatorEvidence { function:FunctionKey, field_access:GlobalDfgId,
    discriminator_access:opt<GlobalDfgId>, discriminator_function:opt<FunctionKey>,
    discriminator_value:opt<u64>, discriminator_offset:opt<i64>, guard:string="unknown",
    same_object_proven:bool, contextual:bool, kind:GlobalDfgDiscriminatorEvidenceKind=guarded_load_comparison,
    state_certainty:GlobalDfgProofState=unknown, state_alternative_certainty:GlobalDfgProofState=unknown,
    state_guard:string="unknown", state_call_context_guards:list<GlobalDfgInvocationGuard>,
    state_alternatives_complete:bool, provenance:list<GlobalDfgNodeRef>,
    context_call_chain:list<GlobalDfgCallSiteId> }
GlobalDfgSharedLayoutObservation { function:FunctionKey, base_storage:StorageLocation,
    common_field_offsets:list<i64>, discriminator_values:list<u64>, provenance:list<GlobalDfgNodeRef>,
    proves_inheritance:bool }
GlobalDfgDiscriminatorEvidenceResult { evidence:list<GlobalDfgDiscriminatorEvidence>,
    shared_layout_observations:list<GlobalDfgSharedLayoutObservation>, incomplete:bool,
    incomplete_reason:string, graph_version:u64, target_snapshot_version:u64 }
GlobalDfgInputSummaryResult { state:GlobalDfgProofState=unknown, graph_version:u64,
    target_snapshot_version:u64, visited_states:size, incomplete_reason:string,
    exit_policy:GlobalDfgExitPolicy=all_reachable_paths_including_divergence }
GlobalDfgPortableCallTargetSet { caller:FunctionKey, call_instruction:Address, pcode_ordinal:u32,
    candidates:list<FunctionKey>, candidate_entries:list<Address>, residual_unknown:bool=true,
    source_change_sequence:opt<u64> }
GlobalDfgCallTargetSnapshot { functions:list<FunctionKey>, entries:list<Address>, explicit_overlay:bool,
    residual_unknown:bool=true, version:u64, source_change_sequence:opt<u64> }
GlobalDfgAnalysisCallTargetFact { call_site:string, candidates:list<FunctionKey>,
    candidate_entries:list<Address>, residual_unknown:bool=true }
GlobalDfgQueryAnalysisTargetOverlay { session_identity:string, source_target_snapshot_version:u64, epoch:u64,
    facts_by_call_site:map<string, GlobalDfgAnalysisCallTargetFact, less<>>,
    call_sites_by_candidate_entry:map<Address, list<GlobalDfgCallSiteId>> }
GlobalDfgQueryAnalysisMemoryOverlay { session_identity:string, source_target_snapshot_version:u64, epoch:u64,
    ranges_by_access:map<GlobalDfgMemoryAccessRef, GlobalDfgMemoryRegionCoordinate,
    GlobalDfgMemoryAccessRefLess>, stack_frame_binding_count:u64, stack_frame_binding_omitted_count:u64,
    no_write_call_targets:list<Address> }
GlobalDfgQueryTargetEnvironment { session_identity:string, service_instance:u64, target_snapshot_version:u64,
    machine_data_snapshot_version:u64, analysis_target_overlay:ref<GlobalDfgQueryAnalysisTargetOverlay>,
    memory_region_overlay:ref<GlobalDfgQueryAnalysisMemoryOverlay> }
GlobalDfgCallSiteSnapshot { call_site:GlobalDfgCallSiteId, caller:FunctionKey, caller_graph_version:u64,
    boundary:GlobalDfgCallBoundary, targets:GlobalDfgCallTargetSnapshot, target_snapshot_version:u64 }
GlobalDfgFunctionInventorySnapshot { functions:list<ref<GlobalDfgLocalGraph>>, target_snapshot_version:u64,
    machine_data_snapshot_version:u64, service_instance:u64, complete:bool=true, incomplete_reason:string }
GlobalDfgFunctionInventoryCursor { initialized:bool, service_instance:u64, after_function_key:string,
    target_snapshot_version:u64, machine_data_snapshot_version:u64 }
GlobalDfgFunctionInventoryEntry { function:FunctionKey, graph_version:u64, operation_count:u64,
    value_count:u64, memory_access_count:u64, call_boundary_count:u64, continuation_key:string }
GlobalDfgFunctionInventoryPage { functions:list<GlobalDfgFunctionInventoryEntry>, total_function_count:u64,
    target_snapshot_version:u64, machine_data_snapshot_version:u64, service_instance:u64,
    next_cursor:opt<GlobalDfgFunctionInventoryCursor> }
GlobalDfgFunctionInventoryPageRequest { cursor:GlobalDfgFunctionInventoryCursor, limit:u32=256 }
GlobalDfgRelocationKind = absolute | relative_to_place | image_relative | unknown
GlobalDfgMachineDataRegion { start:Address, bytes:list<u8>, read_only:bool, executable:bool,
    memory_big_endian:opt<bool>, readable:bool=true }
GlobalDfgMachineDataRelocation { place:Address, width_bytes:u8, target:opt<Address>, addend:i64,
    kind:GlobalDfgRelocationKind=unknown }
GlobalDfgMachineDataRegionIdentity { start:Address, size_bytes:u64, content_id:string,
    relocation_normalized_content_id:string, read_only:bool, executable:bool, memory_big_endian:opt<bool>,
    readable:bool=true }
GlobalDfgMachineDataManifest { snapshot_version:u64, content_id:string, mapped_byte_count:u64,
    relocation_inventory_complete:bool=true, regions:list<GlobalDfgMachineDataRegionIdentity>,
    relocations:list<GlobalDfgMachineDataRelocation> }
GlobalDfgMachineDataChunk { request_offset:u32, bytes:list<u8>, read_only:bool, executable:bool,
    memory_big_endian:opt<bool>, readable:bool=true }
GlobalDfgMachineDataReadResult { start:Address, requested_size:u32, snapshot_version:u64,
    relocation_inventory_complete:bool=true, chunks:list<GlobalDfgMachineDataChunk>,
    relocations:list<GlobalDfgMachineDataRelocation>, mapped_byte_count:u32, complete:bool }
GlobalDfgMachineDataReadPolicy { maximum_bytes:u32=4096, expected_snapshot_version:opt<u64> }
GlobalDfgPortableSnapshot { schema_version:u32=6, functions:list<GlobalDfgFunctionInput>,
    default_calling_convention_profile:opt<AbiCallingConventionProfile>,
    call_targets:list<GlobalDfgPortableCallTargetSet>, machine_data_regions:list<GlobalDfgMachineDataRegion>,
    machine_data_relocations:list<GlobalDfgMachineDataRelocation> }

```

### Image, metadata and function identities

```text
SemanticMachineDataReadResolution = unresolved | read_only_bytes | absolute_relocation |
    relative_to_place_relocation
SemanticVirtualTableMetadataSchema = unknown | itanium_type_info | msvc_complete_object_locator
SemanticVirtualTableMetadataResolution = unresolved | schema_validated
SemanticVirtualTableMetadataRead { address:Address, width_bytes:u32, mapped_byte_count:u32, read_only:bool,
    executable:bool, relocation_kind:opt<GlobalDfgRelocationKind>,
    resolution:SemanticMachineDataReadResolution=unresolved, image_content_id:opt<string> }
SemanticVirtualTableMetadataFact { call_occurrences:list<u32>, table_address_point:Address,
    metadata_slot:Address, metadata_record:opt<Address>, schema:SemanticVirtualTableMetadataSchema=unknown,
    resolution:SemanticVirtualTableMetadataResolution=unresolved, object_offset:opt<i64>,
    encoded_type_name:opt<string>, hierarchy_attributes:opt<u32>, base_class_count:opt<u32>,
    unresolved_reason:string, reads:list<SemanticVirtualTableMetadataRead> }

SemanticFunctionManifest { function:FunctionKey, function_anchor:string, function_anchor_material:string,
    function_content_id:string, module_identity:opt<string>, module_relative_entry:opt<u64>,
    source_body_manifest_id:string, source_body_content_id:opt<string>, source_instruction_count:u64,
    source_exact_instruction_count:u64, source_observed_byte_count:u64, source_body_bytes_complete:bool,
    operation_count:u64, value_count:u64,
    calling_convention_profile:SemanticSharedProfile<AbiCallingConventionProfile>,
    machine_effect_profile:SemanticSharedProfile<GlobalDfgMachineEffectProfile>, memory_big_endian:opt<bool> }

SemanticIdentityStability = canonical | local_fallback | absolute_fallback
SemanticMachineDataRegionIdentity { absolute_start:Address, module_identity:opt<string>,
    module_relative_start:opt<u64>, size_bytes:u64, content_id:string,
    relocation_normalized_content_id:string, read_only:bool, executable:bool, memory_big_endian:opt<bool>,
    stability:SemanticIdentityStability=absolute_fallback }
SemanticMachineDataRelocationIdentity { absolute_place:Address, place_module_identity:opt<string>,
    place_module_relative:opt<u64>, width_bytes:u8, absolute_target:opt<Address>,
    target_module_identity:opt<string>, target_module_relative:opt<u64>, addend:i64,
    kind:GlobalDfgRelocationKind=unknown }
SemanticModuleDataIdentity { module_identity:string, image_size:u64, covered_byte_count:u64, region_count:u64,
    relocation_count:u64, complete_image_coverage:bool, relocation_normalized_content_id:opt<string>,
    identity_is_module_relative:bool=true }
SemanticProgramDataAddressRow { address_space:SemanticProgramDataTextSpan, offset:u64 }
SemanticMachineDataRegionIdentityRow { absolute_start:SemanticProgramDataAddressRow,
    module_identity:SemanticProgramDataTextSpan, content_id:SemanticProgramDataTextSpan,
    relocation_normalized_content_id:SemanticProgramDataTextSpan, module_relative_start:u64, size_bytes:u64,
    flags:u8, stability:u8, reserved:u16 }
SemanticMachineDataRelocationIdentityRow { absolute_place:SemanticProgramDataAddressRow,
    absolute_target:SemanticProgramDataAddressRow, place_module_identity:SemanticProgramDataTextSpan,
    target_module_identity:SemanticProgramDataTextSpan, place_module_relative:u64, target_module_relative:u64,
    addend:i64, width_bytes:u8, kind:u8, flags:u16 }
SemanticModuleDataIdentityRow { module_identity:SemanticProgramDataTextSpan,
    relocation_normalized_content_id:SemanticProgramDataTextSpan, image_size:u64, covered_byte_count:u64,
    region_count:u64, relocation_count:u64, flags:u8, reserved:array<u8, 7> }
SemanticProgramDataManifest { manifest_version:u32, snapshot_version:u64, global_dfg_content_id:string,
    content_id:string, relocation_normalized_content_id:string, derived_image_set_content_id:opt<string>,
    mapped_byte_count:u64, relocation_inventory_complete:bool=true, regions:RegionTable,
    relocations:RelocationTable, modules:ModuleTable, all_modules_fully_covered:bool }

```

### Program Semantic Model interface and records

```text
IClassRecoveryService
  build(IGlobalDataFlowService global_dfg, string program_identity, ClassRecoveryBuildPolicy policy = default,
    SemanticProgramSourceManifest source_manifest = default) -> Result<ref<ProgramSemanticModel>>
  build_and_publish_snapshot(IGlobalDataFlowService global_dfg, string program_identity,
    ISemanticSnapshotStore snapshot_store, ClassRecoveryBuildPolicy policy = default,
    SemanticProgramSourceManifest source_manifest = default, function<Result<void>(ProgramSemanticModel)>
    before_snapshot_publication = default) -> Result<SemanticSnapshotPublication>
  resume_pending_dependencies(ProgramSemanticModel partial_model, u64 additional_work_items) ->
    Result<ref<ProgramSemanticModel>>
  find_node_views(ProgramSemanticModel model, StableGlobalDfgNodeRef node, SemanticQueryPage page = default)
    -> Result<list<SemanticNodeViews>>
  resolve_source_node(ProgramSemanticModel model, StableGlobalDfgNodeRef node, IGlobalDataFlowService
    global_dfg) -> Result<GlobalDfgNodeRef>
  get_group(ProgramSemanticModel model, u32 group_id, SemanticQueryPage page = default) ->
    Result<SemanticObjectGroupView>
  query_regular_type_graph(ProgramSemanticModel model, SemanticRegularTypeGraphQuery query) ->
    Result<SemanticRegularTypeGraph>
  get_observed_layout_shape(ProgramSemanticModel model, u32 shape_id, SemanticQueryPage page = default) ->
    Result<SemanticObservedLayoutShapeView>
  query_fields(ProgramSemanticModel model, opt<u32> group_id = nullopt, opt<u32> occurrence = nullopt,
    SemanticQueryPage page = default) -> Result<SemanticFactPage<SemanticFieldObservation>>
  query_use_observations(ProgramSemanticModel model, opt<u32> occurrence = nullopt, SemanticQueryPage page =
    default) -> Result<SemanticFactPage<SemanticUseObservation>>
  query_memory_state_facts(ProgramSemanticModel model, opt<u32> group_id = nullopt, opt<u32> occurrence =
    nullopt, SemanticQueryPage page = default) -> Result<SemanticFactPage<SemanticMemoryStateFact>>
  query_memory_alias(ProgramSemanticModel model, u32 left_field_index, u32 right_field_index) ->
    Result<SemanticMemoryAliasResult>
  create_memory_region_overlay(ProgramSemanticModel model, IGlobalDataFlowService global_dfg, string
    session_identity) -> Result<ref<GlobalDfgQueryAnalysisMemoryOverlay>>
  query_points_to_facts(ProgramSemanticModel model, opt<u32> occurrence = nullopt, SemanticQueryPage page =
    default) -> Result<SemanticFactPage<SemanticPointsToFact>>
  query_escape_facts(ProgramSemanticModel model, opt<u32> region_id = nullopt, opt<u32> occurrence = nullopt,
    SemanticQueryPage page = default) -> Result<SemanticFactPage<SemanticEscapeFact>>
  query_relations(ProgramSemanticModel model, opt<u32> occurrence = nullopt, opt<SemanticRelationKind> kind =
    nullopt, SemanticQueryPage page = default) -> Result<SemanticFactPage<SemanticRelationFact>>
  query_context_call_bindings(ProgramSemanticModel model, u32 context_id, SemanticQueryPage page = default) ->
    Result<SemanticFactPage<SemanticRelationFact>>
  explain(ProgramSemanticModel model, StableGlobalDfgNodeRef node, SemanticQueryPage page = default) ->
    Result<SemanticExplanation>
  build_tag_overlay(ProgramSemanticModel model, span<SemanticTagSeed> seeds, SemanticTagPropagationPolicy
    policy = default) -> Result<SemanticTagOverlay>
  encode_snapshot(ProgramSemanticModel model, function<bool()> is_cancelled = default) -> Result<string>
  encode_compact_snapshot(ProgramSemanticModel model, function<bool()> is_cancelled = default) ->
    Result<string>
  decode_snapshot(string encoded_snapshot, function<bool()> is_cancelled = default) ->
    Result<ref<ProgramSemanticModel>>

ISemanticSnapshotOutput
  append(string bytes) -> Result<void>
  patch(u64 offset, string bytes) -> Result<void>
  bytes_written() -> u64

ISemanticSnapshotStore
  publish_snapshot(string encoded_snapshot, function<bool()> is_cancelled = default) -> Result<string>
  publish_snapshot_stream(function<Result<void>(ISemanticSnapshotOutput)> produce, function<bool()>
    is_cancelled = default) -> Result<string>
  load_snapshot(string locator) -> Result<string>
  erase_snapshot(string locator) -> Result<void>
```

```text
SemanticNodeKind = value | operation | global_memory | implicit_entry_port
SemanticRelationKind = exact_bits | computed_dependency | same_object | may_alias | subobject | points_to |
    same_type | compatible_type | semantic_tag | call_argument | call_return | phi_alternative | memory_value
    | address_expression | semantic_quantity | external_callback_capture | external_callback_event |
    type_assignability
SemanticTransformationKind = unspecified | exact_identity | extraction | composition | inversion |
    sign_extension | zero_extension | constant_fill | mask | computed | memory_load | memory_store |
    call_argument | call_return | phi_alternative | address_calculation | unresolved
SemanticEvidenceStrength = must | may | hypothesis | unknown
StableGlobalDfgNodeRef { function_anchor:string, function_content_id:string, kind:SemanticNodeKind=value,
    local_id:GlobalDfgId, global_memory:opt<GlobalDfgGlobalMemoryLocation>, node_anchor:string }
SemanticModuleImageMapping { module_identity:string, image_content_id:string, load_base:Address,
    image_size:u64 }
SemanticSourceBodyRange { absolute_start:Address, module_identity:opt<string>, module_relative_start:opt<u64>,
    size_bytes:u64, instruction_count:u64, content_id:string,
    stability:SemanticIdentityStability=absolute_fallback }
SemanticProgramSourceManifest { target_architecture_identity:opt<string>, image_set_content_id:opt<string>,
    module_mapping_is_complete:bool, modules:list<SemanticModuleImageMapping> }
SemanticBitRange { begin_bit:u32, end_bit:u32 }
SemanticBitRangeMapping { value_bits:SemanticBitRange, memory_bits:SemanticBitRange }
SemanticMemoryValueBitMapping { source_value_bits:SemanticBitRange, memory_bits:SemanticBitRange }
SemanticOccurrence { function_index:u32, kind:SemanticNodeKind=value, local_id:GlobalDfgId,
    exact_value_group:u32=max(u32), semantic_domain:u32=max(u32), value_width_bits:u32 }
SemanticImplicitEntryPortFact { occurrence_index:u32, address_space_index:u32, storage_offset:u64,
    storage_size:u64 }
SemanticNodeIndexEntry { function_index:u32, kind:SemanticNodeKind=value, local_id:GlobalDfgId,
    occurrence_index:u32, stable_anchor:string, canonical_identity:string,
    stability:SemanticIdentityStability=local_fallback, exact_value_group:u32=max(u32),
    semantic_domain:u32=max(u32), value_width_bits:u32 }
SemanticNodeIndexRow { function_index:u32, kind:SemanticNodeKind=value,
    stability:SemanticIdentityStability=local_fallback, local_id:GlobalDfgId, occurrence_index:u32,
    stable_anchor_offset:u64, stable_anchor_size:u32, canonical_identity_offset:u64,
    canonical_identity_size:u32, exact_value_group:u32=max(u32), semantic_domain:u32=max(u32),
    value_width_bits:u32 }
SemanticCfgEdgeIdentity { function_index:u32, local_id:GlobalDfgId, stable_anchor:string,
    canonical_identity:string, stability:SemanticIdentityStability=local_fallback }
SemanticCfgEdgeIdentityRow { function_index:u32, local_id:GlobalDfgId, stable_anchor_offset:u32=},
    stable_anchor_size{, canonical_identity_offset:u32=}, canonical_identity_size{,
    stability:SemanticIdentityStability=local_fallback }
SemanticGlobalStorageIdentity { stable_anchor:string, canonical_identity:string, memory_space:string,
    module_identity:opt<string>, module_relative_start:opt<u64>, absolute_start:u64, size_bytes:u64,
    stability:SemanticIdentityStability=absolute_fallback, access_operation_occurrences:list<u32> }
SemanticGlobalStorageIdentityRow { stable_anchor_offset:u32=}, stable_anchor_size{,
    canonical_identity_offset:u32=}, canonical_identity_size{, memory_space_index:u32,
    module_identity_index:u32, access_offset:u64=}, access_count{, module_relative_start:u64=},
    absolute_start{, size_bytes:u64, has_module_identity:u8=}, has_module_relative_start{,
    stability:SemanticIdentityStability=absolute_fallback }
SemanticGlobalStorageStringRow { text_offset:u32=}, text_size{ }
StableGlobalDfgEdgeRef { function_anchor:string, function_content_id:string, edge_anchor:string,
    local_id:GlobalDfgId }
StableGlobalStorageRef { storage_anchor:string, canonical_identity:string,
    stability:SemanticIdentityStability=absolute_fallback }
SemanticExactValueGroup { id:u32, members:list<u32> }
SemanticExactValueGroupRow { id:u32, member_offset:u64, member_count:u64 }
SemanticDomainRuleKind = copy_same_width_bits | float_constant_quantity_update |
    integer_constant_quantity_update
SemanticDomainRow { id:u32, member_offset:u64, member_count:u64, rule_offset:u64, rule_count:u64 }
SemanticDomain { id:u32, members:list<u32>, propagation_rules:list<string> }
SemanticTagAssignment { tag:string, semantic_domain:u32, context_id:u32=max(u32),
    strength:SemanticEvidenceStrength=must }
SemanticTagAssignmentRow { tag_name_index:u32, semantic_domain:u32, context_id:u32=max(u32),
    strength:SemanticEvidenceStrength=must }
SemanticTagNameRow { text_offset:u32=}, text_size{ }
SemanticTagPropagationPolicy { through_exact_bits:bool=true, through_semantic_domains:bool,
    through_same_object:bool, through_same_type:bool, require_must:bool=true }
SemanticTagSeed { tag:string, occurrence:u32, context_id:u32=max(u32) }
SemanticTagBinding { tag:string, occurrence:u32, context_id:u32=max(u32),
    strength:SemanticEvidenceStrength=must, seed_occurrence:u32,
    propagation_relation:SemanticRelationKind=exact_bits }
SemanticTagOverlay { model_id:string, bindings:list<SemanticTagBinding> }
SemanticAddressIndexTerm { index_occurrence:u32, stride_bytes:i64 }
SemanticTypeKind = unknown_bits | integer | floating_point | data_pointer | code_pointer | vector_value |
    aggregate | boolean_value
SemanticTypeBoundKind = legacy_symmetric | lower_alternative | upper_requirement
SemanticPointerAccessCapability = none | read_pointee | write_pointee
SemanticTypeEvidence { subject_occurrence:u32, kind:SemanticTypeKind=unknown_bits, bit_width:u32,
    provenance_occurrence:u32, strength:SemanticEvidenceStrength=must, context_id:u32=max(u32),
    bound_kind:SemanticTypeBoundKind=legacy_symmetric,
    pointer_capability:SemanticPointerAccessCapability=none, subject_bits:SemanticBitRange,
    logical_view_anchor_occurrence:u32=max(u32), logical_view_begin_bit:u32 }
SemanticUseRole = operation_operand | memory_address | memory_write_value | memory_read_value | call_target |
    call_argument | returned_value | branch_target | branch_condition | phi_alternative | callback_context |
    callback_event
SemanticUseObservation { subject_occurrence:u32, provenance_occurrence:u32,
    role:SemanticUseRole=operation_operand, operation_input_ordinal:opt<u32>, abi_argument_ordinal:opt<u32>,
    related_occurrence:opt<u32>, relation_index:opt<u32>, subject_bits:opt<SemanticBitRange>, bit_width:u32,
    context_id:u32=max(u32), strength:SemanticEvidenceStrength=unknown }
SemanticObservedLayoutField { byte_offset:i64, access_width_bytes:u32, logical_bits:opt<SemanticBitRange>,
    bit_mappings:list<SemanticBitRangeMapping>, index_strides:list<i64>, value_kinds:list<SemanticTypeKind>,
    read_observed:bool, write_observed:bool }
SemanticObservedLayoutShape { id:u32, fields:list<SemanticObservedLayoutField>, object_groups:list<u32>,
    support_field_indexes:list<u32>, all_member_groups_complete:bool }
SemanticObservedLayoutFieldRow { byte_offset:i64, access_width_bytes:u32, bit_mapping_offset:u32,
    bit_mapping_count:u32, index_stride_offset:u32, index_stride_count:u32, value_kind_offset:u32,
    value_kind_count:u32, logical_bits_begin:u32, logical_bits_end:u32, has_logical_bits:u8, read_observed:u8,
    write_observed:u8 }
SemanticObservedLayoutShapeRow { id:u32, field_offset:u32, field_count:u32, object_group_offset:u32,
    object_group_count:u32, support_field_offset:u32, support_field_count:u32, all_member_groups_complete:u8 }
SemanticObjectOriginKind = unknown | absolute_storage | thread_local_storage | stack_frame
SemanticAbstractRegionKind = unknown_external | absolute_storage | thread_local_template | stack_frame
SemanticPointsToFact { pointer_occurrence:u32, region_id:u32, target_object_group:opt<u32>,
    context_id:u32=max(u32), support_occurrences:list<u32>, strength:SemanticEvidenceStrength=unknown,
    target_set_open:bool=true, byte_displacement:opt<i64> }
SemanticPointsToFactRow { pointer_occurrence:u32, region_id:u32, target_object_group:opt<u32>,
    context_id:u32=max(u32), support_occurrence_offset:u64, support_occurrence_count:u64,
    strength:SemanticEvidenceStrength=unknown, target_set_open:bool=true, byte_displacement:opt<i64> }
SemanticPendingDependency { source_pointer_occurrence:u32, source_region_id:u32,
    source_target_object_group:opt<u32>, source_context_id:u32=max(u32),
    source_strength:SemanticEvidenceStrength=unknown, source_target_set_open:bool=true,
    source_byte_displacement:opt<i64>, relation_index:u32, destination_occurrence:u32,
    bit_demand:opt<SemanticBitRange>, role:SemanticUseRole=operation_operand, context_id:u32=max(u32),
    memory_epoch_fact_index:opt<u32>, transfer_ordinal:opt<u64> }
SemanticEscapeSink = global_storage | thread_local_storage | function_return | unknown_call_argument |
    callback_capture
SemanticEscapeFact { region_id:u32, pointer_occurrence:u32, sink:SemanticEscapeSink=unknown_call_argument,
    boundary_occurrence:opt<u32>, context_id:u32=max(u32), strength:SemanticEvidenceStrength=unknown,
    target_set_open:bool=true, byte_displacement:opt<i64> }
SemanticAbstractRegion { id:u32, kind:SemanticAbstractRegionKind=unknown_external, stable_identity:string,
    address:opt<Address>, function_scope:opt<u32>, lifetime_epoch:u32, open_world:bool=true }
SemanticAbstractRegionRow { id:u32, stable_identity_offset:u32, stable_identity_size:u32, function_scope:u32,
    address_space_index:u32, address_offset:u64, kind:SemanticAbstractRegionKind=unknown_external,
    has_address:u8, has_function_scope:u8, open_world:u8=1, lifetime_epoch:u32 }
SemanticAbstractRegionAddressSpaceRow { text_offset:u32, text_size:u32 }
SemanticObjectOrigin { kind:SemanticObjectOriginKind=unknown, address:opt<Address>, function_scope:opt<u32>,
    strength:SemanticEvidenceStrength=unknown }
SemanticObjectGroup { id:u32, root_occurrences:list<u32>, field_indexes:list<u32>,
    related_object_groups:list<u32>, incomplete:bool, stack_activation_ambiguous:bool,
    observed_layout_shape:opt<u32>, origin:opt<SemanticObjectOrigin>, abstract_region:opt<u32>,
    lifetime_epoch:u32, memory_state_fact_indexes:list<u32> }
SemanticObjectGroupRow { id:u32, root_offset:u32, root_count:u32, field_offset:u32, field_count:u32,
    related_offset:u32, related_count:u32, memory_state_offset:u32, memory_state_count:u32,
    observed_layout_shape:u32, abstract_region:u32, origin_address_space:u32, origin_function_scope:u32,
    origin_address_offset:u64, lifetime_epoch:u32, origin_kind:SemanticObjectOriginKind=unknown,
    origin_strength:SemanticEvidenceStrength=unknown, has_observed_layout_shape:u8, incomplete:u8,
    stack_activation_ambiguous:u8, has_origin:u8, has_origin_address:u8, has_origin_function_scope:u8,
    has_abstract_region:u8 }
SemanticFieldObservation { owner_group:u32, byte_offset:i64, access_width_bytes:u32,
    logical_bits:opt<SemanticBitRange>, bit_mappings:list<SemanticBitRangeMapping>,
    array_stride_bytes:opt<i64>, address_terms:list<SemanticAddressIndexTerm>, operation_occurrence:u32,
    content_occurrence:opt<u32>, guard:string, strength:SemanticEvidenceStrength=must,
    context_id:u32=max(u32), is_write:bool, projection_source_field:opt<u32>,
    projection_call_occurrence:opt<u32>, projection_actual_occurrence:opt<u32>,
    projection_byte_displacement:opt<i64> }
SemanticFieldObservationRow { owner_group:u32, byte_offset:i64, access_width_bytes:u32, logical_begin_bit:u32,
    logical_end_bit:u32, bit_mapping_offset:u32, bit_mapping_count:u32, array_stride_bytes:i64,
    address_term_offset:u32, address_term_count:u32, operation_occurrence:u32,
    content_occurrence:u32=max(u32), guard_text_offset:u32, guard_text_size:u32,
    strength:SemanticEvidenceStrength=must, context_id:u32=max(u32), projection_source_field:u32=max(u32),
    projection_call_occurrence:u32=max(u32), projection_actual_occurrence:u32=max(u32),
    projection_byte_displacement:i64, flags:u16 }
SemanticMemoryAliasKind = no_alias | must_alias | must_overlap | may_alias | unknown
SemanticMemoryBitMapping { left_begin_bit:u64, left_end_bit:u64, right_begin_bit:u64, right_end_bit:u64 }
SemanticMemoryAliasResult { left_field_index:u32, right_field_index:u32, kind:SemanticMemoryAliasKind=unknown,
    overlap_bits:opt<SemanticMemoryBitMapping>, complete:bool, reason:string }
SemanticMemoryGuardFieldBinding { guard_alternative_index:u32, predicate_index:u32, is_left_operand:bool,
    field_observation_index:u32, object_base_root_occurrence:u32, object_argument_relation_index:opt<u32> }
SemanticMemoryInvocationRoute { call_occurrence:opt<u32>, guard:string="unknown", caller_context_id:opt<u32>,
    caller_memory_base:opt<StorageLocation>, caller_memory_offset:opt<i64>,
    callee_memory_base:opt<StorageLocation>, callee_memory_offset:opt<i64>,
    argument_relation_indexes:list<u32>, caller_guard_field_bindings:list<SemanticMemoryGuardFieldBinding>,
    binding_complete:bool }
SemanticMemoryStateSourceFragment { source_operation_occurrence:u32, value_occurrence:u32,
    context_ids:list<u32>, source_bit_mappings:list<SemanticMemoryValueBitMapping> }
SemanticMemoryStateAlternative { constant_value:opt<u64>, guard:string="unknown",
    strength:SemanticEvidenceStrength=unknown, sources:list<SemanticMemoryStateSourceFragment>,
    invocation_routes:list<SemanticMemoryInvocationRoute>, invocation_routes_complete:bool }
SemanticMemoryStateFact { owner_group:u32, byte_offset:i64, access_width_bytes:u32,
    logical_bits:opt<SemanticBitRange>, bit_mappings:list<SemanticBitRangeMapping>,
    access_operation_occurrence:u32, context_id:u32=max(u32),
    alternatives:list<SemanticMemoryStateAlternative>, complete:bool,
    strength:SemanticEvidenceStrength=unknown }
SemanticMemoryStateFactRow { owner_group:u32, byte_offset:i64, access_width_bytes:u32,
    access_operation_occurrence:u32, context_id:u32=max(u32), payload_offset:u32, payload_size:u32,
    logical_bits:SemanticBitRange, strength:SemanticEvidenceStrength=unknown, flags:u16 }
SemanticGuardPredicate { left_occurrence:u32, right_occurrence:opt<u32>, branch_condition_occurrence:u32,
    comparison_operation_occurrence:opt<u32>, alternative_group:GlobalDfgId, controlling_edge:GlobalDfgId,
    predicate:GlobalDfgPredicateOperator=nonzero, strength:SemanticEvidenceStrength=unknown,
    left_width_bits:u32, right_width_bits:u32, left_operand_mask:opt<u64>, right_operand_mask:opt<u64> }
SemanticGuardAlternative { predicates:list<SemanticGuardPredicate>, complete:bool=true }
SemanticContextFact { id:u32, subject_occurrence:opt<u32>, predicate:string,
    strength:SemanticEvidenceStrength=unknown, alternative_contexts:list<u32>, function_index:u32=max(u32),
    typed_predicates:list<SemanticGuardPredicate>, guard_alternatives:list<SemanticGuardAlternative>,
    conjunctive_contexts:list<u32> }
SemanticContextFactRow { id:u32, subject_occurrence:u32=max(u32), predicate_text_offset:u32,
    predicate_text_size:u32, alternative_context_offset:u32, alternative_context_count:u32,
    function_index:u32=max(u32), typed_predicate_offset:u32, typed_predicate_count:u32,
    guard_alternative_offset:u32, guard_alternative_count:u32, conjunctive_context_offset:u32,
    conjunctive_context_count:u32, strength:SemanticEvidenceStrength=unknown }
SemanticGuardAlternativeRow { predicate_offset:u32, predicate_count:u32, complete:u8=1 }
SemanticRelationRuleId = unclassified = 0 | preserved_call_effect = 1 | address_adjustment = 2 |
    resolved_same_object = 3 | resolved_subobject = 4 | static_storage_identity = 5 | global_dfg_value_flow =
    6 | memory_reaching_definition = 7 | local_exact_transfer = 8 | local_computed_dependency = 9 |
    semantic_quantity_transfer = 10 | phi_incoming_edge = 11 | call_argument_binding = 12 |
    call_return_binding = 13 | external_callback_binding = 14 | field_slot_type_compatibility = 16 |
    field_slot_type_assignability = 17 | same_type_field_slot_type_transport = 18
SemanticPremiseComposition = unknown = 0 | all_of = 1
SemanticRelationSupportBundle { occurrences:list<u32>, rule_id:SemanticRelationRuleId=unclassified,
    rule_version:u16, premise_composition:SemanticPremiseComposition=unknown, premise_occurrences:list<u32> }
SemanticRelationFact { kind:SemanticRelationKind=computed_dependency, source_occurrence:u32,
    destination_occurrence:u32, source_bits:opt<SemanticBitRange>, destination_bits:opt<SemanticBitRange>,
    boundary_occurrence:opt<u32>, context_id:u32=max(u32), support_occurrences:list<u32>,
    strength:SemanticEvidenceStrength=unknown, guard:string="true",
    transformation:SemanticTransformationKind=unspecified, byte_displacement:opt<i64>,
    environment_contract_id:string, support_bundles:list<SemanticRelationSupportBundle>,
    support_bundles_complete:bool=true }
SemanticRelationFactRow { kind:SemanticRelationKind=computed_dependency, source_occurrence:u32,
    destination_occurrence:u32, source_begin_bit:u32, source_end_bit:u32, destination_begin_bit:u32,
    destination_end_bit:u32, boundary_occurrence:u32=max(u32), context_id:u32=max(u32), support_offset:u32,
    support_count:u32, support_bundle_offset:u32, support_bundle_count:u32, guard_offset:u32, guard_size:u32,
    strength:SemanticEvidenceStrength=unknown, transformation:SemanticTransformationKind=unspecified,
    environment_contract_offset:u32, environment_contract_size:u32, byte_displacement:i64, flags:u16,
    support_bundles_complete:u8=1 }
SemanticRelationSupportBundleRow { occurrence_offset:u32, occurrence_count:u32, premise_offset:u32,
    premise_count:u32, rule_id:SemanticRelationRuleId=unclassified, rule_version:u16,
    premise_composition:SemanticPremiseComposition=unknown }
SemanticFrontier { reason:string, occurrence:opt<u32>, object_group:opt<u32>, explanation:string,
    context_id:u32=max(u32), bit_range:opt<SemanticBitRange> }
SemanticFrontierRow { reason_offset:u32, reason_size:u32, explanation_offset:u32, explanation_size:u32,
    occurrence:u32, object_group:u32, context_id:u32=max(u32), bit_range_begin:u32, bit_range_end:u32,
    has_occurrence:u8, has_object_group:u8, has_bit_range:u8 }
SemanticMachineDataReadFact { load_occurrence:u32, address:Address, width_bytes:u32, mapped_byte_count:u32,
    read_only:bool, executable:bool, relocation_kind:opt<GlobalDfgRelocationKind>,
    resolution:SemanticMachineDataReadResolution=unresolved, image_content_id:opt<string> }
SemanticMachineDataReadFactRow { load_occurrence:u32, address_space_offset:u32, address_space_size:u32,
    address_offset:u64, width_bytes:u32, mapped_byte_count:u32, image_content_offset:u32,
    image_content_size:u32, relocation_kind:GlobalDfgRelocationKind=absolute,
    resolution:SemanticMachineDataReadResolution=unresolved, read_only:u8, executable:u8, has_relocation:u8,
    has_image_content:u8 }
SemanticIndirectCallFlowKind = ssa_dependency | memory_store_to_load | target_to_call
SemanticIndirectCallFlowEdge { source_occurrence:u32, destination_occurrence:u32,
    kind:SemanticIndirectCallFlowKind=ssa_dependency, strength:SemanticEvidenceStrength=unknown }
SemanticIndirectCallTargetFact { call_occurrence:u32, image_read_indexes:list<u32>,
    value_flow_edges:list<SemanticIndirectCallFlowEdge>, candidate_function_indexes:list<u32>,
    candidate_entries:list<Address>, residual_unknown:bool=true, expression_resolution_complete:bool }
SemanticIndirectCallTargetFactRow { call_occurrence:u32, image_read_offset:u32, image_read_count:u32,
    value_flow_offset:u32, value_flow_count:u32, candidate_function_offset:u32, candidate_function_count:u32,
    candidate_entry_offset:u32, candidate_entry_count:u32, residual_unknown:u8=1,
    expression_resolution_complete:u8 }
SemanticIndirectCallAddressSpaceRow { text_offset:u32, text_size:u32 }
SemanticIndirectCallAddressRow { address_space_index:u32, offset:u64 }
SemanticOccurrencePosting { occurrence:u32, row_index:u32 }
SemanticGroupPosting { group_id:u32, row_index:u32 }
SemanticContextRelationPosting { context_id:u32, relation_index:u32 }
SemanticModelQueryIndex { model_id:string,
    relations_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    call_bindings_by_context:SemanticRowTable<SemanticContextRelationPosting>,
    fields_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    fields_by_owner_group:SemanticRowTable<SemanticGroupPosting>,
    memory_state_facts_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    points_to_facts_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    escape_facts_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    type_evidence_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    use_observations_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    frontiers_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    object_groups_by_root:SemanticRowTable<SemanticOccurrencePosting>,
    machine_data_reads_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    indirect_call_targets_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    virtual_table_metadata_by_occurrence:SemanticRowTable<SemanticOccurrencePosting>,
    stable_node_index_rows:SemanticRowTable<u32>, stable_cfg_edge_index_rows:SemanticRowTable<u32>,
    stable_global_storage_index_rows:SemanticRowTable<u32> }
SemanticModelStatistics { functions_scanned:u64, operations_scanned:u64, values_scanned:u64,
    memory_accesses_scanned:u64, value_flow_transitions:u64, value_flow_queries:u64, call_input_queries:u64,
    call_output_queries:u64, pointer_propagation_depth:u64 }
SemanticExternalLifetimeEffectContract { contract_id:string, target_entry:Address,
    may_end_any_object_lifetime:bool }
SemanticExternalMemoryNoWriteContract { contract_id:string, target_entry:Address }
SemanticExternalEffectContractRow { contract_id_offset:u32, contract_id_size:u32, address_space_offset:u32,
    address_space_size:u32, target_offset:u64, may_end_any_object_lifetime:u8 }
SemanticExternalCallbackRelationContract { contract_id:string, registration_call:GlobalDfgNodeRef,
    callback_function:FunctionKey, callback_argument_storage:StorageLocation,
    captured_context_argument_storage:StorageLocation, dispatch_call:GlobalDfgNodeRef,
    dispatch_event_argument_storage:StorageLocation, callback_context_entry_storage:StorageLocation,
    callback_event_entry_storage:StorageLocation }
SemanticBuildPolicyManifest { policy_id:string, maximum_functions:u64, maximum_occurrences:u64,
    maximum_estimated_graph_projection_bytes:u64, maximum_field_observations:u64,
    maximum_value_flow_queries:u64, maximum_work_items:u64, maximum_static_dispatch_feedback_rounds:u32,
    maximum_pointer_depth:u32, maximum_pointer_transfer_depth:u32, maximum_address_expression_depth:u32,
    query_maximum_visited_states:u64, query_maximum_call_depth:u64,
    query_maximum_materialized_call_chain_depth:u64, query_maximum_alias_candidates:u64,
    query_maximum_pointer_dereference_depth:u64, query_include_unknown_remainders:bool,
    query_exit_policy:GlobalDfgExitPolicy=all_reachable_paths_including_divergence,
    query_return_resolution_mode:GlobalDfgReturnResolutionMode=iterative_relay_summaries,
    allow_partial_results:bool }
ProgramSemanticModel { model_id:string, program_identity:string,
    source_manifest:SemanticProgramSourceManifest, data_manifest:SemanticProgramDataManifest,
    functions:SemanticFunctionManifestTable, source_body_ranges:SemanticSourceBodyRangeTable,
    occurrences:SemanticNodeIndexTable, implicit_entry_ports:SemanticRowTable<SemanticImplicitEntryPortFact>,
    implicit_entry_port_address_spaces:SemanticImplicitEntryPortAddressSpaceTable,
    cfg_edge_identities:SemanticCfgEdgeIdentityTable,
    global_storage_identities:SemanticGlobalStorageIdentityTable,
    exact_value_groups:SemanticRowTable<SemanticExactValueGroupRow>,
    exact_value_group_members:SemanticRowTable<u32>, semantic_domains:SemanticRowTable<SemanticDomainRow>,
    semantic_domain_members:SemanticRowTable<u32>,
    semantic_domain_rules:SemanticRowTable<SemanticDomainRuleKind>,
    tag_assignments:SemanticTagAssignmentTable, object_groups:SemanticObjectGroupTable,
    abstract_regions:SemanticAbstractRegionTable, observed_layout_shapes:SemanticObservedLayoutShapeTable,
    fields:SemanticFieldObservationTable, memory_state_facts:SemanticMemoryStateFactTable,
    memory_state_epoch_identity:string, points_to_facts:SemanticRowTable<SemanticPointsToFactRow>,
    points_to_support_occurrences:SemanticRowTable<u32>, escape_facts:SemanticRowTable<SemanticEscapeFact>,
    pending_dependencies:SemanticRowTable<SemanticPendingDependency>,
    pending_dependency_session_identity:string, pending_dependency_drain_restores_completeness:bool,
    pending_use_observation_relation_index:opt<u32>, pending_use_observation_drain_restores_completeness:bool,
    relations:SemanticRelationFactTable, machine_data_reads:SemanticMachineDataReadFactTable,
    indirect_call_targets:SemanticIndirectCallTargetFactTable,
    virtual_table_metadata:SemanticVirtualTableMetadataFactTable,
    type_evidence:SemanticRowTable<SemanticTypeEvidence>,
    use_observations:SemanticRowTable<SemanticUseObservation>, contexts:SemanticContextFactTable,
    frontiers:SemanticFrontierTable, query_index:SemanticModelQueryIndex, statistics:SemanticModelStatistics,
    complete:bool, target_snapshot_version:u64, machine_data_snapshot_version:u64,
    rule_set_version:string="program-semantic-model.rules.v52",
    external_lifetime_effect_contracts:SemanticExternalEffectContractTable<SemanticExternalLifetimeEffectContract>,
    external_memory_no_write_contracts:SemanticExternalEffectContractTable<SemanticExternalMemoryNoWriteContract>,
    build_policy_manifest:opt<SemanticBuildPolicyManifest> }
ClassRecoveryBuildPolicy { maximum_functions:u64=200000, maximum_occurrences:u64=100000000,
    maximum_estimated_graph_projection_bytes:u64=4 * 1024 * 1024 * 1024,
    maximum_field_observations:u64=10000000, maximum_value_flow_queries:u64=1000000,
    maximum_work_items:u64=100000000, maximum_static_dispatch_feedback_rounds:u32=8,
    initial_analysis_call_targets:list<GlobalDfgAnalysisCallTargetFact>, maximum_pointer_depth:u32=32,
    maximum_pointer_transfer_depth:u32=100000, maximum_address_expression_depth:u32=64,
    query:GlobalDfgQueryPolicy,
    external_lifetime_effect_contracts:list<SemanticExternalLifetimeEffectContract>,
    external_memory_no_write_contracts:list<SemanticExternalMemoryNoWriteContract>,
    external_callback_relation_contracts:list<SemanticExternalCallbackRelationContract>,
    allow_partial_results:bool=true, is_cancelled:function<bool()>, on_stage:function<void(string)> }
SemanticInvocationContextRoute { call_binding_relation_indexes:list<u32>,
    local_value_relation_indexes:list<u32>, context_ids:list<u32>, strength:SemanticEvidenceStrength=unknown,
    exact_complete:bool, incomplete_reason:string }
SemanticNodeViews { node:StableGlobalDfgNodeRef, exact_value_group:opt<u32>, semantic_domain:opt<u32>,
    object_groups:list<u32>, contexts:list<u32>, invocation_route:opt<SemanticInvocationContextRoute>,
    invocation_route_alternatives_complete:bool=true, invocation_route_incomplete_reason:string,
    relation_indexes:list<u32>, field_indexes:list<u32>, memory_state_fact_indexes:list<u32>,
    points_to_fact_indexes:list<u32>, escape_fact_indexes:list<u32>, type_evidence_indexes:list<u32>,
    use_observation_indexes:list<u32>, frontier_indexes:list<u32>, explicitly_unknown:bool }
SemanticQueryPage { offset:u64, limit:u32=256 }
SemanticFactPage { offset:u64, total_count:u64, rows:list<Fact> }
SemanticObservedAccessEnvelope { lowest_observed_offset:opt<i64>,
    highest_observed_access_end_exclusive:opt<i64>, has_dynamic_index_terms:bool, summary_complete:bool,
    exact_object_extent_bytes:opt<u64> }
SemanticObjectGroupView { id:u32, root_occurrences:list<u32>, related_object_groups:list<u32>,
    incomplete:bool, stack_activation_ambiguous:bool, observed_layout_shape:opt<u32>,
    origin:opt<SemanticObjectOrigin>, abstract_region:opt<u32>,
    observed_access_envelope:SemanticObservedAccessEnvelope,
    fields:SemanticFactPage<SemanticFieldObservation>,
    memory_state_facts:SemanticFactPage<SemanticMemoryStateFact>,
    points_to_facts:SemanticFactPage<SemanticPointsToFact>, escape_facts:SemanticFactPage<SemanticEscapeFact>,
    relations:SemanticFactPage<SemanticRelationFact>, type_evidence:SemanticFactPage<SemanticTypeEvidence>,
    frontiers:SemanticFactPage<SemanticFrontier> }
SemanticRegularTypeGraphQuery { root_group:u32, context_id:u32=max(u32), maximum_nodes:u32=256,
    maximum_edges:u32=1024, maximum_type_evidence:u32=4096, maximum_type_constraints:u32=1024 }
SemanticRegularTypeGraphNode { object_group_id:u32, context_id:u32=max(u32),
    path_strength:SemanticEvidenceStrength=must, recursive_component:opt<u32>,
    recursive_type_constraint_component:opt<u32> }
SemanticRegularTypeGraphEdgeKind = field_contents | points_to_target | same_root_value
SemanticRegularTypeGraphEdge { source_node_index:u32, kind:SemanticRegularTypeGraphEdgeKind=field_contents,
    target_node_index:opt<u32>, target_object_group:opt<u32>, field_index:u32, content_occurrence:opt<u32>,
    points_to_fact_index:opt<u32>, target_region_id:opt<u32>, context_id:u32=max(u32),
    projection_source_context_id:opt<u32>, strength:SemanticEvidenceStrength=unknown,
    target_set_open:bool=true, type_evidence_indexes:list<u32> }
SemanticRegularTypeGraphVarianceKind = read_covariant | write_contravariant
SemanticRegularTypeGraphTypeConstraint { source_node_index:u32, destination_node_index:u32,
    relation_index:u32, stored_points_to_fact_index:u32, loaded_points_to_fact_index:u32,
    capability_evidence_index:u32, context_id:u32=max(u32),
    variance:SemanticRegularTypeGraphVarianceKind=read_covariant, strength:SemanticEvidenceStrength=unknown,
    stored_target_set_open:bool=true, loaded_target_set_open:bool=true, source_points_to_fact_index:u32,
    destination_points_to_fact_index:u32, parent_constraint_index:opt<u32>, source_field_index:opt<u32>,
    destination_field_index:opt<u32>, source_content_occurrence:opt<u32>,
    destination_content_occurrence:opt<u32>, recursive_equation_component:opt<u32> }
SemanticRegularTypeGraphConstraintDependency { source_constraint_index:u32, destination_constraint_index:u32,
    source_field_index:u32, destination_field_index:u32, source_points_to_fact_index:u32,
    destination_points_to_fact_index:u32, capability_evidence_index:u32, source_content_occurrence:u32,
    destination_content_occurrence:u32, context_id:u32=max(u32), strength:SemanticEvidenceStrength=unknown }
SemanticRegularTypeGraph { model_id:string, root_node_index:u32, nodes:list<SemanticRegularTypeGraphNode>,
    edges:list<SemanticRegularTypeGraphEdge>, type_constraints:list<SemanticRegularTypeGraphTypeConstraint>,
    constraint_dependencies:list<SemanticRegularTypeGraphConstraintDependency>, recursive_component_count:u32,
    recursive_type_constraint_component_count:u32, recursive_constraint_equation_component_count:u32,
    traversed_group_states:u64, attached_type_evidence_count:u32, type_constraint_count:u32,
    recursive_type_constraint_work_count:u64, recursive_type_constraint_mapping_row_count:u32, complete:bool,
    truncation_reason:string }
SemanticObservedLayoutShapeView { id:u32, all_member_groups_complete:bool,
    observed_access_envelope:SemanticObservedAccessEnvelope,
    fields:SemanticFactPage<SemanticObservedLayoutField>, object_groups:SemanticFactPage<u32>,
    support_field_indexes:SemanticFactPage<u32> }
SemanticExplanation { node:StableGlobalDfgNodeRef, source_present:bool, views:list<SemanticNodeViews>,
    relations:SemanticFactPage<SemanticRelationFact>,
    machine_data_reads:SemanticFactPage<SemanticMachineDataReadFact>,
    indirect_call_targets:SemanticFactPage<SemanticIndirectCallTargetFact>,
    virtual_table_metadata:SemanticFactPage<SemanticVirtualTableMetadataFact>,
    fields:SemanticFactPage<SemanticFieldObservation>,
    memory_state_facts:SemanticFactPage<SemanticMemoryStateFact>,
    type_evidence:SemanticFactPage<SemanticTypeEvidence>,
    use_observations:SemanticFactPage<SemanticUseObservation>, frontiers:SemanticFactPage<SemanticFrontier> }
SemanticSnapshotPublication { model_id:string, locator:string, encoded_byte_count:u64, function_count:u64,
    occurrence_count:u64, complete:bool }
SemanticSnapshotStoreLimits { maximum_snapshot_bytes:size=256 * 1024 * 1024, maximum_store_bytes:u64=4 * 1024
    * 1024 * 1024 }

```

### Test-only analyzer

```text
GlobalDfgClassRecoveryCandidate { family_id:string, function:FunctionKey, base_storage:StorageLocation,
    first_field_offset:i64, end_field_offset:i64=0x100, graph_version:opt<u64> }
GlobalDfgClassRecoveryPolicy { query:GlobalDfgQueryPolicy, maximum_candidates:size=256,
    maximum_evidence:size=16384, maximum_pointer_depth:size=8, maximum_value_flow_queries:size=4096 }
GlobalDfgClassFieldEvidence { family_id:string, function:FunctionKey, graph_version:u64,
    memory_access:GlobalDfgId, operation:GlobalDfgId, field_offset:i64, access_width_bytes:u32, is_write:bool,
    pointer_chain:list<i64>, local_guard:string="unknown", discriminator_values:list<u64>,
    discriminator_offset:opt<i64>, context_incomplete:bool, indexed_array_access:bool,
    array_index_storage:opt<StorageLocation>, array_element_stride_bytes:opt<u32>,
    operation_reference:GlobalDfgNodeRef, provenance:list<GlobalDfgNodeRef> }
GlobalDfgClassBitFieldEvidence { family_id:string, function:FunctionKey, graph_version:u64,
    memory_access:GlobalDfgId, container_value:GlobalDfgId, selected_value:GlobalDfgId, field_offset:i64,
    storage_width_bytes:u32, bit_range:GlobalDfgBitRange, is_write:bool, pointer_chain:list<i64>,
    discriminator_values:list<u64>, value_flow_route:list<GlobalDfgValueFlowTransition> }
GlobalDfgRecoveredBitField { offset:i64, storage_width_bytes:u32, bit_range:GlobalDfgBitRange,
    evidence_count:size, read_count:size, write_count:size, discriminator_values:list<u64> }
GlobalDfgRecoveredField { offset:i64, width_bytes:u32, evidence_count:size, read_count:size, write_count:size,
    discriminator:bool, pointer:bool, pointer_target_type_id:opt<string>, indexed_array:bool,
    array_element_stride_bytes:opt<u32>, discriminator_values:list<u64>, shared_across_variants:bool }
GlobalDfgRecoveredType { type_id:string, parent_type_id:opt<string>, discriminator_offset:opt<i64>,
    discriminator_value:opt<u64>, nested_pointer_target:bool, contributing_families:list<string>,
    fields:list<GlobalDfgRecoveredField>, bit_fields:list<GlobalDfgRecoveredBitField> }
GlobalDfgClassRecoveryResult { types:list<GlobalDfgRecoveredType>, evidence:list<GlobalDfgClassFieldEvidence>,
    bit_field_evidence:list<GlobalDfgClassBitFieldEvidence>, incomplete:bool, incomplete_reasons:list<string>,
    bit_field_analysis_incomplete:bool, bit_field_incomplete_reasons:list<string>, visited_states:size,
    target_snapshot_version:u64, value_flow_query_count:size, value_flow_transition_count:size }

```

## 18. Regression index for the port

These tables condense the pinned Markdown baselines. Each name is a file stem. For standalone cases use `services/global_dfg/tests/reports/<category>/`. For each PSM case use `services/class-recovery/tests/reports/semantic_model/<name>.md` and `services/class-recovery/tests/reports/global_dfg/<category>/<name>.md`. These are observations from the checked-in files.

### 18.1 Standalone Global DFG cases

Each checkpoint gives a selected query observation or scenario description. Apply the full rules from sections 2–5, including alternatives omitted by this short index.

#### ABI

| Case | Checkpoint |
|---|---|
| `ConditionalRaxWriteKeepsPreservedPathSeparate` | The writing exit contributes 0x2222. The nonwriting exit is retained separately as caller preservation or a documented Unknown frontier. |
| `FastcallReturnsPedIntoCallerStackBuffer` | create_ped's RCX input resolves to the caller's RSP-derived stack address at local offset +0x20. The returned RAX value is the exact hidden result-buffer address and does not turn the source signature into a pointer return. |
| `FifthStackPointerTransitsAcrossThreeFunctions` | A's caller STORE resolves as stack slot RSP+0x20 and reaches B's entry slot RSP+0x28. B's entry LOAD is explicitly stored at B's outgoing RSP+0x20 and resolves to C's incoming RSP+0x28. |
| `MicrosoftX64FastcallSixArgumentsMapRegistersAndStack` | The four register argument slots resolve to the caller's pre-call writes to RCX, XMM1, R8, and R9. Callee stack:0x28 resolves to the caller's outgoing stack:0x20 write after subtracting the 8-byte return address. |
| `MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument` | The four register argument positions resolve from RCX, XMM1, R8, and R9. The callee's RBX read is not bound as a formal argument. |
| `PartialAlCalleeWritePreservesCallerHighBytes` | The exact callee result is a preserve-unwritten-bits composition, with the caller's high seven bytes retained. The no-rule control carries an Unknown remainder and is never treated as a full-width constant 0xaa. |
| `PartialEaxCallOutputNeedsExplicitWriteRule` | The explicit callee profile maps EAX writes to a zero-extended full RAX value. Without an EAX write rule, the upper RAX bytes remain unknown and the caller's pre-call seed is not reported as an exact result. |
| `ReusedFifthArgumentSlotsFollowRbpFrameAliases` | The first call binds the first STORE's pointer and the second call binds the later STORE at the reused slot. The callee's 0x30-byte prologue is accounted for once when mapping its RSP+0x58 LOAD to entry RSP+0x28. |

#### Bitfields

| Case | Checkpoint |
|---|---|
| `BitwiseNegateHasExactInversionFlow` | P-code INT_NEGATE maps each source bit to the same destination bit with inversion semantics. The selected unaligned range [3,10) is exact in both forward and backward queries. |
| `InsertMapsReplacedAndPreservedBitRangesExactly` | INSERT replaces result bits [32,64) with input bits [0,32). The base retains exact identity ranges [0,32) and [64,128). |
| `SubpiecePieceAndZeroExtensionPreserveBitCoordinates` | SUBPIECE at byte offset 0 maps input bits [0,32) and offset 4 maps input bits [32,64) to each result's [0,32). PIECE places the high operand in [32,64) and low operand in [0,32) without changing their contents. |
| `UnalignedThreeAndSevenBitFieldUpdate` | Field A occupies bits [0,3), and field B occupies unaligned bits [3,10), crossing the byte boundary. AND/OR known-bit propagation removes the masked field-A dependency from the selected B-field route. |
| `XorMaskBitRangeSemantics` | Mask 0x3c sets bits [2,6), so those bits are inverted. Bits [0,2) and [6,8) are unchanged identity mappings. |

#### Control flow

| Case | Checkpoint |
|---|---|
| `BackwardAddressJoinKeepsAcyclicGuardedPhi` | The join reads an edge-indexed RAX PHI with both predecessor edges. The later-address adjustment block is not labeled a loop header and retains its exact selector guard. |
| `DiamondJoinUsesExactIncomingEdgePhi` | The join PHI retains exactly two inputs and two distinct incoming-edge identities. Both PHI edges target the block that consumes the merged temporary. |
| `GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance` | The recursive function has an independent 0x41 base and two guarded recursive return routes. One route multiplies and ORs before left/right shifting with four-byte shift-count constants. The other XORs, arithmetic-right-shifts, and masks. |
| `IrreducibleThreeEntryStateMachine` | A three-entry irreducible Low P-code loop updates a wrapping state and exits when its path budget reaches zero. |
| `MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember` | The positive cycle proves one identical argument profile and unchanged entry pointer in both members. Two object+0 stores are proven disjoint from the queried object+8 range. |
| `OverlappingSubregisterWritesThroughLoopJoins` | Two branches write overlapping pieces of an eight-byte register before a loop-carried whole-register read and five-byte SUBPIECE. |

#### Interprocedural

| Case | Checkpoint |
|---|---|
| `CallsiteNestedStackAddressTranslationComposesPartialByteFragments` | The full query combines caller byte 0, writer bytes 1–2 and caller byte 3 in address order. The exact route is RSP+0x104 → relay RCX+4 → writer RDX-0x0c. The STORE begins one byte inside it. |
| `CallsiteNestedStackAddressTranslationComposesRelayAdjustments` | The outer invocation maps RSP+0x104 to relay RCX+4. The inner invocation maps relay RCX+4 to writer RDX-0x0c after the relay adds 0x10. |
| `CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate` | First invocation resolves caller RSP+0x104 to callee RCX+0x4 and returns the writer's exact 0x42 value. Second invocation keeps caller RSP+0x204 separate while mapping the same callee RCX+0x4 STORE. |
| `ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent` | The first target snapshot contains a grounded A → B → C chain with C's indirect continuation unresolved. Replacing the analysis-owned target facts to close C → A advances the target snapshot without rebuilding any local graph. |
| `ContextSearchRetainsKnownAccessBesideResidualTarget` | The known indirect target contributes one caller context for the target's field LOAD. The unresolved residual target remains present, so both the overall context search and retained context report context_residual_target as incomplete. |
| `DiscriminatorSelectsVehicleAndPedFields` | The common prefix loads id at offset 0 and type at offset 4 before either subtype branch. Vehicle reads at offsets 8 and 12 occur only on the type == 1 control-flow arm. |
| `ExceptionalEdgeDisqualifiesReturnRelaySummary` | The relay's local graph contains an explicit exceptional edge in addition to its ordinary return path. The known callee value remains visible while the fast-path summary is declined. |
| `GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn` | A branches to B, C, or its grounded base. All three paths enter the same RETURN block. The exit resolver walks backward over every incoming CFG edge, so the shared join contributes each path alternative without inventing an exact copy. |
| `GroundedBranchingMutualRecursiveReturnComponentUsesEveryBaseValue` | Within the SCC, A branches separately to B and C, while both B and C call back to A. A's two recursive call sites use disjoint return paths, while B and C each relay their result through an unchanged direct call. |
| `GroundedMutualRecursiveReturnComponentUsesAllTerminalValues` | The pinned call-component index places A, B, and C in one exact closed SCC. Each local CFG has one direct internal CALL and no local cycle. |
| `GroundedRecursiveReturnFixedPointUsesTerminalValue` | The recursive body has one exact direct self-call, one independent base RETURN, and no local CFG cycle. The least fixed point contains only the real RAX producer for 0x42. No value is derived from the recursive edge itself. |
| `GuardedBranchReturnsThroughTransitRelay` | The zero predicate selects the 0x42 RAX producer. The nonzero path selects 0x21. The transit function branches on RCX but both arms reconverge before its sole child CALL. |
| `GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard` | One recursive function returns a literal base, recursive RAX + 3 or recursive RAX - 2 on mutually exclusive paths. The optimized SCC summary retains all exact SSA producers and keeps the arithmetic branches under distinct guards. |
| `GuardedMultipleReturnSitesThroughTransitRelay` | Both local RETURN sites forward the exact same concrete leaf RAX definition. The two RCX branch routes remain a disjunction on the summarized RAX result. |
| `GuardedVehicleAndPedCallersRemainSeparate` | entity_inspect is built and rendered as its own local graph, without an incoming caller context. Handle_vehicle has a local type == 1 guard on its direct call to entity_inspect. |
| `ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn` | recursive_A stops when its sole RCX parameter is zero, otherwise decrements RCX and calls recursive_B. Recursive_B forwards to recursive_C, which calls recursive_A and returns its RAX result. |
| `IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth` | The CALLIND target expression is dynamic in Low P-code. The service receives only its instruction address and two candidate function entry addresses. |
| `IndirectMutualRecursionPreservesGroundedReturnAndUpdatedParameter` | The initial closed overlay routes A to B and B back to A. The expanded overlay lists B and C plus a residual target. A passes the exact decrement COPY to B. B's recursive call reads B's own RCX local-entry value. |
| `IndirectReturnRelaySummaryRetainsResidualTargetFrontier` | The query result retains both concrete target returns and an Unknown alternative for residual targets. Backward traversal marks the residual unresolved frontier while preserving both known provenance routes. |
| `IndirectReturnRelaySummaryTracksTargetOverlayChanges` | The caller's RAX result reaches the concrete leaf through the transit CALLIND's one closed candidate. The return-relay span confirms that the exact CALL/RETURN body was summarized without dropping provenance. |
| `IndirectReturnRelaySummaryTracksTwoTargetOverlayCandidates` | The transit function's CALLIND has two separately listed exhaustive targets in the captured call graph. Backward traversal from the caller's RAX call effect retains both target-specific return-value routes. |
| `IndirectSelfRecursionKeepsGroundedReturnAndUpdatedParameter` | The recursive CALLIND has exactly one closed target supplied by the query-time overlay. The recursive call's RCX entry resolves to the exact COPY of the decremented parameter. |
| `MixedIdentityAndComputedRecursiveReturnsKeepInvocationContexts` | A has a base return, an unchanged call-result route to B, and a separate computed B()+5 route. B has a base return and a computed A()+11 route. |
| `MixedIdentityAndComputedRecursiveReturnsWithoutBaseRemainUngrounded` | A has one identity and one computed return route to B. B returns A's result plus 11. There is no independent RETURN producer in either member. |
| `MixedRecursiveIdentityCycleReturnKeepsGroundedProducersAndFrontier` | The caller seeds RCX=1. A and B each have an independent literal base, one unchanged call-result route to the other member, and one computed ADD route. |
| `MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes` | A returns 0xa1 on its base branch. Its recursive branch obtains B's symbolic RAX, adds 3, then subtracts 1. B returns 0xb2 on its base branch. Its recursive branch obtains A's symbolic RAX, adds 5, then subtracts 1. |
| `MutualRecursiveComputedReturnsWithoutBaseRemainUngrounded` | A's only return is RAX = B() + 7. B's only return is RAX = A() + 11. Neither function has a base branch. The component proof reports an ungrounded SCC because no return remains reachable after deleting recursive call blocks. |
| `NestedTagContextsSelectDistinctFieldGroups` | The callee's local graph retains both field groups and their own nested tag guards. The (type=1, flags=3) caller is compatible with offset 0x50 and filtered from offset 0x60. |
| `OneCallsiteRetainsTwoGuardedInputAlternatives` | resolve_call_input returns both guarded RCX sources at the single callsite. The joined call guard contains both exact branch predicates, and traversal from either definition excludes the sibling definition. |
| `RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint` | The post-call INT_ADD writes RAX and therefore falls outside the exact identity-relay proof. The grounded component equation accepts this one exact self-call because its independent 0x41 base grounds the recurrence. |
| `RepeatedCallsitesKeepArgumentsAndReturnsSeparate` | The call-input queries return 0x111 and 0x222 respectively. Both call-output queries reach the same helper body while retaining separate caller callsite identities. |
| `ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer` | The initial A/B SCC summary resolves A's 0xa1 and B's 0xb2 terminal producers. B is replaced in the same live service under the same function identity but with a new graph revision. |
| `ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition` | The first graph revision qualifies for a full-width unique-copy relay summary. The replacement retains the same function identity but has a distinct graph revision. |
| `ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults` | The depth-limited query returns a call_depth_budget frontier without exceeding its configured call depth. The state-limited query returns a visited_state_budget frontier without exceeding its state allowance. |
| `ReturnRelaySummaryAcceptsFullWidthCopyAliases` | The wrapper's full-width COPY reads RAX into unique space and does not write the returned register. The accelerated query and recursive reference resolve to the same leaf RAX definition and provenance. |
| `SequentialCalleeCallsImplicitlyForwardRax` | The caller's CALL X and CALL Y operations are adjacent. There is no explicit RAX COPY between them. Resolve_call_input for Y's eight-byte RAX entry resolves to constant_X's exact RAX operation output and constant 0x41. |
| `SequentialMixedReturnRegistersSurviveEmptyCallee` | The caller performs CALL X, CALL Y, and CALL Z consecutively before the first register read. X returns the exact four-byte XMM0_Da COPY output containing 0x40000000, the binary32 encoding of 2.0f. |
| `SevenBitFieldRangeTraversesCallReturn` | The callee transports only input bits [0,7) and places them in return bits [3,10). The RAX call effect must preserve that same selected interval with a matched call-site provenance route. |
| `SingleCallComputedRecursiveReturnWithoutBaseRemainsUnknown` | The only return path calls the same function and then adds one to the child RAX value. There is no independently reachable RETURN producer after removing the recursive call block. |
| `TailAdjustorThunkPreservesArgumentsAndReturnFrame` | The C receiver is adjusted back to the complete object before its +0x20 access. The tail boundary maps the caller's fifth argument directly to C entry RSP+0x28, with no second stack shift. |
| `TransitRegisterAcrossThreeFunctions` | A → B call input RCX resolves to A's COPY output, whose raw Low P-code input is constant 0x123400. B → C call input RCX is an implicit B entry. B stores no persistent RCX entry value. |
| `TransitiveRaxReturnAcrossThreeFunctions` | C's arithmetic result is copied into the eight-byte RAX return slice. B contains only CALL and RETURN. No local read, write, or synthetic call-effect SSA value is created for RAX. |
| `UngroundedIndirectRecursiveReturnComponentRemainsUnknown` | A and B form one exact two-member CALLIND component after the producer publishes closed target facts. Each member writes a constant before CALLIND, but the call effect replaces RAX before RETURN. |
| `UngroundedMutualRecursiveReturnComponentRemainsUnknown` | The call-component index identifies a two-member direct recursive SCC with no base RETURN producer. Each pre-call RAX constant is overwritten by CALL. |
| `UnsafeReturnRelayAliasesStayOnGeneralResolver` | A partial-width unique COPY is not mistaken for a full-width transparent read. An INT_ADD by zero remains a computed operation and stays on the general resolver path. |
| `WidenedTargetOverlayInvalidatesGroundedRecursiveReturnComponent` | The closed target snapshot previously certified one grounded A → B → C → A component with three finite base producers. The next target snapshot keeps C → A and adds a residual unknown target without changing any local graph body. |

#### Memory

| Case | Checkpoint |
|---|---|
| `BranchingRecursiveMemoryCycleKeepsGuardedOverwriteAlternatives` | The exact recursive component is a closed A → B → A cycle with independent base returns. A's post-call selector branches to two distinct exact overwrites. Both remain MAY alternatives with separate guards. |
| `BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf` | The exact two-member call SCC has independent RCX == 0 base exits, but one post-call branch leaf preserves memory. The branch-aware exact-overwrite proof is rejected before a component equation is published. |
| `ExactExternalNoWriteContractPreservesMemoryHistory` | Without a query-scoped contract, the absent direct callee keeps an explicit Unknown memory effect. The exact target contract preserves the prior STORE as one complete MUST value with STORE provenance. |
| `GlobalMemoryVariableFlowsAcrossFunctions` | Backward traversal from global_reader's LOAD reaches both writer STORE operations through the shared global-memory vertex. Global writer A overlaps the full eight-byte read. Global writer B overlaps only bytes [4,8). |
| `LoopCarriedCalleeMemoryUpdateRetainsZeroAndRepeatedPaths` | The queried result stays within 128 visited states. The zero-iteration initializer remains one feasible source. |
| `MutualRecursiveMemoryWritesComposeAtTheRootContinuation` | A and B form one exact two-member recursive call SCC with one post-call overwrite per member. Either function can return its incoming memory through an independent RCX == 0 base route. |
| `OutParameterWritesRespectKnownAndUnknownAliases` | Same-address substitution returns the setter's value 42 for p+0x20. The disjoint control retains the caller value 10 and excludes the setter's store. |
| `PointerChaseReportsDereferenceBudgetExhaustion` | With maximum_pointer_dereference_depth = 0, resolution reports pointer_dereference_depth_budget and an Unknown alternative. With maximum_pointer_dereference_depth = 4, the same memory-content query resolves to constant 0x66 and retains the pointer-producing LOAD in provenance. |
| `RecursiveMemorySummaryPreservesExactDisjointConstantRange` | The recursive function contains one reachable self-call and has a grounded RCX == 0 return path. Its only write is [adjacent_slot, adjacent_slot + 4), exactly adjacent to the queried preserved interval. |
| `RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` | The recursive function has a real RCX == 0 exit and a self-call path with no ranking/decrement evidence. The independent base grounds the memory equation with the caller's 0x77 bytes. |
| `RecursiveSymbolicFieldSummaryRequiresStablePointerArgument` | The stable function's memory summary is keyed by the exact argument base and +8 byte displacement. The stable recursive write remains MAY because the activation cycle is unbounded. |
| `ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation` | A → B → C → A is one closed direct-call cycle with three base routes. Every return from B or C reaches A's exact 0xA1 overwrite before the root query completes. |
| `UnreachableCalleeExitsDoNotPolluteReturnOrMemory` | RAX and the queried global cell resolve to the reachable 0x11 producer only. The disconnected 0xdead STORE and RETURN stay visible in the callee's local report but do not cross the call boundary. |
| `VolatileAndAtomicLoadsRemainMemoryTraversalBarriers` | A volatile LOAD reports the volatile_memory_access frontier even when a known STORE precedes it. An atomic LOAD independently reports atomic_memory_access for the same reason. |

#### SIMD

| Case | Checkpoint |
|---|---|
| `SimdWideStoreProjectsFourthMemoryLaneBigEndian` | A big-endian LOAD4 at memory offset +4 selects value bits [64,96) from the 16-byte STORE source. The exact mapping is must in both directions because one known-address STORE reaches the LOAD. |
| `SimdWideStoreProjectsLaneWithoutKnownByteOrder` | The input omits target byte order, so memory byte +4 has no proven scalar bit-coordinate mapping. Both directions expose unresolved ranges rather than claiming [32,64) or [64,96) as exact. |
| `SimdWideStoreProjectsSecondLaneIntoNarrowLoad` | The 16-byte XMM0 value is stored at 0x6000. The later 4-byte LOAD at 0x6004 selects source bits [32,64). The explicit little-endian machine fact allows the memory byte interval to map to value bits without guessing. |
| `XmmSecondFloatLaneMemoryRoundTrip` | The memory-access facts are one 16-byte RAM LOAD at address 0x2000 and one separate 16-byte RAM STORE at address 0x3000. The memory table retains its compact ordered predecessor M1 on M2. Exact constant intervals 0x2000..0x200f and 0x3000..0x300f are disjoint, so the predecessor does not represent a data dependency here. |

### 18.2 Paired whole-program cases

**R / F / U / X** gives the report's relation, field-observation, type-use and frontier counts, in that order. **State** gives recorded model completeness. The checkpoint selects one required observation from the machine oracle. The last column names a reason visible in the frontier section when available. Other reasons may coexist. A dash means no reason was extracted from the displayed rows.

#### Paired ABI

| Case | State | R / F / U / X | Checkpoint | Example frontier |
|---|---|---|---|---|
| `HiddenSretAndExplicitReceiverKeepAbiPortsSeparate` | partial | 74 / 5 / 72 / 2 | The RCX hidden-result binding owns a four-byte STORE at result offset +0x08. | `local_store_not_proven_reaching` |
| `S1_14PartialEaxAndTruncatedPointerKeepMachineRanges` | partial | 35 / 2 / 15 / 5 | AL composition keeps the callee's one-byte definition and the caller's seven high bytes. | `opaque_address_root` |
| `S1_14VectorArgumentFifthStackAndHiddenSretPorts` | partial | 92 / 8 / 69 / 1 | The declared vector-class XMM0 port carries an exact 128-bit call-argument relation and vector-use evidence. | `local_store_not_proven_reaching` |

#### Paired bitfields

| Case | State | R / F / U / X | Checkpoint | Example frontier |
|---|---|---|---|---|
| `MaskedTypedGuardRetainsPackedSource` | partial | 30 / 2 / 30 / 1 | The guard's source occurrence is the +0x08 flags LOAD. | `unsupported_value_transfer` |
| `PackedBigEndianAndUnknownEndianProjection` | partial | 66 / 5 / 46 / 1 | Big-endian byte lanes reverse byte position while retaining bit position within a byte. | `unknown_memory_endianness` |
| `PackedBigEndianScatteredReadAndWriteRanges` | partial | 36 / 8 / 29 / 4 | The LOAD read maps value bits [0,4) to memory [12,16) and value bits [4,8) to memory [0,4). | `unmodeled_dependency_relation` |
| `PackedDemandAcrossExactCopyBeforeSubpiece` | complete | 23 / 3 / 15 / 0 | The physical source access remains one eight-byte LOAD at object offset +0x10. | — |
| `PackedDynamicShiftKeepsWholeWordAndSelectorDependencyConservative` | complete | 16 / 1 / 15 / 0 | The data operand and the runtime selector both reach the INT_RIGHT result. | — |
| `PackedFieldSourceFragmentAcrossBigEndianDirectCall` | complete | 31 / 4 / 31 / 0 | The dword LOAD resolves to the higher-address, low-significance fragment of the qword STORE. | — |
| `PackedFieldSourceFragmentAcrossDirectCall` | complete | 31 / 4 / 31 / 0 | The dword LOAD resolves to the upper four bytes of the callee's exact qword STORE. | — |
| `PackedSignExtensionProjectsToSourceSignBit` | complete | 25 / 2 / 27 / 0 | INT_SEXT maps source sign bit [7,8) to the selected widened bits [8,32). | — |
| `PackedUnalignedOverlapRetainsByteSpans` | complete | 94 / 9 / 109 / 0 | The packed reader retains physical LOAD spans +0/1B, +1/2B, +3/1B, +4/4B, and overlapping +0/8B. | — |
| `PureSubpiecePieceStoreNeedsNoArtificialSink` | complete | 26 / 6 / 12 / 0 | One physical eight-byte LOAD and one physical eight-byte STORE remain visible. | — |
| `S3_10PackedCurrentMemoryAlternativesRetainBitRanges` | partial | 52 / 20 / 82 / 8 | The join retains two guarded reaching STORE alternatives with an exact full-byte source mapping. | `unmodeled_dependency_relation` |
| `UnalignedBitFieldsKeepReadComputeAndWriteRanges` | partial | 65 / 8 / 53 / 5 | Reads and writes retain logical ranges [0,3), [3,10), and [10,16) over the same two-byte access. | `unmodeled_dependency_relation` |
| `WideWordCopyAndSubpieceFieldLanes` | complete | 42 / 5 / 26 / 0 | The physical copy is one eight-byte LOAD and one eight-byte STORE. | — |

#### Paired class recovery

| Case | State | R / F / U / X | Checkpoint | Example frontier |
|---|---|---|---|---|
| `ContextualPointerCallsiteClassRecovery` | partial | 30 / 3 / 21 / 1 | Both RCX call inputs and RAX returns have exact, matched same-object routes. | `storage_is_not_a_return_register` |
| `RelocationBackedVirtualDispatchClassRecovery` | partial | 45 / 8 / 34 / 6 | Both exact image loads retain width, mapped coverage, permissions, relocation kind, and the selected target in the semantic snapshot. | `call_target_residual_unknown` |
| `SemanticRepeatedCallsiteClassRecovery` | partial | 13 / 0 / 2 / 1 | Both callsites resolve their own caller argument into the callee RCX entry. | `storage_is_not_a_return_register` |
| `SemanticValueRelationsClassRecovery` | complete | 5 / 0 / 4 / 0 | The read register bits reach the first COPY with exact identity. | — |
| `SemanticXmmLaneClassRecovery` | complete | 31 / 8 / 17 / 0 | The source access is 16 bytes at +0x20 and the destination access is 16 bytes at +0x40. | — |
| `TypedGuardContextClassRecovery` | complete | 46 / 4 / 44 / 0 | Each guarded +0x10 read carries a typed equality atom whose left occurrence is the same function's +0x08 LOAD result. | — |

#### Paired control flow

| Case | State | R / F / U / X | Checkpoint | Example frontier |
|---|---|---|---|---|
| `BodyReplacementRetractsOldFieldEvidence` | complete | 9 / 1 / 6 / 0 | The active body has one four-byte field read at +0x10. | — |
| `CallOnlyRelayDiscoversImplicitAbiFormals` | complete | 26 / 4 / 25 / 0 | The call-only relay has no local input reads yet receives an exact symbolic RCX formal. | — |
| `ClosedIndirectDisjointStackWritePreservesCallerValue` | complete | 80 / 6 / 80 / 0 | All three candidate bodies are installed and the indirect target set is exhaustive. | — |
| `ClosedIndirectPolymorphicStackWritesRemainSeparate` | complete | 70 / 5 / 69 / 0 | The exhaustive target view contains exactly the two installed writer bodies. | — |
| `ConditionalAliasRetainsCompetingTagStoreAlternatives` | partial | 27 / 4 / 35 / 3 | The prior p.kind value is retained only as a may alternative. The later q STORE is attached to an explicit may-alias Unknown route. | `may_alias_write` |
| `ConditionalConstructorStateAfterUnknownTargetWidening` | partial | 163 / 12 / 220 / 15 | Both raw constructor STORE operations and both payload accesses remain available. | `lifetime_history_join_is_ambiguous` |
| `ConditionalConstructorStateSurvivesNoWriteCall` | partial | 99 / 6 / 144 / 1 | Both reaching constructor STOREs remain available as the complete current kind set {1,2}. | `unknown_memory_endianness` |
| `ConstructorStoredVptrCallindResolution` | partial | 37 / 6 / 42 / 3 | The candidate method is resolved through the vptr STORE, the subsequent LOAD, and the exact absolute slot relocation. | `call_target_residual_unknown` |
| `ContextualScalarTypeAlternativesAcrossSharedHelper` | complete | 15 / 0 / 18 / 0 | The shared RCX formal receives an integer interpretation from one caller and a floating interpretation from the other. | — |
| `DerivedRelocationNormalizedModuleDataIdentity` | complete | 5 / 0 / 4 / 0 | The module data range exactly covers all 64 bytes and yields a normalized image ID. | — |
| `DiamondDispatchKeepsThreeReceiverViewsDistinct` | partial | 88 / 8 / 69 / 11 | The VLeft call uses the complete-object address, the VRight call uses the +0x18 subobject view, and the VBase call uses the vbtable-resolved +0x40 shared-base view. | `call_target_residual_unknown` |
| `DisjunctiveTypedGuardRoutes` | partial | 35 / 3 / 34 / 1 | The direct route retains first == 1. | `unclassified_local_discriminator_guard` |
| `ExternalLifetimeContractAllowsLifetimeEnd` | partial | 20 / 2 / 15 / 4 | The call site starts a possible lifetime boundary and the later +0x20 read belongs to a new view. | `object_lifetime_may_have_changed` |
| `ExternalLifetimeContractDeclaresNoEnd` | partial | 21 / 2 / 15 / 3 | Both +0x20 reads share one candidate object view under the explicit no-end contract. | `call_target_unresolved` |
| `GlobalSlotWriterAlternativesRemainMayAndSeparate` | partial | 19 / 4 / 12 / 4 | Both writer inputs reach the reader LOAD through separate may memory routes. | `no_caller_for_implicit_entry` |
| `GuardedAffineArrayElementKeepsIndexContextExact` | complete | 56 / 4 / 47 / 0 | The discriminator LOAD is indexed by i and its typed guard is preserved on the taken CFG edge. | — |
| `GuardedIntermediateFieldSlotProjectionComposition` | partial | 116 / 13 / 126 / 1 | The writer STORE and reader LOAD remain distinct machine values. | `guarded_interprocedural_field_slot_type_constraint_unsupported` |
| `HundredThousandIndependentSameShapedObjectGroupsShareOneCandidate` | complete | 900000 / 100000 / 600000 / 0 | Every function contributes its own exact +0x20/4-byte LOAD and object group. | — |
| `IndependentBodyMutationOrdersRemainCanonical` | complete | 24 / 3 / 17 / 0 | The support reader retains one +0x20 observation and gains one +0x38 observation. | — |
| `IndexedCallerGuardsProjectToExactSharedElement` | complete | 74 / 5 / 67 / 0 | Each invocation route carries its caller's typed discriminator constant and a full-width element pointer. | — |
| `InterproceduralBranchingPartialWritesRetainAlternatives` | complete | 54 / 6 / 67 / 0 | The memory fact is complete at the join and has two guarded alternatives. | — |
| `InterproceduralCallerAndCalleeGuardsComposeByNamespace` | partial | 42 / 5 / 47 / 2 | The payload LOAD is projected to the caller object view with a context referencing both guard facts. | `unclassified_local_discriminator_guard` |
| `InterproceduralCallerGuardsRemainAlternativeAtSharedCallee` | complete | 42 / 5 / 41 / 0 | The vehicle and pedestrian callers reach the same static callee field through separate exact call routes. | — |
| `InterproceduralCallerRelayLeafFragmentsComposeOneRead` | partial | 51 / 6 / 42 / 1 | The raw memory resolver closes the caller-entry remainder and returns one complete MUST path. | `opaque_address_root` |
| `LateIndirectTargetBodyAfterInstall` | partial | 13 / 2 / 10 / 1 | The CALLIND target resolves to the newly installed function body. | `call_target_residual_unknown` |
| `LateIndirectTargetBodyAfterRemoval` | partial | 1 / 0 / 2 / 1 | The pending target entry remains known but has no installed function body. | `call_target_unresolved` |
| `LateIndirectTargetBodyBeforeInstall` | partial | 1 / 0 / 2 / 1 | The exact pending code address 0x92a000 remains attached to the caller's CALLIND. | `call_target_unresolved` |
| `LifetimeHistoryUsesCfgNotAddressOrder` | partial | 20 / 2 / 18 / 5 | The pre-branch and post-merge field reads both use receiver displacement +0x20. | `lifetime_history_join_is_ambiguous` |
| `LoopCarriedLifetimeHistoryRemainsIncomplete` | partial | 24 / 2 / 17 / 6 | Both LOAD operations observe the exact +0x20 field displacement from one stable pointer temporary. | `lifetime_history_join_is_ambiguous` |
| `M13RecursiveExternalSupportPresent` | complete | 50 / 12 / 50 / 0 | The external COPY value reaches member A through a call-argument relation. | — |
| `M13RecursiveExternalSupportRemoved` | complete | 45 / 9 / 45 / 0 | The removed source function and its occurrence are absent from the current model. | — |
| `M14InterproceduralAdjustorDeltaMinus0x10` | complete | 19 / 2 / 13 / 0 | The thunk's -16 byte calculation and its RCX call binding share one callsite context. | — |
| `M14InterproceduralAdjustorDeltaMinus0x18` | complete | 19 / 2 / 13 / 0 | The new caller-side relation and projected field record -24 bytes at the call boundary. | — |
| `M14ThunkDeltaMinus0x10` | complete | 15 / 1 / 9 / 0 | The receiver-to-view edge records delta -16 bytes. | — |
| `M14ThunkDeltaMinus0x18` | complete | 15 / 1 / 9 / 0 | The receiver-to-view edge records delta -24 bytes. | — |
| `MidBuildCancellationPreservesPreviousGeneration` | complete | 27 / 3 / 18 / 0 | The earlier complete generation retains one four-byte LOAD from each of three graph bodies. | — |
| `MultidimensionalGridAndSoaUseIndependentAffinePaths` | partial | 172 / 18 / 148 / 7 | The ParticleBatch count is at +0x00. Z is at +0x18 and flags are read and written at +0x1c with stride 16. | `opaque_address_root` |
| `MultipleInheritanceSecondaryVptrRebasesToCompleteObject` | partial | 55 / 9 / 45 / 6 | The primary vptr resolves to the id implementation and the secondary vptr resolves to the health thunk. | `call_target_residual_unknown` |
| `MutationOrderAndCacheReplayProduceSameFinalContent` | partial | 1 / 0 / 2 / 1 | The final model contains the unchanged caller and a pending CALLIND address with residual Unknown. | `call_target_unresolved` |
| `NewMayTargetInvalidatesGuarantee` | partial | 45 / 8 / 34 / 16 | The CALLIND target is a canonical PHI value joining the exact first target and the loop-carried reload. | `lifetime_history_join_is_ambiguous` |
| `OneMillionRepeatedSameShapeLoadsKeepDistinctProvenance` | complete | 8300000 / 1000000 / 6000000 / 0 | Every raw LOAD maps to one exact +0x20/4-byte field row with a distinct source operation occurrence. | — |
| `OneThousandGuardedReadsInternTypedPathAlternativesAndWiden` | partial | 25410 / 3003 / 26404 / 2 | One thousand independent 2-way contexts remain distinct and complete, while exactly 64 disjunctive routes are shared by one thousand field reads. | `field_guard_unresolved` |
| `OneThousandIndependentSameShapedObjectGroupsShareOneCandidate` | complete | 9000 / 1000 / 6000 / 0 | Every function contributes its own exact +0x20/4-byte LOAD and object group. | — |
| `OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance` | complete | 8300 / 1000 / 6000 / 0 | Every raw LOAD maps to one exact +0x20/4-byte field row with a distinct source operation occurrence. | — |
| `OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen` | partial | 35 / 5 / 50 / 10 | Both payload accesses remain visible as machine observations. | `object_lifetime_may_have_changed` |
| `OpenIndirectNoWriteCandidateRetainsUnknown` | partial | 79 / 6 / 80 / 4 | The target set contains the writer, disjoint writer, no-write leaf, and residual uncertainty. | `object_lifetime_may_have_changed` |
| `OpenIndirectStackTargetRemainsUnknown` | partial | 68 / 5 / 69 / 3 | The CALLIND retains both installed writer candidates and residual uncertainty. | `call_target_residual_unknown` |
| `OrdinaryFieldReadRetainsExactComputedStoreSource` | partial | 28 / 3 / 26 / 2 | The joined dword LOAD has two separate exact memory-state alternatives from its local STOREs. | `no_caller_for_implicit_entry` |
| `OrdinaryFieldStoreAcrossDirectCall` | complete | 21 / 3 / 17 / 0 | The caller LOAD is linked to the callee's exact full-width STORE operand. | — |
| `OrdinaryFieldStoreWithResidualTarget` | partial | 20 / 3 / 17 / 3 | The exact listed writer STORE remains linked to the post-call field LOAD. | `call_target_residual_unknown` |
| `ParallelPhiEdgesRemainDistinctWithoutInventingObjectAlternatives` | complete | 13 / 1 / 12 / 0 | Two distinct CFG edge IDs have the same source and destination blocks. | — |
| `PartialSourceDataInventoryKeepsCoverageUnknown` | complete | 5 / 0 / 4 / 0 | The mapped module coverage remains partial and has no derived whole-image ID. | — |
| `PassedStackObjectThroughClosedIndirectLeafCall` | complete | 59 / 4 / 61 / 0 | The caller LOAD remains a four-byte stack-field observation with a caller-frame owner. | — |
| `PassedStackObjectThroughDirectLeafCall` | complete | 52 / 3 / 54 / 0 | The caller-frame LOAD is preserved as an exact four-byte field observation. | — |
| `PassedStackObjectThroughDirectRelayToLeaf` | complete | 55 / 4 / 58 / 0 | The caller LOAD remains an exact four-byte stack field observation. | — |
| `PhiEdgeAlternativesDoNotMergeObjects` | complete | 14 / 1 / 12 / 0 | Global DFG materializes two incoming edges for the joined pointer. | — |
| `PointeeReadWriteCapabilitiesAcrossMatchedCalls` | complete | 33 / 4 / 26 / 0 | The LOAD in read_record_value produces a read-pointee upper requirement on its RCX formal. | — |
| `ProgramSemanticModelMegaInterproceduralRecovery` | partial | 439 / 74 / 374 / 16 | All eighteen independent machine bodies are indexed without source declarations or caller-selected roots. | `no_caller_for_implicit_entry` |
| `ProjectAndSemanticCacheReloadReusesDurableIdentity` | complete | 27 / 3 / 18 / 0 | All three content-qualified field observations survive the source and semantic snapshot reload. | — |
| `RecursiveCallPreservesEscapedCallerStackObjectBinding` | partial | 70 / 4 / 76 / 3 | The caller LOAD retains an exact stack-owned object coordinate. | `recursive_stack_activation_identity_unknown` |
| `RecursiveStackFramesKeepAliasCertaintyOpen` | partial | 161 / 12 / 96 / 3 | The call-graph SCC analysis marks self and mutual recursion without host-stack recursion. | `recursive_stack_activation_identity_unknown` |
| `RecursiveStackStoreDoesNotCrossActivationBoundary` | partial | 59 / 3 / 56 / 4 | Class Recovery exports a root-query stack coordinate while retaining its static activation owner. | `recursive_stack_activation_identity_unknown` |
| `RegularTypeGraphAffineCallReceiverProjection` | complete | 24 / 3 / 17 / 0 | The helper's original +0x08 LOAD remains the provenance source for the caller field view. | — |
| `RegularTypeGraphComputedScalarIndexCallArgumentProjection` | complete | 59 / 4 / 50 / 0 | The helper's original LOAD remains the provenance source for both caller-specific field views. | — |
| `RegularTypeGraphGuardedAffineArrayCallProjection` | partial | 68 / 8 / 56 / 2 | The callee's tag and payload reads use the same formal index and 0x20-byte element stride. | `no_caller_for_implicit_entry` |
| `RegularTypeGraphGuardedAffineArrayTwoHopCallProjection` | partial | 73 / 10 / 59 / 2 | The reader's tag and payload accesses use one formal index and 0x20-byte element stride. | `no_caller_for_implicit_entry` |
| `RegularTypeGraphGuardedSharedHelperProjection` | partial | 67 / 9 / 74 / 1 | The guarded helper field is projected at offset +16 into both caller-owned object views, including zero pointer adjustment. | `guarded_interprocedural_field_slot_type_constraint_unsupported` |
| `RegularTypeGraphScalarIndexCallArgumentProjection` | complete | 44 / 4 / 29 / 0 | The helper's original indexed LOAD remains the provenance source for both caller views. | — |
| `RegularTypeGraphWrappingScalarIndexCallArgumentProjection` | partial | 46 / 2 / 29 / 2 | The callee's original +0x08 LOAD remains visible with the computed local index as its affine term. | `field_projection_scalar_index_argument_unresolved` |
| `RelocationBackedVirtualDispatchAfterImageMutation` | partial | 45 / 8 / 34 / 6 | The new pinned image epoch records method B as the sole discovered installed body. | `call_target_residual_unknown` |
| `RelocationStableDerivedImageSetIdentity` | complete | 5 / 0 / 4 / 0 | Both module byte ranges fully cover their declared image sizes. | — |
| `RemovingOneFieldSupportRetainsOtherObservation` | complete | 19 / 2 / 15 / 0 | One active +0x20 read remains after its sibling support is removed. | — |
| `S1_10LinkedNodeCycleKeepsObjectViewsSeparate` | partial | 91 / 10 / 77 / 7 | World head and last are pointer slots at +0x00 and +0x08. Link next and value are observed at +0x00 and +0x10. The nested next→value read is dominated by next != null, and the loop is bounded at 64 visits. | `field_guard_unresolved` |
| `S1_13NumericTypeUsesRequirePcodeEvidence` | complete | 110 / 16 / 95 / 0 | The numeric record keeps exact reads at +0/4B, +4/4B, +8/8B, and +0x10/8B. | — |
| `S1_16GenericHelperAndPhiKeepOriginsSeparate` | complete | 62 / 8 / 50 / 0 | The independent Account and Car reader bodies each perform an exact eight-byte read at +0x10. | — |
| `S1_7InequalityAndGuardSubjectIdentity` | partial | 41 / 4 / 40 / 1 | The `not_equal` atom is retained with its exact discriminator LOAD and does not create a concrete tag value. | `unclassified_local_discriminator_guard` |
| `S1_7SignedUnsignedOrderingGuards` | partial | 46 / 4 / 44 / 2 | The signed field comparison remains signed-less with a 32-bit operand width. | `unclassified_local_discriminator_guard` |
| `S1_8PacketOverlayLayouts` | complete | 42 / 3 / 44 / 0 | The +0x02/2-byte opcode LOAD is the exact predicate subject for both guarded payload paths. | — |
| `S2_10OptionalVtableMetadataSchemas` | partial | 72 / 12 / 57 / 9 | The Itanium address point is exactly 0xE03010. Its [-2] offset-to-top is zero and [-1] relocation resolves to a two-pointer type_info record with bounded mangled name 8GameHero. | `call_target_residual_unknown` |
| `S2_11DirectIndirectInlineFieldEquivalence` | partial | 48 / 7 / 39 / 5 | The direct callee, indirect callee, and inline caller each contain an exact 8-byte LOAD at object +0x10. | `static_dispatch_runtime_memory_incomplete` |
| `S2_1CanonicalVirtualFamilyImageOracle` | partial | 49 / 8 / 41 / 6 | The independent byte oracle pins Entity's 0x20-byte base image and Vehicle/Ped payloads at +0x20. | `call_target_residual_unknown` |
| `S2_5MultipleTablesShareOneImplementation` | partial | 46 / 7 / 38 / 6 | The object at 0xD41000 reaches table 0xD41100 and its +0x08 slot. The object at 0xD41008 reaches table 0xD41200 and its separate +0x08 slot. | `call_target_residual_unknown` |
| `S2_6SecondaryVfptrAdjustsToCompleteObject` | partial | 59 / 12 / 63 / 15 | Two independent vptr STORE/LOAD routes select the primary method and the secondary adjusting thunk. | `opaque_address_root` |
| `S3_11KnownTableAndExternalVptrAlternativeRemainOpen` | partial | 26 / 7 / 25 / 6 | The caller CFG contains both vptr STORE paths and a join before the vptr/table-slot LOADs. | `residual_call_target` |
| `S3_13ExternalObjectDispatchShapeRemainsUnknown` | partial | 14 / 2 / 15 / 4 | The raw graph contains the exact +0x00 object LOAD, +0x08 table-slot LOAD, and their dependency path into CALLIND. | `static_dispatch_symbolic_input` |
| `S3_14CloneInlineWrapperProvenance` | complete | 54 / 7 / 55 / 0 | The caller's RCX and RDX values reach separate +0x10/8-byte LOAD observations in clone A and clone B. | — |
| `S3_1TargetMutationEpoch0_T0_Unknown` | partial | 50 / 7 / 53 / 6 | The model records exactly the installed target candidates for this stage. | `static_dispatch_symbolic_input` |
| `S3_1TargetMutationEpoch1_T1_ActionA` | partial | 61 / 8 / 73 / 7 | The model records exactly the installed target candidates for this stage. | `static_dispatch_symbolic_input` |
| `S3_1TargetMutationEpoch2_T2_ActionAAndB` | partial | 72 / 9 / 89 / 8 | The model records exactly the installed target candidates for this stage. | `static_dispatch_symbolic_input` |
| `S3_1TargetMutationEpoch3_T3_ActionBAndCOpen` | partial | 74 / 10 / 93 / 7 | The model records exactly the installed target candidates for this stage. | `static_dispatch_symbolic_input` |
| `S3_1TargetMutationEpoch4_T4_ActionBAndCClosed` | partial | 74 / 10 / 93 / 3 | The model records exactly the installed target candidates for this stage. | `unknown_memory_endianness` |
| `S3_1TargetMutationEpoch5_T5_ActionBOnly` | partial | 61 / 8 / 73 / 2 | The model records exactly the installed target candidates for this stage. | `unknown_memory_endianness` |
| `S3_1TargetMutationEpoch6_T6_UnknownAgain` | partial | 50 / 7 / 53 / 6 | The model records exactly the installed target candidates for this stage. | `static_dispatch_symbolic_input` |
| `S3_6VtableSlotOffsetDoesNotBecomeInstanceField` | partial | 25 / 4 / 22 / 3 | The vptr LOAD reads the instance image at +0x00 and resolves its relocation to the data table. | `call_target_residual_unknown` |
| `S3_7BranchindSwitchEdgesStaySeparateFromCallindDispatch` | partial | 1 / 0 / 1 / 3 | BRANCHIND contributes two local CFG successors and no call boundary. | `cfg_edge_unknown` |
| `S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier` | partial | 14 / 2 / 11 / 3 | The earlier +0x08 read keeps its exact true context and MUST field evidence. | `cfg_edge_unknown` |
| `S3_9VolatileAndAtomicTagStoresKeepCurrentStateOpen` | partial | 80 / 10 / 112 / 6 | The volatile and atomic access attributes remain distinct in the machine graph. | `atomic_memory_access` |
| `SameLayoutDifferentTypesRemainSeparateInterpretations` | complete | 18 / 2 / 12 / 0 | The independent typed manifest confirms both Win64 readers perform a four-byte read at +0x20. | — |
| `ScalarComparisonsProduceBooleanResultsAndTypedOperands` | complete | 12 / 0 / 16 / 0 | FLOAT_EQUAL marks its non-constant operands as floating-point and its result as Boolean. | — |
| `SeparatesGlobalTlsAndStackStorageOrigins` | partial | 84 / 10 / 51 / 5 | A process-global slot read and write share one static storage owner across functions. | `opaque_address_root` |
| `SharedCalleeKeepsDistinctCallerStackObjectsAndValues` | complete | 150 / 7 / 152 / 0 | Each caller has a complete exact coordinate owned by its own stack frame. | — |
| `SharedCrossFunctionFieldSlotCarriesTypeUse` | complete | 35 / 4 / 34 / 0 | The reader loads four bytes from offset +0x10 and uses the result in FLOAT_MULT. | — |
| `StackActivationBindingComposesAcrossTwoCalls` | partial | 38 / 2 / 32 / 1 | The exact point query returns Leaf's constant `0x33` with MUST certainty and no unresolved remainder. | `unknown_call_or_memory_history` |
| `SymbolicImplicitEntryPortWithoutCallerCopy` | complete | 3 / 0 / 1 / 0 | No identity COPY is required in the caller to preserve the call-argument relation. | — |
| `TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` | complete | 1040000 / 20000 / 570000 / 0 | The model scans exactly 10,000 functions and 500,000 Low P-code operations. | — |
| `TenThousandVirtualTargetsKeepBoundedCandidatesAndResidual` | partial | 2 / 0 / 2 / 3 | All 10,000 installed target functions remain in one static target fact. No per-invocation function graph is cloned. | `static_dispatch_symbolic_input` |
| `ThousandFunctionInventoryEncodesCompactSnapshot` | complete | 104000 / 2000 / 57000 / 0 | The model scans exactly 1000 functions and 50000 Low P-code operations. | — |
| `TwoDimensionalArrayElementTypeShapeAcrossIndices` | complete | 23 / 2 / 16 / 0 | Both LOAD addresses contain independent row and column terms with byte strides 16 and 4. | — |
| `TwoHundredThousandFunctionInventoryKeepsPerCallContexts` | complete | 399999 / 0 / 199999 / 0 | Exactly 200,000 function graphs are scanned in one model generation. | — |
| `TwoThousandMutuallyRecursiveFunctionsAfterSeedRemoval` | complete | 14000 / 0 / 8000 / 0 | The removed seed is absent from the rebuilt function inventory and call-input relations. | — |
| `TwoThousandMutuallyRecursiveFunctionsSeeded` | complete | 14003 / 0 / 8001 / 0 | The external COPY value enters recursive member 0 through its exact RCX call-argument relation. | — |
| `UnattestedModuleInventoryKeepsImageSetIdentityUnresolved` | complete | 5 / 0 / 4 / 0 | The mapped module has exact complete byte coverage. | — |
| `UnguardedWriterThroughGuardedRelayKeepsFrontier` | partial | 48 / 7 / 47 / 1 | Both exact call boundaries and the projected field row remain represented. | `guarded_interprocedural_field_slot_type_constraint_unsupported` |
| `UnknownCfgAlternativesKeepFieldEvidenceUncertain` | partial | 5 / 1 / 5 / 2 | A four-byte read at owner offset +0x10 remains visible with its LOAD provenance. | `cfg_edge_unknown` |
| `UnknownRelocationKeepsImageSetIdentityUnresolved` | complete | 5 / 0 / 4 / 0 | The mapped module has complete byte coverage. | — |
| `UnmappedRelocationTargetKeepsImageSetIdentityUnresolved` | complete | 5 / 0 / 4 / 0 | The relocation place and complete byte range map to the declared module. | — |
| `UnmappedVbtableEntryRemainsUnresolved` | partial | 29 / 3 / 21 / 1 | The object vbptr slot resolves to ram:0x870000 through an exact absolute relocation. | `opaque_address_root` |
| `VbptrConstructionPhaseTableSelection` | partial | 76 / 16 / 72 / 18 | The base-phase vbptr LOAD is supplied by the base constructor STORE and its table-entry LOAD supports SubobjectAt(+0x40). | `object_lifetime_may_have_changed` |
| `VbtableCanonicalPositiveRoutesConverge` | complete | 66 / 6 / 40 / 0 | The right subobject starts at +0x18, so its vbptr slot is complete-object +0x20. | — |
| `VbtableDataMutationRetractsSharedVirtualBase` | partial | 100 / 12 / 74 / 10 | The left virtual-base pointer still resolves through signed table value +0x38 to complete+0x40. | `call_target_residual_unknown` |
| `VbtableRoutesResolveOneSharedVirtualBase` | partial | 101 / 12 / 74 / 10 | The left route reads signed displacement +0x38 from its vbptr slot at complete+0x08, reaching complete+0x40. | `call_target_residual_unknown` |
| `VtableDiscoveryUnlocksMoreDiscovery` | partial | 24 / 5 / 17 / 7 | The first target is A from a read-only absolute relocation. | `global_memory_order_unknown` |
| `WritableVirtualDispatchTableRemainsUnknown` | partial | 39 / 6 / 30 / 8 | The two calls retain their exact image-read ranges and unresolved permission facts. | `static_dispatch_relocation_unresolved` |

#### Paired interprocedural

| Case | State | R / F / U / X | Checkpoint | Example frontier |
|---|---|---|---|---|
| `ExceptionalAndNoReturnTransfersKeepPathsSeparate` | partial | 10 / 2 / 12 / 4 | The throwing call has distinct normal and exceptional CFG edges. | `cfg_edge_unknown` |
| `FiveThousandCallsitesKeepThreeMayTargetsAndResidual` | partial | 70003 / 0 / 5000 / 15000 | Every one of the 5,000 static CALLIND boundaries retains exactly three distinct target identities and three target addresses. | `static_dispatch_symbolic_input` |
| `GuardedCallsiteFieldSlotConstraintsRemainPolymorphic` | complete | 101 / 9 / 109 / 0 | The type==1 caller STORE relates to the shared helper LOAD under the type==1 caller guard. | — |
| `HistoricalAndCurrentDiscriminatorEpochsRemainSeparate` | partial | 40 / 5 / 56 / 2 | The +0x08 access retains its historical pre-STORE kind LOAD equal to 1 and indexes the current kind=2 value from the exact reaching STORE. | `local_store_not_proven_reaching` |
| `HundredThousandCallerSitesFeedSharedHandler` | complete | 301007 / 0 / 100003 / 0 | The raw Global DFG publishes exactly 100,000 direct caller-to-handler call boundaries. | — |
| `MutualRecursionPreservesEscapedCallerStackObjectBinding` | partial | 81 / 6 / 93 / 4 | The caller LOAD retains an exact stack-owned object coordinate. | `recursive_stack_activation_identity_unknown` |
| `OrdinaryFieldStoreAcrossTransitiveCalls` | complete | 27 / 4 / 23 / 0 | The reader LOAD resolves to the exact STORE in the leaf writer. | — |
| `PartialTagStoreKeepsCurrentDiscriminatorUncertain` | partial | 50 / 5 / 66 / 4 | The +0x08 and +0x10 payload reads remain present as machine field observations. | `no_caller_for_implicit_entry` |
| `RegularTypeGraphTransitiveComputedIndexCallProjection` | complete | 39 / 4 / 30 / 0 | The leaf field remains the machine-evidence source and the relay projection keeps the computed index value. | — |
| `RegularTypeGraphTransitiveCycleSafeFieldProjection` | complete | 47 / 9 / 45 / 0 | Function C's original marker LOAD is projected through B into A with one provenance link per callsite. | — |
| `RepeatedTargetMutationAtHotCallsiteReusesUnchangedGraphs` | complete | 124 / 4 / 21 / 0 | The one CALLIND retains exactly the candidate identities from the last target snapshot. | — |
| `S1_1NestedReturnRelayAndFieldFlow` | partial | 47 / 6 / 52 / 1 | The same candidate object views connect the leaf read at +0x10, top write at +0x18, and user read at +0x08 through the matched nested RAX returns. | `unknown_call_or_memory_history` |
| `S1_2ScalarRepeatedCallsiteReturns` | complete | 15 / 0 / 12 / 0 | The first call resolves RCX from constant 0x111 and the second resolves RCX from constant 0x222. | — |
| `S1_4InterproceduralChildReturnViews` | partial | 65 / 6 / 65 / 2 | The `next` pointer slot is a field of the parent view at +0x00. | `call_return_incomplete` |
| `S3_2SharedHandlerCallbackAndVirtualReceivers` | partial | 40 / 6 / 38 / 5 | Both CALLINDs resolve to the same installed shared handler entry. | `call_target_residual_unknown` |
| `S3_3OpaqueCallbackCallsiteExplicitContract` | partial | 24 / 1 / 45 / 3 | Only the first registration's captured context is related to the callback context entry. | `call_target_unresolved` |
| `S3_3OpaqueCallbackCallsiteUnknownBoundary` | partial | 17 / 1 / 15 / 3 | Both registry calls and the event-dispatch call remain direct opaque external boundaries. | `call_target_unresolved` |
| `S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument` | complete | 41 / 4 / 35 / 0 | The receiver adjustment is applied before C reads its +0x20 field. | — |
| `S3_9PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen` | partial | 150 / 15 / 198 / 12 | The report shows one-, two-, and four-byte STORE widths at the same unaligned +1 discriminator offset. | `no_caller_for_implicit_entry` |
| `ScalarGuardRebasesAcrossCallOnlyRelay` | partial | 313 / 32 / 306 / 8 | The matching scalar selector is rebased through the caller-to-relay and relay-to-reader argument edges. | `no_caller_for_implicit_entry` |
| `ScalarGuardUnsignedRangeRebasesAcrossCallOnlyRelay` | partial | 175 / 20 / 184 / 5 | selector &lt; 6 exactly matches the normalized sufficient no-wrap subset for selector + 1 &lt; 7. | `no_caller_for_implicit_entry` |
| `SubtractiveScalarGuardNoUnderflowRebasesAcrossCallOnlyRelay` | partial | 140 / 16 / 148 / 4 | selector &gt;= 6 implies selector - 1 &gt;= 5 without unsigned underflow. | `no_caller_for_implicit_entry` |
| `TransitiveGuardedFieldSlotConstraintsRemainContextual` | complete | 69 / 8 / 73 / 0 | The writer's type==1 STORE constrains the reader's LOAD after two exact receiver-binding hops. | — |
| `VptrTransitionsFollowConstructionAndDestructionPhases` | partial | 148 / 28 / 114 / 32 | The five CALLIND sites resolve respectively to Entity query, Vehicle query, Vehicle destructor, Entity destructor, and Ped query using each phase's current vptr STORE and table relocation. | `object_lifetime_may_have_changed` |

#### Paired memory

| Case | State | R / F / U / X | Checkpoint | Example frontier |
|---|---|---|---|---|
| `ClosedIndirectMemoryRouteAlternativesCarryTypeUse` | partial | 38 / 5 / 28 / 2 | The CALLIND fact contains exactly two known candidates and no residual target. | `call_boundary_value_unmaterialized` |
| `ClosedIndirectMemoryRouteCarriesTypeUse` | partial | 25 / 3 / 21 / 1 | The CALLIND target fact names the writer and has no residual unknown target. | `call_boundary_value_unmaterialized` |
| `CompressedHandleRemainsAnIndexedScalarBeforePoolDereference` | complete | 22 / 2 / 13 / 0 | The compressed handle is a four-byte read at owner offset +0x08. | — |
| `CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment` | complete | 35 / 1 / 35 / 0 | The thunk's implementation return is matched to its own callsite and the caller's field read is based on the thunk's returned RAX value. | — |
| `ExactLocalMemoryRoundTripCarriesTypeUse` | partial | 14 / 2 / 16 / 1 | The STORE source and subsequent LOAD result are related only because the current-memory resolver proves one exact full-width byte mapping. | `no_caller_for_implicit_entry` |
| `ExternalMemoryNoWriteContractPreservesCurrentState` | partial | 12 / 2 / 13 / 2 | Without a provider fact, the absent direct target keeps the post-call receiver-field read incomplete. | `object_lifetime_may_have_changed` |
| `GlobalPointerSlotTransfersObjectProvenanceAcrossFunctions` | partial | 14 / 3 / 10 / 2 | Global DFG value flow connects the writer's pointer input to the reader's global LOAD. | `no_caller_for_implicit_entry` |
| `GuardedCalleeStoreCurrentMemoryRoute` | partial | 37 / 5 / 41 / 2 | The callee STORE is retained as the current discriminator source at the caller payload access. | `local_store_not_proven_reaching` |
| `GuardedSharedCalleeCallsiteMemoryRoutesRemainDistinct` | partial | 72 / 11 / 69 / 3 | Both callsite routes point to one static writer STORE and remain separately queryable after the join. | `call_boundary_value_unmaterialized` |
| `InterproceduralMemoryFragmentsComposeOneRead` | partial | 51 / 6 / 47 / 1 | The raw resolver returns one complete memory alternative with byte components from two STORE operations. | `opaque_address_root` |
| `InterproceduralMemoryRouteCarriesTypeUse` | partial | 27 / 3 / 27 / 1 | The memory-state fact has one complete must source, one full-width mapping, and a verified invocation binding. | `call_boundary_value_unmaterialized` |
| `InterproceduralMemoryRoutePreservesCallPathGuard` | partial | 28 / 3 / 34 / 1 | The caller CALL and LOAD share one complete typed branch context, and the reaching memory fact has one complete STORE source and one exact full-width invocation route. | `call_boundary_value_unmaterialized` |
| `InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState` | partial | 27 / 4 / 27 / 2 | The callee STORE is a real four-byte Low P-code write through RCX+0x20. | `unknown_call_or_memory_history` |
| `InterproceduralVolatileAndAtomicMemoryBarriers` | partial | 60 / 8 / 60 / 2 | Both direct writer targets and receiver-relative +0x10 dword accesses are machine-backed. | `volatile_memory_access` |
| `KnownAndResidualSharedCalleeMemoryRoutesRemainOpen` | partial | 70 / 11 / 67 / 7 | Both known caller callsites preserve a separate exact route to the shared writer STORE. | `call_boundary_value_unmaterialized` |
| `LoadedPointerCreatesDistinctPointeeFieldOwner` | complete | 14 / 2 / 14 / 0 | The 8-byte pointer load is owned by the root object at +0x00. | — |
| `LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen` | partial | 51 / 4 / 40 / 7 | The counted loop has a real back edge and a direct call to the field writer. | `field_guard_unresolved` |
| `LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates` | partial | 17 / 1 / 12 / 1 | The Global DFG has a two-input pointer PHI with distinct entry and loop-back CFG edges. | `field_guard_unresolved` |
| `MultipleBackedgePointerPhiPreservesEveryEdgeAlternative` | partial | 31 / 1 / 19 / 1 | The receiver PHI retains the entry value and both exact back-edge occurrences. | `field_guard_unresolved` |
| `NonFirstAbiPointerArgumentOwnsItsFieldView` | complete | 9 / 1 / 6 / 0 | The field is a four-byte read at +0x20 from the second ABI pointer argument. | — |
| `PointerPropagationDepthLimitProducesFrontier` | partial | 16 / 1 / 18 / 7 | The raw +0x08 four-byte field access remains indexed. | `pointer_transfer_depth` |
| `PointerTransferDepthOneHundredHonorsPathBudget` | partial | 208 / 1 / 269 / 1 | All one hundred full-width transfers remain traversable within the configured depth budget. | `opaque_address_root` |
| `PoolPointerVptrLifetimeEpochs` | partial | 82 / 12 / 89 / 13 | PTRADD preserves the original 32-bit pool index with an exact 0x20-byte stride. | `object_lifetime_may_have_changed` |
| `RegularRecursiveTypeGraphSelfPointer` | partial | 30 / 4 / 27 / 4 | The +8-byte pointer field records a STORE whose value is the same input pointer used by the field. | `no_caller_for_implicit_entry` |
| `RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate` | partial | 20 / 2 / 12 / 1 | The encoded displacement remains a four-byte read at owner offset +0x08. | `opaque_address_root` |
| `ResidualIndirectMemoryRouteKeepsTypeFlowOpen` | partial | 24 / 3 / 20 / 5 | The known writer STORE remains a MAY alternative with its target and call provenance. | `call_boundary_value_unmaterialized` |
| `ReturnedPointersReachTheirMatchedVirtualDispatches` | partial | 89 / 8 / 94 / 9 | Both direct calls resolve RCX from distinct object-image addresses and map their RAX effects to the same static bridge copy under separate callsite identities. | `static_dispatch_call_return_not_must` |
| `S1_15StackEscapePointerSlotReuse` | partial | 100 / 10 / 91 / 9 | The first and later accesses use the same exact entry-RSP-relative slot at -0x20. | `object_lifetime_may_have_changed` |
| `S1_4ReturnedChildPointerRemainsDistinct` | complete | 56 / 6 / 52 / 0 | The callee's eight-byte LOAD is anchored at parent-relative offset +0. | — |
| `S1_9EmbeddedSubobjectVersusPointerDereference` | complete | 64 / 5 / 46 / 0 | The embedded access is +0x1c on the owner view and the pointer field is +0x28/8. Its child access is +0x14 relative to the value loaded from that slot. | — |
| `S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable` | partial | 33 / 5 / 25 / 3 | The registry's +0x00 data relocation points to a two-entry callback table. The selected +0x08 slot relocation resolves to callback_handler_one. | `call_target_residual_unknown` |
| `TaggedPointerMaskKeepsBitMappingAndPointeeOwnerSeparate` | partial | 19 / 3 / 16 / 1 | The tagged-pointer slot is an exact eight-byte read at +0x00. | `opaque_address_root` |
| `TaggedPointerMaskRemainsComputedAndKeepsPointeeOwnerSeparate` | partial | 19 / 3 / 5 / 1 | The tagged-pointer slot is an exact eight-byte read at +0x00. | `opaque_address_root` |
| `TenThousandFunctionRelayUsesIterativePointerTransfer` | complete | 40005 / 10000 / 30003 / 0 | All 10,000 graph manifests are scanned in one model generation. | — |

## 19. Acceptance order and source map

### 19.1 Build in observable increments

| Gate | Minimum evidence before proceeding |
|---|---|
| Local graph | Reorder the input instructions and rebuild. Check CFG edge occurrences, unreachable exits, multi-entry cycles, complementary guards, PHI edge keys, aliases and reverse uses. Verify the same operation ID and value ID can coexist. |
| Boundaries | Reproduce the seven-bit case in both directions. Add a call-only relay, two calls to the same function, a fifth stack argument, mixed return locations, an unknown external and a non-returning destination. Match each actual and continuation to its site. |
| Summaries and memory | Compare optimized and reference resolution on acyclic and grounded components. Remove the sole external seed. Recompute after a target widens. Test three-fragment overwrite, unresolved remainder, two activations and exceptional flow. |
| Semantic model | Reproduce section 1 without family labels. Then require separate object, region, layout, type and quantity claims. Exercise guard translation, stale epochs, callback evidence, recursive capability constraints, incomplete image metadata and the dispatch mutation in section 16. |
| Persistence | Compare results after JSON and compact round trips, store reopen and spill. Corrupt one length, proof, key, CRC and typed range at a time. Reject invalid handles before publication. Resume only under compatible identities. |
| Runtime and scale | Query a cold member without loading unrelated bodies. Cancel between snapshot publication and pointer swap, hold a reader through retirement and recover interrupted writes. Verify completeness flags as well as counts on all scale topologies. |

A useful differential record includes the input revision tuple, policy, origin, direction, stable endpoint identities, ordered call/edge path, canonical ranges, evidence role, certainty, support graph and unresolved reasons. Keep presentation labels out of its key. For a mismatch, locate the first divergent layer. A wrong PHI edge must be corrected before diagnosing its projected fields.

**Compatibility boundary.** The behavioral target is the pinned branch, including documented conservative outcomes and implementation quirks. Reproducing source declarations, original class names, arbitrary external side effects or a unique inheritance hierarchy is outside the available evidence. The dictionary and protocol descriptions support an independent implementation. Byte-for-byte persistence or identical diagnostic prose should be certified separately against actual cross-reader fixtures. Static inspection of the reference and parsing its reports do not establish that an untested port passes these gates.

### 19.2 Pinned audit trail

Every link below targets the same worker commit. The destination branch of this document can evolve independently.

| Area | Sources |
|---|---|
| Input and contracts | [Core model](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/core/domain) · [DFG contract](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/core/contracts/global_dfg.cppm) · [PSM contract](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/core/contracts/class_recovery.cppm) · [ABI profile](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/core/domain/abi_calling_convention.cppm) |
| Global DFG | [Builder](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/src/global_dfg_builder.cppm) · [Service](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/src/global_dfg_service.cppm) · [Codec](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/src/global_dfg_snapshot_codec.cppm) · [Body store](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/src/global_dfg_function_body_store.cppm) |
| Discovery and inference | [Pipeline](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/class_recovery_service.cppm) · [Packed flow](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_packed_value_flow.cppm) · [Bit mapping](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_bit_mapping.cppm) · [Constraints](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_type_constraints.cppm) · [Regular graph](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_regular_type_graph.cppm) |
| Identity and storage | [Manifest](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_source_manifest.cppm) · [Collision check](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_node_identity_collision_index.cppm) · [Codec](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_snapshot_codec.cppm) · [Store](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_snapshot_store.cppm) · [Quota](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_snapshot_quota_ledger.cppm) · [Spill](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/src/semantic_query_index_spill.cppm) |
| Runtime | [Adapters and catalog](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/runtime/program_analysis) · [Project session](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/runtime/project/project_session.cppm) · [RPC implementation](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/runtime/rpc/service/task_queue.cppm) · [API](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/runtime/rpc/API.md) · [Integration cases](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) |
| Machine fixtures | [Tests](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/tests) · [Generator](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/tests/global_dfg_report_generator.cppm) · [Reports](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/tests/reports) · [Simple recovery](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/global_dfg/tests/simple_class_recovery) |
| Semantic fixtures | [Tests](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/tests) · [Oracle](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/tests/class_recovery_fixture_oracle.cppm) · [DFG halves](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/tests/reports/global_dfg) · [PSM halves](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/tests/reports/semantic_model) · [Golden helper](https://github.com/Fleynaro/binary-recode/blob/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/tests/report_snapshots.cppm) · [Validator](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2/services/class-recovery/tests/mermaid_validation) |
