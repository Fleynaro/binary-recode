# ExternalMemoryNoWriteContractPreservesCurrentState

A function stores 0x5a6b7c8d to receiver field +0x10, calls an unavailable exact direct target, and reads the field again. The default semantic generation keeps the call as an open writer; an explicit provider-owned contract proves only that target performs no program-memory writes and lets the prior STORE remain current.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `external-memory-no-write-model-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 6 / 8 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 12 / 2 / 13 / 2 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `external_memory_no_write_reader` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## External memory no-write contracts

These exact-address contracts state only that the named direct target performs no program-memory writes. They do not resolve register clobbers, return values, exceptions, object lifetimes, or indirect/residual call targets.

| Contract | Target entry | Memory writes |
|---|---|---|
| `vendor-helper-no-memory-writes-v1` | `ram:0x82b000` | none |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `external_memory_no_write_reader` at `ram:0x82a000` | little-endian | unknown | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function external_memory_no_write_reader

Entry: `ram:0x82a000`; graph revision: 1; operations: 6; values: 8.

### Independent source-model oracle

```c
uint32_t read_after_no_memory_write(uint8_t *receiver) {
    *(uint32_t *)(receiver + 0x10) = 0x5a6b7c8d;
    vendor_helper();
    return *(uint32_t *)(receiver + 0x10);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82a000 | 0 | INT_ADD | unique:0x82a100:8 | register:0x8:8, const:0x10:8 |
| ram:0x82a001 | 0 | STORE | - | const:0x1:8, unique:0x82a100:8, const:0x5a6b7c8d:4 |
| ram:0x82a002 | 0 | CALL | - | const:0x82b000:8 |
| ram:0x82a003 | 0 | LOAD | unique:0x20:4 | const:0x1:8, unique:0x82a100:8 |
| ram:0x82a004 | 0 | COPY | register:0x0:4 | unique:0x20:4 |
| ram:0x82a005 | 0 | RETURN | - | register:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | write | 16 | no |
| 2 | 4 | 4 bytes | read | 16 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O7 (F0/V2), O8 (F0/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O7, O8 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / W | F0 |
| S1 | G1 | 1 | no | +0x10/4B / R | F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G1 | +0x10 / 4 bytes | `O3 (external_memory_no_write_reader / op4)` | must value `0x5a6b7c8d` | `O1 (external_memory_no_write_reader / op2)` = `O12 (external_memory_no_write_reader / V7)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x5a6b7c8d`) / must / guard `true` | C0 / `true` | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O9 (external_memory_no_write_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (external_memory_no_write_reader / op2)` |
| `O9 (external_memory_no_write_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (external_memory_no_write_reader / op2)` |
| `O6 (external_memory_no_write_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (external_memory_no_write_reader / op2)` |
| `O6 (external_memory_no_write_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (external_memory_no_write_reader / op2)` |
| `O9 (external_memory_no_write_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (external_memory_no_write_reader / op4)` |
| `O9 (external_memory_no_write_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (external_memory_no_write_reader / op4)` |
| `O6 (external_memory_no_write_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (external_memory_no_write_reader / op4)` |
| `O6 (external_memory_no_write_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (external_memory_no_write_reader / op4)` |
| `O6 (external_memory_no_write_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (external_memory_no_write_reader / op2)` |
| `O6 (external_memory_no_write_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (external_memory_no_write_reader / op4)` |
| `O13 (external_memory_no_write_reader / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (external_memory_no_write_reader / op3)` |
| `O9 (external_memory_no_write_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (external_memory_no_write_reader / op2)` |
| `O9 (external_memory_no_write_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (external_memory_no_write_reader / op2)` |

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
  O6["F0 / V1"]
  O7["F0 / V2"]
  O8["F0 / V3"]
  O9["F0 / V4"]
  O10["F0 / V5"]
  O11["F0 / V6"]
  O12["F0 / V7"]
  O9 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O9 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O6
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O7
  O6 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O7
  O7 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O4| O8
  O9 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O9 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O6
  O9 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O9 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O12 -->|exact bits / memory load / 0..32 to 0..32 / c0 / boundary O3| O7
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 3 |
| computed dependency | address calculation | O9 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O11 | unspecified | O7 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O6 | unspecified | O7 | unspecified | - | `true` | may | 3 |
| exact bits | exact identity | O7 | [0,32) | O8 | [0,32) | - | `true` | must | 4 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| exact bits | memory load | O12 | [0,32) | O7 | [0,32) | 0 | `true` | must | 3 |

## Independent machine oracle

### MUST

- Without a provider fact, the absent direct target keeps the post-call receiver-field read incomplete.
- The contracted model retains the exact earlier STORE as a complete MUST memory-state source.
- The contract is serialized with stable model identity and exported into the session's Global DFG memory overlay.

### MAY

- The target may still have register, return, exception, or object-lifetime effects outside this memory claim.

### MUST NOT

- The no-write fact closes indirect or unrelated target effects.
- A contract silently overrides an installed body at the same target address.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `external_memory_no_write_reader/O4` / G1 / context C0: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **call_target_unresolved** at `external_memory_no_write_reader/O3`: The call has an unresolved target alternative; known targets remain indexed separately.
