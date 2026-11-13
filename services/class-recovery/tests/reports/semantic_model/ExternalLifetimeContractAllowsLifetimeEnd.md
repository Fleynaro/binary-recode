# ExternalLifetimeContractAllowsLifetimeEnd

The same external target has a complete summary that permits lifetime termination. The following field access receives a separate incomplete view and an explicit boundary frontier.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `external-lifetime-contract-may-end-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 9 / 12 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 20 / 2 / 15 / 4 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `external_lifetime_contract_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## External lifetime-effect contracts

These exact-address contracts resolve only whether a target may end an existing object's lifetime. They do not describe allocation, memory reads or writes, exceptions, or return values; those effects remain governed by their own machine evidence and unknown-effect rules.

| Contract | Target entry | May end any existing object lifetime |
|---|---|---|
| `external.reader.may-end-object-lifetime.v1` | `ram:0xf14000` | yes |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function external_lifetime_contract_reader

Entry: `ram:0xd54000`; graph revision: 1; operations: 9; values: 12.

### Independent source-model oracle

```c
struct fx_Object { unsigned int value; };
void inspect_external_call(fx_Object *p) {
    unsigned int before = p->value;
    external_call(p); // The external body is unavailable; only its narrow effect contract is supplied.
    unsigned int after = p->value;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd54000 | 0 | COPY | unique:0xd540f8:8 | register:0x8:8 |
| ram:0xd54000 | 1 | INT_ADD | unique:0xd54100:8 | unique:0xd540f8:8, const:0x20:8 |
| ram:0xd54000 | 2 | LOAD | unique:0xd54108:4 | const:0x1:8, unique:0xd54100:8 |
| ram:0xd54000 | 3 | COPY | unique:0xd5410c:4 | unique:0xd54108:4 |
| ram:0xd54000 | 4 | CALL | - | const:0xf14000:8, register:0x8:8 |
| ram:0xd54000 | 5 | INT_ADD | unique:0xd54110:8 | unique:0xd540f8:8, const:0x20:8 |
| ram:0xd54000 | 6 | LOAD | unique:0xd54118:4 | const:0x1:8, unique:0xd54110:8 |
| ram:0xd54000 | 7 | COPY | unique:0xd5411c:4 | unique:0xd54118:4 |
| ram:0xd54000 | 8 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  ENTRY_F0 -->|entry e1| B_F0_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 32 | no |
| 2 | 7 | 4 bytes | read | 32 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O9 (F0/V1), O16 (F0/V8) |
| 1 | O11 (F0/V3), O12 (F0/V4) |
| 2 | O14 (F0/V6), O15 (F0/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O16 | `copy.same-width.bits.v1` |
| 1 | O11, O12 | `copy.same-width.bits.v1` |
| 2 | O14, O15 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 1 | no | +0x20/4B / R | F0, F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O16 (external_lifetime_contract_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (external_lifetime_contract_reader / op3)` |
| `O16 (external_lifetime_contract_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (external_lifetime_contract_reader / op3)` |
| `O10 (external_lifetime_contract_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (external_lifetime_contract_reader / op3)` |
| `O10 (external_lifetime_contract_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (external_lifetime_contract_reader / op3)` |
| `O16 (external_lifetime_contract_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (external_lifetime_contract_reader / op7)` |
| `O16 (external_lifetime_contract_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (external_lifetime_contract_reader / op7)` |
| `O13 (external_lifetime_contract_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (external_lifetime_contract_reader / op7)` |
| `O13 (external_lifetime_contract_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (external_lifetime_contract_reader / op7)` |
| `O10 (external_lifetime_contract_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (external_lifetime_contract_reader / op3)` |
| `O13 (external_lifetime_contract_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (external_lifetime_contract_reader / op7)` |
| `O19 (external_lifetime_contract_reader / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (external_lifetime_contract_reader / op5)` |
| `O9 (external_lifetime_contract_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (external_lifetime_contract_reader / op1)` |
| `O9 (external_lifetime_contract_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (external_lifetime_contract_reader / op3)` |
| `O9 (external_lifetime_contract_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (external_lifetime_contract_reader / op3)` |
| `O16 (external_lifetime_contract_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (external_lifetime_contract_reader / op1)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O9["F0 / V1"]
  O10["F0 / V2"]
  O11["F0 / V3"]
  O12["F0 / V4"]
  O13["F0 / V5"]
  O14["F0 / V6"]
  O15["F0 / V7"]
  O16["F0 / V8"]
  O17["F0 / V9"]
  O18["F0 / V10"]
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O10
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O11
  O10 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O11
  O11 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O3| O12
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O14
  O14 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O15
  O16 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O10
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O10
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O10
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| exact bits | exact identity | O16 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O17 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O18 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O10 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O11 | [0,32) | O12 | [0,32) | - | `true` | must | 3 |
| computed dependency | address calculation | O9 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O17 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O18 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O14 | [0,32) | O15 | [0,32) | - | `true` | must | 7 |
| same object | exact identity | O16 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |

## Independent machine oracle

### MUST

- The call site starts a possible lifetime boundary and the later +0x20 read belongs to a new view.

### MAY

- The second view may refer to replacement storage at the same runtime address.

### MUST NOT

- The address reuse proves the pre-call and post-call observations belong to one live object.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `external_lifetime_contract_reader/O7` / G1 / context C0: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **call_target_unresolved** at `external_lifetime_contract_reader/O5`: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `external_lifetime_contract_reader/O3` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `external_lifetime_contract_reader/O7` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
