# S2_11DirectIndirectInlineFieldEquivalence

One Low P-code caller observes the same field layout through a direct helper, a vptr-backed indirect call, and an inline-expanded address calculation plus LOAD. The reads retain separate provenance while reporting the same +0x10/8-byte field shape; a declared but unused +0x18 member is intentionally absent from the recovered evidence.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S2.11_direct_indirect_inline_field_equivalence` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 20 / 29 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 5 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 48 / 7 / 39 / 5 |
| Source instructions / exact encodings / observed bytes | 20 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `lowering_indirect_body` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `lowering_sequence` | 0 / 12 | 0 B | partial | `unavailable` | 0 |
| `lowering_direct_body` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-e1ad190fa68c5bc6...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-6a309a5cb602c35d...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-c1892cf6fdeed6da...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 40 B / 2 / 2 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xd53000 (absolute fallback)` | 32 B | `gdf-machine-data-region-sha256-v1-35a84256f4bc6008...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-a99324f8fb53183f...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd53100 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xd53000 (absolute fallback)` | 8 B | absolute | `ram:0xd53100 (absolute fallback)` | 0 |
| `ram:0xd53100 (absolute fallback)` | 8 B | absolute | `ram:0xd52000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `lowering_indirect_body` at `ram:0xd52000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `lowering_sequence` at `ram:0xd50000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `lowering_direct_body` at `ram:0xd51000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| lowering_sequence | `ram:0xd53000` | 32 | `000000000000000000000000000000008877665544332211bebafecaefbeadde` | read-only, non-executable | little-endian |
| lowering_sequence | `ram:0xd53100` | 8 | `0000000000000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| lowering_sequence | `ram:0xd53000` | 8 bytes | absolute | `ram:0xd53100` | 0 |
| lowering_sequence | `ram:0xd53100` | 8 bytes | absolute | `ram:0xd52000` | 0 |

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O8 | lowering_indirect_body | `ram:0xd52000` | 3 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O4 | F1/O8 | `ram:0xd53000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:64b17b1b9f77...` | absolute relocation |
| F1/O6 | F1/O8 | `ram:0xd53100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:c330ba6214ec...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O8"])
  STATIC_FLOW_0_14["lowering_sequence/O4 / LOAD"]
  STATIC_FLOW_0_15["lowering_sequence/O5 / INT_ADD"]
  STATIC_FLOW_0_14 -->|SSA dependency / must| STATIC_FLOW_0_15
  STATIC_FLOW_0_15["lowering_sequence/O5 / INT_ADD"]
  STATIC_FLOW_0_16["lowering_sequence/O6 / LOAD"]
  STATIC_FLOW_0_15 -->|SSA dependency / must| STATIC_FLOW_0_16
  STATIC_FLOW_0_16["lowering_sequence/O6 / LOAD"]
  STATIC_FLOW_0_18["lowering_sequence/O8 / CALLIND"]
  STATIC_FLOW_0_16 -.->|indirect target / may| STATIC_FLOW_0_18
  STATIC_READ_0_0["ram:0xd53000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_14
  STATIC_READ_0_1["ram:0xd53100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_16
  STATIC_TARGET_0_0(["ram:0xd52000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function lowering_sequence

Entry: `ram:0xd50000`; graph revision: 1; operations: 12; values: 15.

### Independent source-model oracle

```c
struct fx_Record {
    void **dispatch;                       // +0x00
    unsigned long long reserved_08;        // +0x08
    unsigned long long live_value;          // +0x10
    unsigned long long dead_value;          // +0x18, declared but never read
};
typedef unsigned long long (*fx_Read)(fx_Record *);
extern fx_Record fx_fixture;
unsigned long long fx_exercise(fx_Record *p) {
    fx_read_direct(&fx_fixture);               // actual direct CALL; return value unused
    fx_Read read_live = (fx_Read)fx_fixture.dispatch[0];
    read_live(&fx_fixture);                     // actual vptr-backed CALLIND; result unused
    return p->live_value;                       // inlined body lowers to INT_ADD + LOAD
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50000 | 0 | COPY | unique:0xd50100:8 | register:0x8:8 |
| ram:0xd50001 | 0 | COPY | register:0x8:8 | const:0xd53000:8 |
| ram:0xd50002 | 0 | CALL | - | const:0xd51000:8 |
| ram:0xd50003 | 0 | LOAD | unique:0xd50200:8 | const:0x1:8, const:0xd53000:8 |
| ram:0xd50004 | 0 | INT_ADD | unique:0xd50208:8 | unique:0xd50200:8, const:0x0:8 |
| ram:0xd50005 | 0 | LOAD | unique:0xd50210:8 | const:0x1:8, unique:0xd50208:8 |
| ram:0xd50006 | 0 | COPY | register:0x8:8 | const:0xd53000:8 |
| ram:0xd50007 | 0 | CALLIND | - | unique:0xd50210:8 |
| ram:0xd50008 | 0 | INT_ADD | unique:0xd50118:8 | unique:0xd50100:8, const:0x10:8 |
| ram:0xd50009 | 0 | LOAD | unique:0xd50120:8 | const:0x1:8, unique:0xd50118:8 |
| ram:0xd5000a | 0 | COPY | register:0x0:8 | unique:0xd50120:8 |
| ram:0xd5000b | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 4 | 8 bytes | read | 0 | yes |
| 2 | 6 | 8 bytes | read | 0 | yes |
| 3 | 10 | 8 bytes | read | 16 | yes |

## Function lowering_direct_body

Entry: `ram:0xd51000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_read_direct(fx_Record *p) {
    return p->live_value; // receiver-relative 8-byte LOAD at +0x10
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51000 | 0 | INT_ADD | unique:0xd51100:8 | register:0x8:8, const:0x10:8 |
| ram:0xd51001 | 0 | LOAD | unique:0xd51108:8 | const:0x1:8, unique:0xd51100:8 |
| ram:0xd51002 | 0 | COPY | register:0x0:8 | unique:0xd51108:8 |
| ram:0xd51003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 16 | no |

## Function lowering_indirect_body

Entry: `ram:0xd52000`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_read_virtual(fx_Record *p) {
    return p->live_value; // same field shape reached by the indirect call
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd52000 | 0 | INT_ADD | unique:0xd52100:8 | register:0x8:8, const:0x10:8 |
| ram:0xd52001 | 0 | LOAD | unique:0xd52108:8 | const:0x1:8, unique:0xd52100:8 |
| ram:0xd52002 | 0 | COPY | register:0x0:8 | unique:0xd52108:8 |
| ram:0xd52003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O23 (F1/V1), O32 (F1/V10) |
| 2 | O24 (F1/V2), O28 (F1/V6), O33 (F1/V11) |
| 3 | O30 (F1/V8), O31 (F1/V9) |
| 4 | O43 (F2/V2), O44 (F2/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O23, O32 | `copy.same-width.bits.v1` |
| 2 | O24, O28, O33 | `copy.same-width.bits.v1` |
| 3 | O30, O31 | `copy.same-width.bits.v1` |
| 4 | O43, O44 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O8 / actual O6 / delta 0 |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4 / original machine field #4 / source guard context C2 `true` via call O3 / actual O2 / delta 0 |
| G2 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G3, G4 | 1 | yes | +0x10/8B / R | F0, F3, F4 |
| S1 | G1 | 2 | yes | +0x0/8B / R / data pointer<br>+0x10/8B / R | F1, F5, F6 |
| S2 | G2 | 1 | yes | +0x0/8B / R / code pointer | F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0xd53000 | - | must |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (lowering_indirect_body / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (lowering_indirect_body / op2)` |
| `O7 (lowering_indirect_body / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (lowering_indirect_body / op2)` |
| `O4 (lowering_indirect_body / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (lowering_indirect_body / op2)` |
| `O4 (lowering_indirect_body / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (lowering_indirect_body / op2)` |
| `O25 (lowering_sequence / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (lowering_sequence / op6)` |
| `O25 (lowering_sequence / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (lowering_sequence / op6)` |
| `O26 (lowering_sequence / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (lowering_sequence / op6)` |
| `O26 (lowering_sequence / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (lowering_sequence / op6)` |
| `O32 (lowering_sequence / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O20 (lowering_sequence / op10)` |
| `O32 (lowering_sequence / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O20 (lowering_sequence / op10)` |
| `O29 (lowering_sequence / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O20 (lowering_sequence / op10)` |
| `O29 (lowering_sequence / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O20 (lowering_sequence / op10)` |
| `O45 (lowering_direct_body / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (lowering_direct_body / op2)` |
| `O45 (lowering_direct_body / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (lowering_direct_body / op2)` |
| `O42 (lowering_direct_body / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (lowering_direct_body / op2)` |
| `O42 (lowering_direct_body / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (lowering_direct_body / op2)` |
| `O4 (lowering_indirect_body / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (lowering_indirect_body / op2)` |
| `O26 (lowering_sequence / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (lowering_sequence / op6)` |
| `O29 (lowering_sequence / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O20 (lowering_sequence / op10)` |
| `O34 (lowering_sequence / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (lowering_sequence / op3)` |
| `O27 (lowering_sequence / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O18 (lowering_sequence / op8)` |
| `O42 (lowering_direct_body / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (lowering_direct_body / op2)` |
| `O28 (lowering_sequence / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=8) && (true)` | `O18 (lowering_sequence / op8)` |
| `O23 (lowering_sequence / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O11 (lowering_sequence / op1)` |
| `O23 (lowering_sequence / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O20 (lowering_sequence / op10)` |
| `O24 (lowering_sequence / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=3) && (true)` | `O13 (lowering_sequence / op3)` |
| `O7 (lowering_indirect_body / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (lowering_indirect_body / op2)` |
| `O25 (lowering_sequence / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (lowering_sequence / op6)` |
| `O23 (lowering_sequence / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O20 (lowering_sequence / op10)` |
| `O45 (lowering_direct_body / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (lowering_direct_body / op2)` |
| `O33 (lowering_sequence / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=8) && (true)` | `O17 (lowering_sequence / op7)` |
| `O33 (lowering_sequence / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=3) && (true)` | `O12 (lowering_sequence / op2)` |
| `O28 (lowering_sequence / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=8) && (true)` | `O18 (lowering_sequence / op8)` |
| `O32 (lowering_sequence / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O11 (lowering_sequence / op1)` |
| `O24 (lowering_sequence / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=3) && (true)` | `O13 (lowering_sequence / op3)` |
| `O33 (lowering_sequence / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=8) && (true)` | `O17 (lowering_sequence / op7)` |
| `O33 (lowering_sequence / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=3) && (true)` | `O12 (lowering_sequence / op2)` |
| `O25 (lowering_sequence / V3)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O14 (lowering_sequence / op4)` |
| `O25 (lowering_sequence / V3)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O14 (lowering_sequence / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / lowering_indirect_body / G0 +0x10 / 8 bytes / operation lowering_indirect_body O2 / constant address / original guard C0 `true` | field #5 / lowering_sequence / G1 +0x10 / 8 bytes (delta +0x0, may; constant address; context C9: true) | lowering_sequence O6 -> lowering_indirect_body O4 | C4 / lowering_sequence / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=8) && (true)` |
| field #4 / local observation / lowering_direct_body / G4 +0x10 / 8 bytes / operation lowering_direct_body O2 / constant address / original guard C2 `true` | field #6 / lowering_sequence / G1 +0x10 / 8 bytes (delta +0x0, may; constant address; context C10: true) | lowering_sequence O2 -> lowering_direct_body O4 | C3 / lowering_sequence / `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O45 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O7 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C0 | lowering_indirect_body / F0 | `true` |
| C9 | C4 | lowering_sequence / F1 | `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=8) && (true)` |
| C10 | C2 | lowering_direct_body / F2 | `true` |
| C10 | C3 | lowering_sequence / F1 | `callsite(psm-function-sha256-v1-eb568d15c8bc78d1636ab90797af148d148a8a9b42f173b1291a8fc32db5beb7,op=3) && (true)` |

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
  O23["F1 / V1"]
  O24["F1 / V2"]
  O25["F1 / V3"]
  O26["F1 / V4"]
  O27["F1 / V5"]
  O28["F1 / V6"]
  O29["F1 / V7"]
  O30["F1 / V8"]
  O31["F1 / V9"]
  O32["F1 / V10"]
  O33["F1 / V11"]
  O35["F1 / V13"]
  O36["F1 / V14"]
  O37["F1 / V15"]
  O42["F2 / V1"]
  O43["F2 / V2"]
  O44["F2 / V3"]
  O45["F2 / V4"]
  O46["F2 / V5"]
  O47["F2 / V6"]
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O25 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O26
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O29
  O45 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O42
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O32 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11| O23
  O33 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O24
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O25
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O25
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O26
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O26
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O27
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O27
  O33 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O17| O28
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O29
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O29
  O35 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O30
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O30
  O30 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O21| O31
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O42
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O42
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O39| O43
  O42 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O39| O43
  O43 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O40| O44
  O24 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O45
  O24 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O45
  O28 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O18| O7
  O28 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O18| O7
  O32 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O11| O23
  O33 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O12| O24
  O33 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O17| O28
  O24 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O45
  O28 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O18| O7
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O29
  O45 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O42
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O25 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O26
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O29
  O45 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O42
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O29
  O45 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O42
  O5 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O43
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O25 | unspecified | O26 | unspecified | 1 | `true` | must | 16 |
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O29 | unspecified | 1 | `true` | must | 20 |
| address expression / delta +16 bytes | address calculation | O45 | unspecified | O42 | unspecified | 2 | `true` | must | 39 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O32 | [0,64) | O23 | [0,64) | - | `true` | must | 11 |
| exact bits | exact identity | O33 | [0,64) | O24 | [0,64) | - | `true` | must | 12 |
| computed dependency | address calculation | O35 | unspecified | O25 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O33 | unspecified | O25 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O25 | unspecified | O26 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O36 | unspecified | O26 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O35 | unspecified | O27 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O26 | unspecified | O27 | unspecified | - | `true` | may | 16 |
| exact bits | exact identity | O33 | [0,64) | O28 | [0,64) | - | `true` | must | 17 |
| computed dependency | address calculation | O23 | unspecified | O29 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O37 | unspecified | O29 | unspecified | - | `true` | may | 19 |
| computed dependency | memory load | O35 | unspecified | O30 | unspecified | - | `true` | may | 20 |
| computed dependency | memory load | O29 | unspecified | O30 | unspecified | - | `true` | may | 20 |
| exact bits | exact identity | O30 | [0,64) | O31 | [0,64) | - | `true` | must | 21 |
| computed dependency | address calculation | O45 | unspecified | O42 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O46 | unspecified | O42 | unspecified | - | `true` | may | 38 |
| computed dependency | memory load | O47 | unspecified | O43 | unspecified | - | `true` | may | 39 |
| computed dependency | memory load | O42 | unspecified | O43 | unspecified | - | `true` | may | 39 |
| exact bits | exact identity | O43 | [0,64) | O44 | [0,64) | - | `true` | must | 40 |
| call argument | call argument transfer | O24 | [0,64) | O45 | [0,64) | 3 | `true` | may | 13 |
| exact bits | call argument transfer | O24 | [0,64) | O45 | [0,64) | 3 | `true` | may | 13 |
| call argument | call argument transfer | O28 | [0,64) | O7 | [0,64) | 4 | `true` | may | 18 |
| exact bits | call argument transfer | O28 | [0,64) | O7 | [0,64) | 4 | `true` | may | 18 |
| same object | exact identity | O32 | [0,64) | O23 | [0,64) | - | `true` | must | 11 |
| same object | exact identity | O33 | [0,64) | O24 | [0,64) | - | `true` | must | 12 |
| same object | exact identity | O33 | [0,64) | O28 | [0,64) | - | `true` | must | 17 |
| same object | call argument transfer | O24 | [0,64) | O45 | [0,64) | 3 | `true` | may | 13 |
| same object | call argument transfer | O28 | [0,64) | O7 | [0,64) | 4 | `true` | may | 18 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O29 | unspecified | 1 | `true` | must | 20 |
| subobject / delta +16 bytes | address calculation | O45 | unspecified | O42 | unspecified | 2 | `true` | must | 39 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O25 | unspecified | O26 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O29 | unspecified | 1 | `true` | must | 19 |
| address expression / delta +16 bytes | address calculation | O45 | unspecified | O42 | unspecified | 2 | `true` | must | 38 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O29 | unspecified | 1 | `true` | must | 19 |
| subobject / delta +16 bytes | address calculation | O45 | unspecified | O42 | unspecified | 2 | `true` | must | 38 |
| compatible type | unspecified | O5 | unspecified | O43 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The direct callee, indirect callee, and inline caller each contain an exact 8-byte LOAD at object +0x10.
- The actual caller graph contains one direct CALL and one image-backed virtual CALLIND, and its target fact identifies the selected body while preserving residual unknown.
- Field observations remain independently anchored to their three source LOADs instead of being collapsed into a synthetic source-level operation.

### MAY

- The vtable relocation supports one indirect candidate but does not prove an exhaustive runtime target set.

### MUST NOT

- The inline LOAD creates a synthetic call or an extra virtual-target edge.
- The unobserved declared field at +0x18 is included as a recovered field.
- Equal offset and width alone prove that distinct field owners are one runtime object or one nominal type.

## Unresolved frontiers

- **static_dispatch_runtime_memory_incomplete** at `lowering_sequence/O8` / context C4: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `lowering_sequence/O8` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **unknown_call_or_memory_history** at `lowering_sequence/O4` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `lowering_sequence/O6` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `lowering_sequence/O10` / G3 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
