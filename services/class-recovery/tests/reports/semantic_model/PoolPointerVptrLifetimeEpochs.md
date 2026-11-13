# PoolPointerVptrLifetimeEpochs

A runtime pool index selects one 0x20-byte slot. The machine code installs a Vehicle vptr and dispatches, then crosses an unresolved possible lifetime boundary before installing a Ped vptr at the same indexed storage. The semantic model keeps affine slot membership, exact dispatch provenance, and distinct occupant views without turning address reuse into SameObject or SameType evidence.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `pool-slot-vptr-lifetime-epochs-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 29 / 40 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 10 / 8 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 82 / 12 / 89 / 14 |
| Source instructions / exact encodings / observed bytes | 29 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `ped_pool_slot_reader` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `pool_slot_lifetime_dispatcher` | 0 / 21 | 0 B | partial | `unavailable` | 0 |
| `vehicle_pool_slot_reader` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-4c79c92f9a704008...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-cebe96cf4ba201a0...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-9f76090f7ba6adcc...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 32 B / 2 / 2 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x8e0000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8e0100 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8e0008 (absolute fallback)` | 8 B | absolute | `ram:0xd67100 (absolute fallback)` | 0 |
| `ram:0x8e0108 (absolute fallback)` | 8 B | absolute | `ram:0xd67200 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `ped_pool_slot_reader` at `ram:0xd67200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `pool_slot_lifetime_dispatcher` at `ram:0xd67000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `vehicle_pool_slot_reader` at `ram:0xd67100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| pool_slot_lifetime_dispatcher | `ram:0x8e0000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| pool_slot_lifetime_dispatcher | `ram:0x8e0100` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| pool_slot_lifetime_dispatcher | `ram:0x8e0008` | 8 bytes | absolute | `ram:0xd67100` | 0 |
| pool_slot_lifetime_dispatcher | `ram:0x8e0108` | 8 bytes | absolute | `ram:0xd67200` | 0 |

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O7 | vehicle_pool_slot_reader | `ram:0xd67100` | 6 | yes | no |
| F1/O16 | ped_pool_slot_reader | `ram:0xd67200` | 6 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O5 | F1/O7 | `ram:0x8e0008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:8343d4863a44...` | absolute relocation |
| F1/O14 | F1/O16 | `ram:0x8e0108` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:c927f151095a...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O7"])
  STATIC_FLOW_0_11["pool_slot_lifetime_dispatcher/O1 / PTRADD"]
  STATIC_FLOW_0_13["pool_slot_lifetime_dispatcher/O3 / LOAD"]
  STATIC_FLOW_0_11 -->|SSA dependency / must| STATIC_FLOW_0_13
  STATIC_FLOW_0_12["pool_slot_lifetime_dispatcher/O2 / STORE"]
  STATIC_FLOW_0_13["pool_slot_lifetime_dispatcher/O3 / LOAD"]
  STATIC_FLOW_0_12 -->|reaching STORE to LOAD / must| STATIC_FLOW_0_13
  STATIC_FLOW_0_13["pool_slot_lifetime_dispatcher/O3 / LOAD"]
  STATIC_FLOW_0_14["pool_slot_lifetime_dispatcher/O4 / INT_ADD"]
  STATIC_FLOW_0_13 -->|SSA dependency / must| STATIC_FLOW_0_14
  STATIC_FLOW_0_12["pool_slot_lifetime_dispatcher/O2 / STORE"]
  STATIC_FLOW_0_15["pool_slot_lifetime_dispatcher/O5 / LOAD"]
  STATIC_FLOW_0_12 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_15
  STATIC_FLOW_0_14["pool_slot_lifetime_dispatcher/O4 / INT_ADD"]
  STATIC_FLOW_0_15["pool_slot_lifetime_dispatcher/O5 / LOAD"]
  STATIC_FLOW_0_14 -->|SSA dependency / must| STATIC_FLOW_0_15
  STATIC_FLOW_0_15["pool_slot_lifetime_dispatcher/O5 / LOAD"]
  STATIC_FLOW_0_17["pool_slot_lifetime_dispatcher/O7 / CALLIND"]
  STATIC_FLOW_0_15 -.->|indirect target / may| STATIC_FLOW_0_17
  STATIC_READ_0_0["ram:0x8e0008 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_15
  STATIC_TARGET_0_0(["ram:0xd67100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F1/O16"])
  STATIC_FLOW_1_11["pool_slot_lifetime_dispatcher/O1 / PTRADD"]
  STATIC_FLOW_1_22["pool_slot_lifetime_dispatcher/O12 / LOAD"]
  STATIC_FLOW_1_11 -->|SSA dependency / must| STATIC_FLOW_1_22
  STATIC_FLOW_1_21["pool_slot_lifetime_dispatcher/O11 / STORE"]
  STATIC_FLOW_1_22["pool_slot_lifetime_dispatcher/O12 / LOAD"]
  STATIC_FLOW_1_21 -->|reaching STORE to LOAD / must| STATIC_FLOW_1_22
  STATIC_FLOW_1_22["pool_slot_lifetime_dispatcher/O12 / LOAD"]
  STATIC_FLOW_1_23["pool_slot_lifetime_dispatcher/O13 / INT_ADD"]
  STATIC_FLOW_1_22 -->|SSA dependency / must| STATIC_FLOW_1_23
  STATIC_FLOW_1_21["pool_slot_lifetime_dispatcher/O11 / STORE"]
  STATIC_FLOW_1_24["pool_slot_lifetime_dispatcher/O14 / LOAD"]
  STATIC_FLOW_1_21 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_24
  STATIC_FLOW_1_23["pool_slot_lifetime_dispatcher/O13 / INT_ADD"]
  STATIC_FLOW_1_24["pool_slot_lifetime_dispatcher/O14 / LOAD"]
  STATIC_FLOW_1_23 -->|SSA dependency / must| STATIC_FLOW_1_24
  STATIC_FLOW_1_24["pool_slot_lifetime_dispatcher/O14 / LOAD"]
  STATIC_FLOW_1_26["pool_slot_lifetime_dispatcher/O16 / CALLIND"]
  STATIC_FLOW_1_24 -.->|indirect target / may| STATIC_FLOW_1_26
  STATIC_READ_1_0["ram:0x8e0108 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_24
  STATIC_TARGET_1_0(["ram:0xd67200"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function pool_slot_lifetime_dispatcher

Entry: `ram:0xd67000`; graph revision: 1; operations: 21; values: 26.

### Independent source-model oracle

```c
struct VehicleSlot { void **vptr; unsigned char reserved[0x10]; unsigned int vehicle_value; };
struct PedSlot { void **vptr; unsigned char reserved[0x14]; unsigned int ped_value; };
unsigned int inspect_pool(void *pool, unsigned int index) {
    unsigned char *slot = (unsigned char *)pool + index * 0x20;
    *(void ***)slot = Vehicle_vtable;
    ((VehicleSlot *)slot)->vptr[1](slot);
    unsigned vehicle_value = ((VehicleSlot *)slot)->vehicle_value;
    opaque_release(slot); // May end this occupant's lifetime.
    *(void ***)slot = Ped_vtable; // Same indexed storage, later lifetime.
    ((PedSlot *)slot)->vptr[1](slot);
    unsigned ped_value = ((PedSlot *)slot)->ped_value;
    return vehicle_value + ped_value;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd67000 | 0 | PTRADD | unique:0xd67100:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0xd67001 | 0 | STORE | - | const:0x1:8, unique:0xd67100:8, const:0x8e0000:8 |
| ram:0xd67002 | 0 | LOAD | unique:0xd67108:8 | const:0x1:8, unique:0xd67100:8 |
| ram:0xd67003 | 0 | INT_ADD | unique:0xd67110:8 | unique:0xd67108:8, const:0x8:8 |
| ram:0xd67004 | 0 | LOAD | unique:0xd67118:8 | const:0x1:8, unique:0xd67110:8 |
| ram:0xd67005 | 0 | COPY | register:0x8:8 | unique:0xd67100:8 |
| ram:0xd67006 | 0 | CALLIND | - | unique:0xd67118:8 |
| ram:0xd67007 | 0 | INT_ADD | unique:0xd67120:8 | unique:0xd67100:8, const:0x18:8 |
| ram:0xd67008 | 0 | LOAD | unique:0xd67128:4 | const:0x1:8, unique:0xd67120:8 |
| ram:0xd67009 | 0 | CALL | - | const:0xf16700:8, unique:0xd67100:8 |
| ram:0xd6700a | 0 | STORE | - | const:0x1:8, unique:0xd67100:8, const:0x8e0100:8 |
| ram:0xd6700b | 0 | LOAD | unique:0xd67130:8 | const:0x1:8, unique:0xd67100:8 |
| ram:0xd6700c | 0 | INT_ADD | unique:0xd67138:8 | unique:0xd67130:8, const:0x8:8 |
| ram:0xd6700d | 0 | LOAD | unique:0xd67140:8 | const:0x1:8, unique:0xd67138:8 |
| ram:0xd6700e | 0 | COPY | register:0x8:8 | unique:0xd67100:8 |
| ram:0xd6700f | 0 | CALLIND | - | unique:0xd67140:8 |
| ram:0xd67010 | 0 | INT_ADD | unique:0xd67148:8 | unique:0xd67100:8, const:0x1c:8 |
| ram:0xd67011 | 0 | LOAD | unique:0xd67150:4 | const:0x1:8, unique:0xd67148:8 |
| ram:0xd67012 | 0 | INT_ADD | unique:0xd67158:4 | unique:0xd67128:4, unique:0xd67150:4 |
| ram:0xd67013 | 0 | COPY | register:0x0:4 | unique:0xd67158:4 |
| ram:0xd67014 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
  B_F0_3 -->|e4 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | write | 0 | no |
| 2 | 3 | 8 bytes | read | 0 | no |
| 3 | 5 | 8 bytes | read | 8 | no |
| 4 | 9 | 4 bytes | read | 24 | yes |
| 5 | 11 | 8 bytes | write | 0 | yes |
| 6 | 12 | 8 bytes | read | 0 | yes |
| 7 | 14 | 8 bytes | read | 8 | yes |
| 8 | 18 | 4 bytes | read | 28 | yes |

## Function vehicle_pool_slot_reader

Entry: `ram:0xd67100`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned vehicle_query(VehicleSlot *self) { return self->vehicle_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd67100 | 0 | INT_ADD | unique:0xd67200:8 | register:0x8:8, const:0x18:8 |
| ram:0xd67101 | 0 | LOAD | unique:0xd67208:4 | const:0x1:8, unique:0xd67200:8 |
| ram:0xd67102 | 0 | COPY | register:0x0:4 | unique:0xd67208:4 |
| ram:0xd67103 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 24 | no |

## Function ped_pool_slot_reader

Entry: `ram:0xd67200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned ped_query(PedSlot *self) { return self->ped_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd67200 | 0 | INT_ADD | unique:0xd67300:8 | register:0x8:8, const:0x1c:8 |
| ram:0xd67201 | 0 | LOAD | unique:0xd67308:4 | const:0x1:8, unique:0xd67300:8 |
| ram:0xd67202 | 0 | COPY | register:0x0:4 | unique:0xd67308:4 |
| ram:0xd67203 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  ENTRY_F2 -->|entry e1| B_F2_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 28 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O32 (F1/V1), O36 (F1/V5), O42 (F1/V11) |
| 2 | O45 (F1/V14), O46 (F1/V15) |
| 3 | O63 (F2/V2), O64 (F2/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O32, O36, O42 | `copy.same-width.bits.v1` |
| 2 | O45, O46 | `copy.same-width.bits.v1` |
| 3 | O63, O64 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 28 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access | O48 * 32 | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access | O48 * 32 | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 24 | 4 bytes | whole access | O48 * 32 | read | unknown (no typed use) | `true` | may | prior row #9 / original machine field #9 / source guard context C2 `true` via call O7 / actual O5 / delta 0 |
| G2 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 24 | 4 bytes | whole access | O48 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access | O48 * 32 | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access | O48 * 32 | write | unknown (no typed use) | `true` | must | machine observation |
| G4 | 28 | 4 bytes | whole access | O48 * 32 | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O16 / actual O11 / delta 0 |
| G5 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G6 | 28 | 4 bytes | whole access | O48 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G7 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x1c/4B / R | F0 |
| S1 | G1 | 2 | yes | +0x0/8B strides{32} / RW / data pointer<br>+0x18/4B strides{32} / R | F1, F2, F11 |
| S2 | G2, G5 | 1 | yes | +0x8/8B / R / code pointer | F3, F7 |
| S3 | G3 | 1 | no | +0x18/4B strides{32} / R / integer | F4 |
| S4 | G4 | 2 | no | +0x0/8B strides{32} / RW / data pointer<br>+0x1c/4B strides{32} / R | F5, F6, F10 |
| S5 | G6 | 1 | no | +0x1c/4B strides{32} / R / integer | F8 |
| S6 | G7 | 1 | yes | +0x18/4B / R | F9 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |
| G14 | unknown origin | - | - | unknown |
| G15 | unknown origin | - | - | unknown |
| G16 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (ped_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (ped_pool_slot_reader / op2)` |
| `O7 (ped_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (ped_pool_slot_reader / op2)` |
| `O4 (ped_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (ped_pool_slot_reader / op2)` |
| `O4 (ped_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (ped_pool_slot_reader / op2)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (pool_slot_lifetime_dispatcher / op2)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (pool_slot_lifetime_dispatcher / op2)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (pool_slot_lifetime_dispatcher / op2)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (pool_slot_lifetime_dispatcher / op2)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (pool_slot_lifetime_dispatcher / op3)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (pool_slot_lifetime_dispatcher / op3)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (pool_slot_lifetime_dispatcher / op3)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (pool_slot_lifetime_dispatcher / op3)` |
| `O33 (pool_slot_lifetime_dispatcher / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (pool_slot_lifetime_dispatcher / op5)` |
| `O33 (pool_slot_lifetime_dispatcher / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (pool_slot_lifetime_dispatcher / op5)` |
| `O34 (pool_slot_lifetime_dispatcher / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (pool_slot_lifetime_dispatcher / op5)` |
| `O34 (pool_slot_lifetime_dispatcher / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (pool_slot_lifetime_dispatcher / op5)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O19 (pool_slot_lifetime_dispatcher / op9)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O19 (pool_slot_lifetime_dispatcher / op9)` |
| `O37 (pool_slot_lifetime_dispatcher / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O19 (pool_slot_lifetime_dispatcher / op9)` |
| `O37 (pool_slot_lifetime_dispatcher / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O19 (pool_slot_lifetime_dispatcher / op9)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O21 (pool_slot_lifetime_dispatcher / op11)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O21 (pool_slot_lifetime_dispatcher / op11)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O21 (pool_slot_lifetime_dispatcher / op11)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O21 (pool_slot_lifetime_dispatcher / op11)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (pool_slot_lifetime_dispatcher / op12)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (pool_slot_lifetime_dispatcher / op12)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (pool_slot_lifetime_dispatcher / op12)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (pool_slot_lifetime_dispatcher / op12)` |
| `O39 (pool_slot_lifetime_dispatcher / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (pool_slot_lifetime_dispatcher / op14)` |
| `O39 (pool_slot_lifetime_dispatcher / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (pool_slot_lifetime_dispatcher / op14)` |
| `O40 (pool_slot_lifetime_dispatcher / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (pool_slot_lifetime_dispatcher / op14)` |
| `O40 (pool_slot_lifetime_dispatcher / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (pool_slot_lifetime_dispatcher / op14)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O28 (pool_slot_lifetime_dispatcher / op18)` |
| `O47 (pool_slot_lifetime_dispatcher / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O28 (pool_slot_lifetime_dispatcher / op18)` |
| `O43 (pool_slot_lifetime_dispatcher / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O28 (pool_slot_lifetime_dispatcher / op18)` |
| `O43 (pool_slot_lifetime_dispatcher / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O28 (pool_slot_lifetime_dispatcher / op18)` |
| `O65 (vehicle_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O59 (vehicle_pool_slot_reader / op2)` |
| `O65 (vehicle_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O59 (vehicle_pool_slot_reader / op2)` |
| `O62 (vehicle_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O59 (vehicle_pool_slot_reader / op2)` |
| `O62 (vehicle_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O59 (vehicle_pool_slot_reader / op2)` |
| `O45 (pool_slot_lifetime_dispatcher / V14)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O29 (pool_slot_lifetime_dispatcher / op19)` |
| `O38 (pool_slot_lifetime_dispatcher / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O29 (pool_slot_lifetime_dispatcher / op19)` |
| `O44 (pool_slot_lifetime_dispatcher / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O29 (pool_slot_lifetime_dispatcher / op19)` |
| `O4 (ped_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (ped_pool_slot_reader / op2)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O12 (pool_slot_lifetime_dispatcher / op2)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (pool_slot_lifetime_dispatcher / op3)` |
| `O34 (pool_slot_lifetime_dispatcher / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (pool_slot_lifetime_dispatcher / op5)` |
| `O37 (pool_slot_lifetime_dispatcher / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O19 (pool_slot_lifetime_dispatcher / op9)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O21 (pool_slot_lifetime_dispatcher / op11)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O22 (pool_slot_lifetime_dispatcher / op12)` |
| `O40 (pool_slot_lifetime_dispatcher / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (pool_slot_lifetime_dispatcher / op14)` |
| `O43 (pool_slot_lifetime_dispatcher / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O28 (pool_slot_lifetime_dispatcher / op18)` |
| `O35 (pool_slot_lifetime_dispatcher / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17 (pool_slot_lifetime_dispatcher / op7)` |
| `O54 (pool_slot_lifetime_dispatcher / V23)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O20 (pool_slot_lifetime_dispatcher / op10)` |
| `O41 (pool_slot_lifetime_dispatcher / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O26 (pool_slot_lifetime_dispatcher / op16)` |
| `O62 (vehicle_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O59 (vehicle_pool_slot_reader / op2)` |
| `O42 (pool_slot_lifetime_dispatcher / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O26 (pool_slot_lifetime_dispatcher / op16)` |
| `O36 (pool_slot_lifetime_dispatcher / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (pool_slot_lifetime_dispatcher / op6)` |
| `O42 (pool_slot_lifetime_dispatcher / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O25 (pool_slot_lifetime_dispatcher / op15)` |
| `O36 (pool_slot_lifetime_dispatcher / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O17 (pool_slot_lifetime_dispatcher / op7)` |
| `O7 (ped_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (ped_pool_slot_reader / op2)` |
| `O33 (pool_slot_lifetime_dispatcher / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (pool_slot_lifetime_dispatcher / op5)` |
| `O39 (pool_slot_lifetime_dispatcher / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (pool_slot_lifetime_dispatcher / op14)` |
| `O65 (vehicle_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O59 (vehicle_pool_slot_reader / op2)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O25 (pool_slot_lifetime_dispatcher / op15)` |
| `O65 (vehicle_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O17 (pool_slot_lifetime_dispatcher / op7)` |
| `O7 (ped_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O26 (pool_slot_lifetime_dispatcher / op16)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O16 (pool_slot_lifetime_dispatcher / op6)` |
| `O42 (pool_slot_lifetime_dispatcher / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O26 (pool_slot_lifetime_dispatcher / op16)` |
| `O36 (pool_slot_lifetime_dispatcher / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O17 (pool_slot_lifetime_dispatcher / op7)` |
| `O62 (vehicle_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O59 (vehicle_pool_slot_reader / op2)` |
| `O4 (ped_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (ped_pool_slot_reader / op2)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O25 (pool_slot_lifetime_dispatcher / op15)` |
| `O32 (pool_slot_lifetime_dispatcher / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O16 (pool_slot_lifetime_dispatcher / op6)` |
| `O46 (pool_slot_lifetime_dispatcher / V15)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O30 (pool_slot_lifetime_dispatcher / op20)` |
| `O4 (ped_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O0 (ped_pool_slot_reader / op1)` |
| `O7 (ped_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O0 (ped_pool_slot_reader / op1)` |
| `O37 (pool_slot_lifetime_dispatcher / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O18 (pool_slot_lifetime_dispatcher / op8)` |
| `O37 (pool_slot_lifetime_dispatcher / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O18 (pool_slot_lifetime_dispatcher / op8)` |
| `O43 (pool_slot_lifetime_dispatcher / V12)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O27 (pool_slot_lifetime_dispatcher / op17)` |
| `O43 (pool_slot_lifetime_dispatcher / V12)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O27 (pool_slot_lifetime_dispatcher / op17)` |
| `O62 (vehicle_pool_slot_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O58 (vehicle_pool_slot_reader / op1)` |
| `O65 (vehicle_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O58 (vehicle_pool_slot_reader / op1)` |
| `O7 (ped_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | `O0 (ped_pool_slot_reader / op1)` |
| `O65 (vehicle_pool_slot_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | `O58 (vehicle_pool_slot_reader / op1)` |
| `O33 (pool_slot_lifetime_dispatcher / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O13 (pool_slot_lifetime_dispatcher / op3)` |
| `O33 (pool_slot_lifetime_dispatcher / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O13 (pool_slot_lifetime_dispatcher / op3)` |
| `O39 (pool_slot_lifetime_dispatcher / V8)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O22 (pool_slot_lifetime_dispatcher / op12)` |
| `O39 (pool_slot_lifetime_dispatcher / V8)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O22 (pool_slot_lifetime_dispatcher / op12)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / ped_pool_slot_reader / G0 +0x1c / 4 bytes / operation ped_pool_slot_reader O2 / constant address / original guard C0 `true` | field #10 / pool_slot_lifetime_dispatcher / G4 +0x1c / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O48 (pool_slot_lifetime_dispatcher / V17)) * +0x20 bytes; context C11: true) | pool_slot_lifetime_dispatcher O11 -> ped_pool_slot_reader O4 | C4 / pool_slot_lifetime_dispatcher / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` |
| field #9 / local observation / vehicle_pool_slot_reader / G7 +0x18 / 4 bytes / operation vehicle_pool_slot_reader O2 / constant address / original guard C2 `true` | field #11 / pool_slot_lifetime_dispatcher / G1 +0x18 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O48 (pool_slot_lifetime_dispatcher / V17)) * +0x20 bytes; context C12: true) | pool_slot_lifetime_dispatcher O5 -> vehicle_pool_slot_reader O4 | C3 / pool_slot_lifetime_dispatcher / `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O65 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O7 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C11 | C0 | ped_pool_slot_reader / F0 | `true` |
| C11 | C4 | pool_slot_lifetime_dispatcher / F1 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` |
| C12 | C2 | vehicle_pool_slot_reader / F2 | `true` |
| C12 | C3 | pool_slot_lifetime_dispatcher / F1 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O9["F0 / V6"]
  O32["F1 / V1"]
  O33["F1 / V2"]
  O34["F1 / V3"]
  O35["F1 / V4"]
  O36["F1 / V5"]
  O37["F1 / V6"]
  O38["F1 / V7"]
  O39["F1 / V8"]
  O40["F1 / V9"]
  O41["F1 / V10"]
  O42["F1 / V11"]
  O43["F1 / V12"]
  O44["F1 / V13"]
  O45["F1 / V14"]
  O46["F1 / V15"]
  O47["F1 / V16"]
  O48["F1 / V17"]
  O49["F1 / V18"]
  O50["F1 / V19"]
  O52["F1 / V21"]
  O53["F1 / V22"]
  O56["F1 / V25"]
  O62["F2 / V1"]
  O63["F2 / V2"]
  O64["F2 / V3"]
  O65["F2 / V4"]
  O66["F2 / V5"]
  O67["F2 / V6"]
  O7 -->|address expression / delta +28 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O33 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O34
  O32 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O37
  O39 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O40
  O32 -->|address expression / delta +28 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O43
  O65 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O59| O62
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O2| O6
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O32
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O32
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O32
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O33
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O33
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O34
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O34
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O35
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O35
  O32 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O16| O36
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O37
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O37
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O19| O38
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O19| O38
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O39
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O39
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O40
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O40
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O41
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O41
  O32 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O25| O42
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O43
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O43
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O44
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O44
  O38 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O29| O45
  O44 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O29| O45
  O45 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O30| O46
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O62
  O66 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O62
  O67 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O63
  O62 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O63
  O63 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O60| O64
  O36 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O65
  O36 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O65
  O42 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O26| O7
  O42 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O26| O7
  O32 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O16| O36
  O32 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O25| O42
  O36 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O65
  O42 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O26| O7
  O7 -->|subobject / delta +28 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O33 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O34
  O32 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O37
  O39 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O40
  O32 -->|subobject / delta +28 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O43
  O65 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O59| O62
  O7 -->|address expression / delta +28 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|address expression / delta +28 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O33 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O34
  O32 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O37
  O32 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O37
  O32 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O18| O37
  O39 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O40
  O32 -->|address expression / delta +28 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O43
  O32 -.->|address expression / delta +28 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O43
  O32 -.->|address expression / delta +28 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O43
  O65 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O58| O62
  O65 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O58| O62
  O7 -->|subobject / delta +28 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|subobject / delta +28 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O33 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O34
  O32 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O37
  O32 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O37
  O32 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O18| O37
  O39 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O40
  O32 -->|subobject / delta +28 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O43
  O32 -.->|subobject / delta +28 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O43
  O32 -.->|subobject / delta +28 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O43
  O65 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O58| O62
  O65 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O58| O62
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +28 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 1 | `true` | must | 19 |
| address expression / delta +8 bytes | address calculation | O39 | unspecified | O40 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 1 | `true` | must | 28 |
| address expression / delta +24 bytes | address calculation | O65 | unspecified | O62 | unspecified | 2 | `true` | must | 59 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,32) | O6 | [0,32) | - | `true` | must | 2 |
| computed dependency | address calculation | O47 | unspecified | O32 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O48 | unspecified | O32 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O49 | unspecified | O32 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O50 | unspecified | O33 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O32 | unspecified | O33 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O33 | unspecified | O34 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O52 | unspecified | O34 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O50 | unspecified | O35 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O34 | unspecified | O35 | unspecified | - | `true` | may | 15 |
| exact bits | exact identity | O32 | [0,64) | O36 | [0,64) | - | `true` | must | 16 |
| computed dependency | address calculation | O32 | unspecified | O37 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O53 | unspecified | O37 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O50 | unspecified | O38 | unspecified | - | `true` | may | 19 |
| computed dependency | memory load | O37 | unspecified | O38 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O50 | unspecified | O39 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O32 | unspecified | O39 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O39 | unspecified | O40 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O52 | unspecified | O40 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O50 | unspecified | O41 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O40 | unspecified | O41 | unspecified | - | `true` | may | 24 |
| exact bits | exact identity | O32 | [0,64) | O42 | [0,64) | - | `true` | must | 25 |
| computed dependency | address calculation | O32 | unspecified | O43 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O56 | unspecified | O43 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O50 | unspecified | O44 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O43 | unspecified | O44 | unspecified | - | `true` | may | 28 |
| computed dependency | computed | O38 | unspecified | O45 | unspecified | - | `true` | may | 29 |
| computed dependency | computed | O44 | unspecified | O45 | unspecified | - | `true` | may | 29 |
| exact bits | exact identity | O45 | [0,32) | O46 | [0,32) | - | `true` | must | 30 |
| computed dependency | address calculation | O65 | unspecified | O62 | unspecified | - | `true` | may | 58 |
| computed dependency | address calculation | O66 | unspecified | O62 | unspecified | - | `true` | may | 58 |
| computed dependency | memory load | O67 | unspecified | O63 | unspecified | - | `true` | may | 59 |
| computed dependency | memory load | O62 | unspecified | O63 | unspecified | - | `true` | may | 59 |
| exact bits | exact identity | O63 | [0,32) | O64 | [0,32) | - | `true` | must | 60 |
| call argument | call argument transfer | O36 | [0,64) | O65 | [0,64) | 3 | `true` | may | 17 |
| exact bits | call argument transfer | O36 | [0,64) | O65 | [0,64) | 3 | `true` | may | 17 |
| call argument | call argument transfer | O42 | [0,64) | O7 | [0,64) | 4 | `true` | may | 26 |
| exact bits | call argument transfer | O42 | [0,64) | O7 | [0,64) | 4 | `true` | may | 26 |
| same object | exact identity | O32 | [0,64) | O36 | [0,64) | - | `true` | must | 16 |
| same object | exact identity | O32 | [0,64) | O42 | [0,64) | - | `true` | must | 25 |
| same object | call argument transfer | O36 | [0,64) | O65 | [0,64) | 3 | `true` | may | 17 |
| same object | call argument transfer | O42 | [0,64) | O7 | [0,64) | 4 | `true` | may | 26 |
| subobject / delta +28 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 15 |
| subobject / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 1 | `true` | must | 19 |
| subobject / delta +8 bytes | address calculation | O39 | unspecified | O40 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 1 | `true` | must | 28 |
| subobject / delta +24 bytes | address calculation | O65 | unspecified | O62 | unspecified | 2 | `true` | must | 59 |
| address expression / delta +28 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +28 bytes | address calculation | O7 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 14 |
| address expression / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 1 | `true` | must | 18 |
| address expression / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | may | 18 |
| address expression / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 4 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | may | 18 |
| address expression / delta +8 bytes | address calculation | O39 | unspecified | O40 | unspecified | 1 | `true` | must | 23 |
| address expression / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 1 | `true` | must | 27 |
| address expression / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | may | 27 |
| address expression / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 4 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | may | 27 |
| address expression / delta +24 bytes | address calculation | O65 | unspecified | O62 | unspecified | 2 | `true` | must | 58 |
| address expression / delta +24 bytes | address calculation | O65 | unspecified | O62 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | may | 58 |
| subobject / delta +28 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +28 bytes | address calculation | O7 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 1 | `true` | must | 18 |
| subobject / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | may | 18 |
| subobject / delta +24 bytes | address calculation | O32 | unspecified | O37 | unspecified | 4 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | may | 18 |
| subobject / delta +8 bytes | address calculation | O39 | unspecified | O40 | unspecified | 1 | `true` | must | 23 |
| subobject / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 1 | `true` | must | 27 |
| subobject / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | may | 27 |
| subobject / delta +28 bytes | address calculation | O32 | unspecified | O43 | unspecified | 4 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=16) && (true)` | may | 27 |
| subobject / delta +24 bytes | address calculation | O65 | unspecified | O62 | unspecified | 2 | `true` | must | 58 |
| subobject / delta +24 bytes | address calculation | O65 | unspecified | O62 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f3121772bd9ab01741904a8aa9d4f707d088c32d3ee4bdfa48997729a9d4af5,op=7) && (true)` | may | 58 |

## Independent machine oracle

### MUST

- PTRADD preserves the original 32-bit pool index with an exact 0x20-byte stride.
- The first indirect call resolves to the Vehicle method and the second resolves to the Ped method using their respective vptr STOREs and immutable vtable relocations; receiver transfers stay scoped to their individual callsite boundaries.
- The Vehicle +0x18 and Ped +0x1c field reads belong to separate object groups and carry the pool stride.

### MAY

- The release target is opaque, so it may end the current occupant's lifetime and leave the reused view incomplete even though the later vptr and method candidate are exact.

### MUST NOT

- The two occupants are the same live object, or the Vehicle and Ped interpretations have equal nominal types because they reuse one indexed address or share a layout prefix.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `pool_slot_lifetime_dispatcher/O9` / G3 / context C1: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `pool_slot_lifetime_dispatcher/O11` / G4 / context C1: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `pool_slot_lifetime_dispatcher/O18` / G6 / context C1: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **static_dispatch_symbolic_input** at `pool_slot_lifetime_dispatcher/O7` / context C3: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_symbolic_input** at `pool_slot_lifetime_dispatcher/O16` / context C4: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `pool_slot_lifetime_dispatcher/O7` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_unresolved** at `pool_slot_lifetime_dispatcher/O10`: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `pool_slot_lifetime_dispatcher/O16` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **unknown_memory_endianness** at `pool_slot_lifetime_dispatcher/O3` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `pool_slot_lifetime_dispatcher/O5` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `pool_slot_lifetime_dispatcher/O9` / G3 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_memory_endianness** at `pool_slot_lifetime_dispatcher/O12` / G4 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `pool_slot_lifetime_dispatcher/O14` / G5 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `pool_slot_lifetime_dispatcher/O18` / G6 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
