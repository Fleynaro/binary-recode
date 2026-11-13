# S3_6VtableSlotOffsetDoesNotBecomeInstanceField

The indirect dispatcher reads an instance vptr, follows its table pointer to a code slot at +0x20, and calls the resolved method. The method separately reads the instance payload at +0x20. Equal numeric displacements must retain different physical owners and data-versus-code pointer roles.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.6_vtable_slot_offset_vs_instance_field` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 2 / 11 / 16 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 25 / 4 / 22 / 3 |
| Source instructions / exact encodings / observed bytes | 11 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `table_slot_offset_collision_method` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `table_slot_offset_collision_dispatcher` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-ee675a3013498f88...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-94c9ba37f1841b61...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-889edb8d58c3e9ea...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 80 B / 2 / 2 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xd52000 (absolute fallback)` | 40 B | `gdf-machine-data-region-sha256-v1-807b31427eb90019...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4d2ecda399946f6d...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd52100 (absolute fallback)` | 40 B | `gdf-machine-data-region-sha256-v1-2c34ce1df23b838c...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-978c6d885c8a2c46...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xd52000 (absolute fallback)` | 8 B | absolute | `ram:0xd52100 (absolute fallback)` | 0 |
| `ram:0xd52120 (absolute fallback)` | 8 B | absolute | `ram:0xd50100 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `table_slot_offset_collision_method` at `ram:0xd50100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `table_slot_offset_collision_dispatcher` at `ram:0xd50000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O5 | table_slot_offset_collision_method | `ram:0xd50100` | 3 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O1 | F1/O5 | `ram:0xd52000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:72e705d91c42...` | absolute relocation |
| F1/O3 | F1/O5 | `ram:0xd52120` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:90163fafe49d...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O5"])
  STATIC_FLOW_0_13["table_slot_offset_collision_dispatcher/O1 / LOAD"]
  STATIC_FLOW_0_14["table_slot_offset_collision_dispatcher/O2 / INT_ADD"]
  STATIC_FLOW_0_13 -->|SSA dependency / must| STATIC_FLOW_0_14
  STATIC_FLOW_0_14["table_slot_offset_collision_dispatcher/O2 / INT_ADD"]
  STATIC_FLOW_0_15["table_slot_offset_collision_dispatcher/O3 / LOAD"]
  STATIC_FLOW_0_14 -->|SSA dependency / must| STATIC_FLOW_0_15
  STATIC_FLOW_0_15["table_slot_offset_collision_dispatcher/O3 / LOAD"]
  STATIC_FLOW_0_17["table_slot_offset_collision_dispatcher/O5 / CALLIND"]
  STATIC_FLOW_0_15 -->|indirect target / must| STATIC_FLOW_0_17
  STATIC_READ_0_0["ram:0xd52000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_13
  STATIC_READ_0_1["ram:0xd52120 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_15
  STATIC_TARGET_0_0(["ram:0xd50100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function table_slot_offset_collision_dispatcher

Entry: `ram:0xd50000`; graph revision: 1; operations: 6; values: 8.

### Independent source-model oracle

```c
struct InstanceImage { void **vptr; unsigned char reserved[0x18]; unsigned int payload_0x20; };
struct TableImage { unsigned long long unused[4]; unsigned int (*method_0x20)(struct InstanceImage *); };
void dispatch(struct InstanceImage *instance) {
    ((TableImage *)instance->vptr)->method_0x20(instance);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50000 | 0 | LOAD | unique:0xd50100:8 | const:0x1:8, const:0xd52000:8 |
| ram:0xd50001 | 0 | INT_ADD | unique:0xd50108:8 | unique:0xd50100:8, const:0x20:8 |
| ram:0xd50002 | 0 | LOAD | unique:0xd50110:8 | const:0x1:8, unique:0xd50108:8 |
| ram:0xd50003 | 0 | COPY | register:0x8:8 | const:0xd52000:8 |
| ram:0xd50004 | 0 | CALLIND | - | unique:0xd50110:8 |
| ram:0xd50005 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |
| 2 | 3 | 8 bytes | read | 32 | no |

## Function table_slot_offset_collision_method

Entry: `ram:0xd50100`; graph revision: 2; operations: 5; values: 8.

### Independent source-model oracle

```c
unsigned int read_payload(struct InstanceImage *instance) {
    return instance->payload_0x20;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50100 | 0 | INT_ADD | unique:0xd50200:8 | register:0x8:8, const:0x20:8 |
| ram:0xd50101 | 0 | LOAD | unique:0xd50208:4 | const:0x1:8, unique:0xd50200:8 |
| ram:0xd50102 | 0 | INT_ZEXT | unique:0xd50210:8 | unique:0xd50208:4 |
| ram:0xd50103 | 0 | COPY | register:0x0:8 | unique:0xd50210:8 |
| ram:0xd50104 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  ENTRY_F1 -->|entry e1| B_F1_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O7 (F0/V3), O8 (F0/V4) |
| 1 | O22 (F1/V4), O24 (F1/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O7, O8 | `copy.same-width.bits.v1` |
| 1 | O22, O24 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O4 / delta 0 |
| G2 | 32 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x20/4B / R / integer | F0 |
| S1 | G1 | 2 | yes | +0x0/8B / R / data pointer<br>+0x20/4B / R / integer | F1, F3 |
| S2 | G2 | 1 | yes | +0x20/8B / R / code pointer | F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0xd52000 | - | must |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O9 (table_slot_offset_collision_method / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (table_slot_offset_collision_method / op2)` |
| `O9 (table_slot_offset_collision_method / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (table_slot_offset_collision_method / op2)` |
| `O5 (table_slot_offset_collision_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (table_slot_offset_collision_method / op2)` |
| `O5 (table_slot_offset_collision_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (table_slot_offset_collision_method / op2)` |
| `O19 (table_slot_offset_collision_dispatcher / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (table_slot_offset_collision_dispatcher / op3)` |
| `O19 (table_slot_offset_collision_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (table_slot_offset_collision_dispatcher / op3)` |
| `O20 (table_slot_offset_collision_dispatcher / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (table_slot_offset_collision_dispatcher / op3)` |
| `O20 (table_slot_offset_collision_dispatcher / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (table_slot_offset_collision_dispatcher / op3)` |
| `O7 (table_slot_offset_collision_method / V3)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O2 (table_slot_offset_collision_method / op3)` |
| `O6 (table_slot_offset_collision_method / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (table_slot_offset_collision_method / op3)` |
| `O5 (table_slot_offset_collision_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (table_slot_offset_collision_method / op2)` |
| `O20 (table_slot_offset_collision_dispatcher / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (table_slot_offset_collision_dispatcher / op3)` |
| `O21 (table_slot_offset_collision_dispatcher / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17 (table_slot_offset_collision_dispatcher / op5)` |
| `O22 (table_slot_offset_collision_dispatcher / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-4370e57acd06e85510ae32b6b519c27c29d66dea4bca5245f869e45067b1d39a,op=5) && (true)` | `O17 (table_slot_offset_collision_dispatcher / op5)` |
| `O9 (table_slot_offset_collision_method / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (table_slot_offset_collision_method / op2)` |
| `O19 (table_slot_offset_collision_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (table_slot_offset_collision_dispatcher / op3)` |
| `O24 (table_slot_offset_collision_dispatcher / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-4370e57acd06e85510ae32b6b519c27c29d66dea4bca5245f869e45067b1d39a,op=5) && (true)` | `O16 (table_slot_offset_collision_dispatcher / op4)` |
| `O22 (table_slot_offset_collision_dispatcher / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-4370e57acd06e85510ae32b6b519c27c29d66dea4bca5245f869e45067b1d39a,op=5) && (true)` | `O17 (table_slot_offset_collision_dispatcher / op5)` |
| `O24 (table_slot_offset_collision_dispatcher / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-4370e57acd06e85510ae32b6b519c27c29d66dea4bca5245f869e45067b1d39a,op=5) && (true)` | `O16 (table_slot_offset_collision_dispatcher / op4)` |
| `O8 (table_slot_offset_collision_method / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O3 (table_slot_offset_collision_method / op4)` |
| `O19 (table_slot_offset_collision_dispatcher / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O13 (table_slot_offset_collision_dispatcher / op1)` |
| `O19 (table_slot_offset_collision_dispatcher / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O13 (table_slot_offset_collision_dispatcher / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / table_slot_offset_collision_method / G0 +0x20 / 4 bytes / operation table_slot_offset_collision_method O2 / constant address / original guard C0 `true` | field #3 / table_slot_offset_collision_dispatcher / G1 +0x20 / 4 bytes (delta +0x0, may; constant address; context C5: true) | table_slot_offset_collision_dispatcher O4 -> table_slot_offset_collision_method O5 | C2 / table_slot_offset_collision_dispatcher / `callsite(psm-function-sha256-v1-4370e57acd06e85510ae32b6b519c27c29d66dea4bca5245f869e45067b1d39a,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O9 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C5 | C0 | table_slot_offset_collision_method / F0 | `true` |
| C5 | C2 | table_slot_offset_collision_dispatcher / F1 | `callsite(psm-function-sha256-v1-4370e57acd06e85510ae32b6b519c27c29d66dea4bca5245f869e45067b1d39a,op=5) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O5["F0 / V1"]
  O6["F0 / V2"]
  O7["F0 / V3"]
  O8["F0 / V4"]
  O9["F0 / V5"]
  O10["F0 / V6"]
  O11["F0 / V7"]
  O19["F1 / V1"]
  O20["F1 / V2"]
  O21["F1 / V3"]
  O22["F1 / V4"]
  O23["F1 / V5"]
  O24["F1 / V6"]
  O25["F1 / V7"]
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O19 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O20
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O6
  O5 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O6
  O6 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O2| O7
  O7 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O8
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O19
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O19
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O21
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O21
  O24 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O16| O22
  O22 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O17| O9
  O22 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O17| O9
  O24 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O16| O22
  O22 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O17| O9
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O19 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O20
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O19 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O20
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O19 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O20
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O19 | unspecified | O20 | unspecified | 1 | `true` | must | 15 |
| computed dependency | address calculation | O9 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O10 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O11 | unspecified | O6 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O5 | unspecified | O6 | unspecified | - | `true` | may | 1 |
| computed dependency | zero extension | O6 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O7 | [0,64) | O8 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O23 | unspecified | O19 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O24 | unspecified | O19 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O19 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O25 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O23 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O20 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| exact bits | exact identity | O24 | [0,64) | O22 | [0,64) | - | `true` | must | 16 |
| call argument | call argument transfer | O22 | [0,64) | O9 | [0,64) | 2 | `true` | may | 17 |
| exact bits | call argument transfer | O22 | [0,64) | O9 | [0,64) | 2 | `true` | may | 17 |
| same object | exact identity | O24 | [0,64) | O22 | [0,64) | - | `true` | must | 16 |
| same object | call argument transfer | O22 | [0,64) | O9 | [0,64) | 2 | `true` | may | 17 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O19 | unspecified | O20 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O19 | unspecified | O20 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O19 | unspecified | O20 | unspecified | 1 | `true` | must | 14 |

## Independent machine oracle

### MUST

- The vptr LOAD reads the instance image at +0x00 and resolves its relocation to the data table.
- The +0x20 table LOAD resolves the exact method code relocation and is the sole CALLIND target candidate.
- The method's +0x20/4 payload LOAD remains owned by the instance view, separate from the table slot.
- The vptr/table address values, code-slot contents, and method RCX receiver retain their distinct machine-use roles.

### MAY

- The exact image candidate does not close the runtime CALLIND set.

### MUST NOT

- The table's +0x20 displacement is an instance payload field.
- The code-slot contents are a data pointer or instance base.
- A source-language C++ virtual class is proven from the image shape alone.

## Unresolved frontiers

- **call_target_residual_unknown** at `table_slot_offset_collision_dispatcher/O5` / context C2: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `table_slot_offset_collision_dispatcher/O1` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `table_slot_offset_collision_dispatcher/O3` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
