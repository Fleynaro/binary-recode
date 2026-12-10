# S3_13ExternalObjectDispatchShapeRemainsUnknown

An externally supplied object is read at +0x00, the resulting pointer is dereferenced at +0x08, and that second LOAD feeds CALLIND. The program contains no constructor, static table bytes, relocation, or installed callee, so the model must preserve the observed dispatch-shaped route while keeping every target family unknown.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s3-13-external-object-unknown-table-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 6 / 8 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 14 / 2 / 15 / 4 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fx_external_virtual_call` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fx_external_virtual_call` at `ram:0xe33000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function fx_external_virtual_call

Entry: `ram:0xe33000`; graph revision: 1; operations: 6; values: 8.

### Independent source-model oracle

```c
struct fx_ExternallyConstructed {
    unsigned long long vfptr; // observed +0x00 pointer-sized slot
    unsigned long long state; // not accessed in this fixture
};
void fx_external_virtual_call(fx_ExternallyConstructed *p) {
    unsigned long long vt = read64((unsigned long long)p + 0x00);
    unsigned long long target = read64(vt + 0x08);
    call_indirect_void(target, p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe33000 | 0 | INT_ADD | unique:0xe33100:8 | register:0x8:8, const:0x0:8 |
| ram:0xe33001 | 0 | LOAD | unique:0xe33110:8 | const:0x1:8, unique:0xe33100:8 |
| ram:0xe33002 | 0 | INT_ADD | unique:0xe33108:8 | unique:0xe33110:8, const:0x8:8 |
| ram:0xe33003 | 0 | LOAD | unique:0xe33118:8 | const:0x1:8, unique:0xe33108:8 |
| ram:0xe33004 | 0 | CALLIND | - | unique:0xe33118:8, register:0x8:8 |
| ram:0xe33005 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 0 | no |
| 2 | 4 | 8 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/8B / R / data pointer | F0 |
| S1 | G1 | 1 | yes | +0x8/8B / R / code pointer | F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O10 (fx_external_virtual_call / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |
| `O10 (fx_external_virtual_call / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |
| `O6 (fx_external_virtual_call / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |
| `O6 (fx_external_virtual_call / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |
| `O7 (fx_external_virtual_call / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (fx_external_virtual_call / op4)` |
| `O7 (fx_external_virtual_call / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (fx_external_virtual_call / op4)` |
| `O8 (fx_external_virtual_call / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (fx_external_virtual_call / op4)` |
| `O8 (fx_external_virtual_call / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (fx_external_virtual_call / op4)` |
| `O6 (fx_external_virtual_call / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |
| `O8 (fx_external_virtual_call / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (fx_external_virtual_call / op4)` |
| `O9 (fx_external_virtual_call / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (fx_external_virtual_call / op5)` |
| `O10 (fx_external_virtual_call / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |
| `O7 (fx_external_virtual_call / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (fx_external_virtual_call / op4)` |
| `O7 (fx_external_virtual_call / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |
| `O7 (fx_external_virtual_call / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_external_virtual_call / op2)` |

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
  O13["F0 / V8"]
  O10 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O9
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O9
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O10 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O12 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O7 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O13 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O12 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O8 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +0 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |

## Independent machine oracle

### MUST

- The raw graph contains the exact +0x00 object LOAD, +0x08 table-slot LOAD, and their dependency path into CALLIND.
- The caller target snapshot has no candidate entry and retains residual unknown.
- The semantic model records the +0x00 and +0x08 read observations and an unresolved CALLIND frontier.

### MAY

- The access pattern is compatible with virtual dispatch, but it may also describe another runtime callback table.

### MUST NOT

- A constructor, concrete vptr/table constant, virtual-table ABI schema, method entry, target family, or absence of virtual typing is inferred without machine evidence.

## Unresolved frontiers

- **static_dispatch_symbolic_input** at `fx_external_virtual_call/O5`: Static CALLIND evaluation found no concrete target and could not resolve every target-expression dependency. First unresolved value ID: 5.
- **call_target_unresolved** at `fx_external_virtual_call/O5`: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `fx_external_virtual_call/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `fx_external_virtual_call/O4` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
