# MultipleInheritanceSecondaryVptrRebasesToCompleteObject

A fixed machine-image object has a primary vptr at +0x00 and a secondary vptr at +0x10. The secondary table resolves to a thunk that subtracts 0x10 before the complete-object implementation reads health at +0x20. The report keeps both dispatch routes and pointer views separately navigable.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `multiple-inheritance-secondary-vptr-v1` |
| Global DFG target epoch | 6 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 5 / 24 / 34 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 6 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 55 / 9 / 45 / 6 |
| Source instructions / exact encodings / observed bytes | 20 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `mi_secondary_get_health_thunk` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `mi_get_id` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `mi_primary_virtual_call` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `mi_secondary_virtual_call` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `mi_get_health` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-02c233e7971d18ec...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-8eaa483a12fd3dd9...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-16092582a63c034c...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 768 B / 1 / 4 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xc00000 (absolute fallback)` | 768 B | `gdf-machine-data-region-sha256-v1-ef115a0e0c15cdc4...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1d8cd9263d172458...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xc00000 (absolute fallback)` | 8 B | absolute | `ram:0xc00100 (absolute fallback)` | 0 |
| `ram:0xc00010 (absolute fallback)` | 8 B | absolute | `ram:0xc00200 (absolute fallback)` | 0 |
| `ram:0xc00100 (absolute fallback)` | 8 B | absolute | `ram:0xc20000 (absolute fallback)` | 0 |
| `ram:0xc00200 (absolute fallback)` | 8 B | absolute | `ram:0xc21000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `mi_secondary_get_health_thunk` at `ram:0xc21000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `mi_get_id` at `ram:0xc20000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `mi_primary_virtual_call` at `ram:0xc10000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `mi_secondary_virtual_call` at `ram:0xc11000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `mi_get_health` at `ram:0xc22000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O5 | mi_get_id | `ram:0xc20000` | 3 | yes | yes |
| F3/O5 | mi_secondary_get_health_thunk | `ram:0xc21000` | 3 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F2/O2 | F2/O5 | `ram:0xc00000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:d5ff384bc66d...` | absolute relocation |
| F2/O4 | F2/O5 | `ram:0xc00100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:da9d6cecb1cc...` | absolute relocation |
| F3/O2 | F3/O5 | `ram:0xc00010` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:d44e07971322...` | absolute relocation |
| F3/O4 | F3/O5 | `ram:0xc00200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:76f0daae86d9...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O5"])
  STATIC_FLOW_0_22["mi_primary_virtual_call/O2 / LOAD"]
  STATIC_FLOW_0_23["mi_primary_virtual_call/O3 / INT_ADD"]
  STATIC_FLOW_0_22 -->|SSA dependency / must| STATIC_FLOW_0_23
  STATIC_FLOW_0_23["mi_primary_virtual_call/O3 / INT_ADD"]
  STATIC_FLOW_0_24["mi_primary_virtual_call/O4 / LOAD"]
  STATIC_FLOW_0_23 -->|SSA dependency / must| STATIC_FLOW_0_24
  STATIC_FLOW_0_24["mi_primary_virtual_call/O4 / LOAD"]
  STATIC_FLOW_0_25["mi_primary_virtual_call/O5 / CALLIND"]
  STATIC_FLOW_0_24 -->|indirect target / must| STATIC_FLOW_0_25
  STATIC_READ_0_0["ram:0xc00000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_22
  STATIC_READ_0_1["ram:0xc00100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_24
  STATIC_TARGET_0_0(["ram:0xc20000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F3/O5"])
  STATIC_FLOW_1_35["mi_secondary_virtual_call/O2 / LOAD"]
  STATIC_FLOW_1_36["mi_secondary_virtual_call/O3 / INT_ADD"]
  STATIC_FLOW_1_35 -->|SSA dependency / must| STATIC_FLOW_1_36
  STATIC_FLOW_1_36["mi_secondary_virtual_call/O3 / INT_ADD"]
  STATIC_FLOW_1_37["mi_secondary_virtual_call/O4 / LOAD"]
  STATIC_FLOW_1_36 -->|SSA dependency / must| STATIC_FLOW_1_37
  STATIC_FLOW_1_37["mi_secondary_virtual_call/O4 / LOAD"]
  STATIC_FLOW_1_38["mi_secondary_virtual_call/O5 / CALLIND"]
  STATIC_FLOW_1_37 -->|indirect target / must| STATIC_FLOW_1_38
  STATIC_READ_1_0["ram:0xc00010 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_35
  STATIC_READ_1_1["ram:0xc00200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_37
  STATIC_TARGET_1_0(["ram:0xc21000"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Virtual-table metadata evidence

The analyzer probes the pointer-sized slot immediately before an inferred address point. A supported record is reported only after its mapped bytes, relocations, schema fields, and bounded encoded name pass validation. A mapped unrecognized slot remains unresolved; no row means the preceding slot was unmapped, so RTTI presence or absence remains unknown. These facts do not prove source class identity, inheritance, or an exhaustive call-target set.

| CALLIND occurrence(s) | Address point | table[-1] slot | Metadata record | ABI schema | Resolution | Encoded type name | Object offset | MSVC hierarchy attributes | Base count | Unresolved reason |
|---|---|---|---|---|---|---|---:|---:|---:|---|
F2/O5 | `ram:0xc00100` | `ram:0xc000f8` | unresolved | unrecognized | unresolved; RTTI remains unknown | - (not inferred) | - | - | - | metadata_slot_did_not_match_a_supported_schema |
F3/O5 | `ram:0xc00200` | `ram:0xc001f8` | unresolved | unrecognized | unresolved; RTTI remains unknown | - (not inferred) | - | - | - | metadata_slot_did_not_match_a_supported_schema |

### Metadata byte and relocation provenance

Each digest identifies a bounded read and its permissions/relocations; raw bytes are not retained in the semantic model.

| Fact | Read address | Width | Mapped | Permissions | Relocation | Resolution | Content digest |
|---|---|---:|---:|---|---|---|---|
| metadata 0 | `ram:0xc000f8` | 8 bytes | 8 / 8 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:c59b16f4974d...` |
| metadata 1 | `ram:0xc001f8` | 8 bytes | 8 / 8 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:336003704124...` |

### Address-point metadata routes

```mermaid
flowchart LR
  META_CALL_0(["CALLIND evidence F2/O5 mi_primary_virtual_call"])
  META_POINT_0(["address point ram:0xc00100"])
  META_SLOT_0["table[-1] ram:0xc000f8"]
  META_CALL_0 -->|indirect target uses table entry| META_POINT_0
  META_POINT_0 -->|preceding metadata slot| META_SLOT_0
  META_UNKNOWN_0(["RTTI remains unknown"])
  META_SLOT_0 -.->|no supported schema| META_UNKNOWN_0
  META_CALL_1(["CALLIND evidence F3/O5 mi_secondary_virtual_call"])
  META_POINT_1(["address point ram:0xc00200"])
  META_SLOT_1["table[-1] ram:0xc001f8"]
  META_CALL_1 -->|indirect target uses table entry| META_POINT_1
  META_POINT_1 -->|preceding metadata slot| META_SLOT_1
  META_UNKNOWN_1(["RTTI remains unknown"])
  META_SLOT_1 -.->|no supported schema| META_UNKNOWN_1
```

## Function mi_primary_virtual_call

Entry: `ram:0xc10000`; graph revision: 4; operations: 6; values: 7.

### Independent source-model oracle

```c
typedef unsigned long long (*codeptr)(void *);
struct fx_PrimaryImage { codeptr *vptr; unsigned long long id; };
struct fx_SecondaryImage { codeptr *vptr; unsigned int faction; unsigned int padding; };
struct fx_MIEnemyImage { struct fx_PrimaryImage primary; struct fx_SecondaryImage secondary; unsigned long long health; };
unsigned long long call_primary(fx_MIEnemyImage *complete) {
    return complete->primary.vptr[0](complete);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc10000 | 0 | COPY | register:0x8:8 | const:0xc00000:8 |
| ram:0xc10001 | 0 | LOAD | unique:0xc10100:8 | const:0x1:8, const:0xc00000:8 |
| ram:0xc10002 | 0 | INT_ADD | unique:0xc10108:8 | unique:0xc10100:8, const:0x0:8 |
| ram:0xc10002 | 1 | LOAD | unique:0xc10110:8 | const:0x1:8, unique:0xc10108:8 |
| ram:0xc10003 | 0 | CALLIND | - | unique:0xc10110:8 |
| ram:0xc10004 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 4 | 8 bytes | read | 0 | no |

## Function mi_secondary_virtual_call

Entry: `ram:0xc11000`; graph revision: 5; operations: 6; values: 7.

### Independent source-model oracle

```c
typedef unsigned long long (*codeptr)(void *);
struct fx_SecondaryImage { codeptr *vptr; unsigned int faction; unsigned int padding; };
unsigned long long call_secondary(fx_SecondaryImage *view) {
    return view->vptr[0](view);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc11000 | 0 | COPY | register:0x8:8 | const:0xc00010:8 |
| ram:0xc11001 | 0 | LOAD | unique:0xc11100:8 | const:0x1:8, const:0xc00010:8 |
| ram:0xc11002 | 0 | INT_ADD | unique:0xc11108:8 | unique:0xc11100:8, const:0x0:8 |
| ram:0xc11002 | 1 | LOAD | unique:0xc11110:8 | const:0x1:8, unique:0xc11108:8 |
| ram:0xc11003 | 0 | CALLIND | - | unique:0xc11110:8 |
| ram:0xc11004 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / unconditional| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 0 | no |
| 2 | 4 | 8 bytes | read | 0 | no |

## Function mi_get_id

Entry: `ram:0xc20000`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_enemy_get_id(unsigned char *complete_this) {
    return *(unsigned long long *)(complete_this + 0x08);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc20000 | 0 | INT_ADD | unique:0xc20100:8 | register:0x8:8, const:0x8:8 |
| ram:0xc20001 | 0 | LOAD | unique:0xc20108:8 | const:0x1:8, unique:0xc20100:8 |
| ram:0xc20002 | 0 | COPY | register:0x0:8 | unique:0xc20108:8 |
| ram:0xc20002 | 1 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 8 | no |

## Function mi_secondary_get_health_thunk

Entry: `ram:0xc21000`; graph revision: 2; operations: 4; values: 6.

### Independent source-model oracle

```c
unsigned long long fx_enemy_secondary_get_health_thunk(unsigned char *secondary_this) {
    return fx_enemy_get_health(secondary_this - 0x10);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc21000 | 0 | INT_ADD | unique:0xc21100:8 | register:0x8:8, const:0xfffffffffffffff0:8 |
| ram:0xc21001 | 0 | COPY | register:0x8:8 | unique:0xc21100:8 |
| ram:0xc21002 | 0 | CALL | - | const:0xc22000:8 |
| ram:0xc21003 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / unconditional| B_F3_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function mi_get_health

Entry: `ram:0xc22000`; graph revision: 1; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_enemy_get_health(unsigned char *complete_this) {
    return *(unsigned long long *)(complete_this + 0x20);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc22000 | 0 | INT_ADD | unique:0xc22100:8 | register:0x8:8, const:0x20:8 |
| ram:0xc22001 | 0 | LOAD | unique:0xc22108:8 | const:0x1:8, unique:0xc22100:8 |
| ram:0xc22002 | 0 | COPY | register:0x0:8 | unique:0xc22108:8 |
| ram:0xc22002 | 1 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  ENTRY_F4 -->|entry e1| B_F4_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O4 (F0/V1), O5 (F0/V2) |
| 1 | O15 (F1/V2), O16 (F1/V3) |
| 2 | O27 (F2/V1), O31 (F2/V5) |
| 3 | O40 (F3/V1), O44 (F3/V5) |
| 4 | O52 (F4/V2), O53 (F4/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O4, O5 | `copy.same-width.bits.v1` |
| 1 | O15, O16 | `copy.same-width.bits.v1` |
| 2 | O27, O31 | `copy.same-width.bits.v1` |
| 3 | O40, O44 | `copy.same-width.bits.v1` |
| 4 | O52, O53 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O1 / delta 0 |
| G2 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G3 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7 / original machine field #5 / source guard context C3 `true` via call O5 / actual O1 / delta 0 |
| G4 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G5 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G8 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5 / original machine field #5 / source guard context C3 `true` via call O3 / actual O2 / delta -16 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/8B / R | F0 |
| S1 | G1 | 2 | yes | +0x0/8B / R / data pointer<br>+0x8/8B / R | F1, F6 |
| S2 | G2, G4 | 1 | yes | +0x0/8B / R / code pointer | F2, F4 |
| S3 | G3 | 2 | yes | +0x0/8B / R / data pointer<br>+0x10/8B / R | F3, F8 |
| S4 | G5 | 1 | yes | +0x20/8B / R | F5 |
| S5 | G8 | 1 | yes | +0x10/8B / R | F7 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0xc00000 | - | must |
| G2 | unknown origin | - | - | unknown |
| G3 | absolute addressed storage | ram:0xc00010 | - | must |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O17 (mi_get_id / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (mi_get_id / op2)` |
| `O17 (mi_get_id / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (mi_get_id / op2)` |
| `O14 (mi_get_id / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (mi_get_id / op2)` |
| `O14 (mi_get_id / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (mi_get_id / op2)` |
| `O28 (mi_primary_virtual_call / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (mi_primary_virtual_call / op4)` |
| `O28 (mi_primary_virtual_call / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (mi_primary_virtual_call / op4)` |
| `O29 (mi_primary_virtual_call / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (mi_primary_virtual_call / op4)` |
| `O29 (mi_primary_virtual_call / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (mi_primary_virtual_call / op4)` |
| `O41 (mi_secondary_virtual_call / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O37 (mi_secondary_virtual_call / op4)` |
| `O41 (mi_secondary_virtual_call / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O37 (mi_secondary_virtual_call / op4)` |
| `O42 (mi_secondary_virtual_call / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O37 (mi_secondary_virtual_call / op4)` |
| `O42 (mi_secondary_virtual_call / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O37 (mi_secondary_virtual_call / op4)` |
| `O54 (mi_get_health / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O48 (mi_get_health / op2)` |
| `O54 (mi_get_health / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O48 (mi_get_health / op2)` |
| `O51 (mi_get_health / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O48 (mi_get_health / op2)` |
| `O51 (mi_get_health / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O48 (mi_get_health / op2)` |
| `O8 (mi_secondary_get_health_thunk / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (mi_secondary_get_health_thunk / op3)` |
| `O14 (mi_get_id / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (mi_get_id / op2)` |
| `O29 (mi_primary_virtual_call / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (mi_primary_virtual_call / op4)` |
| `O30 (mi_primary_virtual_call / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25 (mi_primary_virtual_call / op5)` |
| `O42 (mi_secondary_virtual_call / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O37 (mi_secondary_virtual_call / op4)` |
| `O43 (mi_secondary_virtual_call / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O38 (mi_secondary_virtual_call / op5)` |
| `O51 (mi_get_health / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O48 (mi_get_health / op2)` |
| `O27 (mi_primary_virtual_call / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-6b6caf06e8af9af6cba9f625ae10bc632ff7c8c5cb70e1f8b78a9d9df56489ee,op=5) && (true)` | `O25 (mi_primary_virtual_call / op5)` |
| `O5 (mi_secondary_get_health_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | `O2 (mi_secondary_get_health_thunk / op3)` |
| `O17 (mi_get_id / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (mi_get_id / op2)` |
| `O28 (mi_primary_virtual_call / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (mi_primary_virtual_call / op4)` |
| `O41 (mi_secondary_virtual_call / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O37 (mi_secondary_virtual_call / op4)` |
| `O54 (mi_get_health / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O48 (mi_get_health / op2)` |
| `O31 (mi_primary_virtual_call / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-6b6caf06e8af9af6cba9f625ae10bc632ff7c8c5cb70e1f8b78a9d9df56489ee,op=5) && (true)` | `O21 (mi_primary_virtual_call / op1)` |
| `O4 (mi_secondary_get_health_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | `O1 (mi_secondary_get_health_thunk / op2)` |
| `O27 (mi_primary_virtual_call / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-6b6caf06e8af9af6cba9f625ae10bc632ff7c8c5cb70e1f8b78a9d9df56489ee,op=5) && (true)` | `O25 (mi_primary_virtual_call / op5)` |
| `O5 (mi_secondary_get_health_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | `O2 (mi_secondary_get_health_thunk / op3)` |
| `O6 (mi_secondary_get_health_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | `O2 (mi_secondary_get_health_thunk / op3)` |
| `O31 (mi_primary_virtual_call / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-6b6caf06e8af9af6cba9f625ae10bc632ff7c8c5cb70e1f8b78a9d9df56489ee,op=5) && (true)` | `O21 (mi_primary_virtual_call / op1)` |
| `O4 (mi_secondary_get_health_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | `O1 (mi_secondary_get_health_thunk / op2)` |
| `O40 (mi_secondary_virtual_call / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-ef75886bb44ed6293b846147ecc2392b602264e4f1dff8ac3798eaf05da321f8,op=5) && (true)` | `O38 (mi_secondary_virtual_call / op5)` |
| `O6 (mi_secondary_get_health_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | `O2 (mi_secondary_get_health_thunk / op3)` |
| `O44 (mi_secondary_virtual_call / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-ef75886bb44ed6293b846147ecc2392b602264e4f1dff8ac3798eaf05da321f8,op=5) && (true)` | `O34 (mi_secondary_virtual_call / op1)` |
| `O40 (mi_secondary_virtual_call / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-ef75886bb44ed6293b846147ecc2392b602264e4f1dff8ac3798eaf05da321f8,op=5) && (true)` | `O38 (mi_secondary_virtual_call / op5)` |
| `O44 (mi_secondary_virtual_call / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-ef75886bb44ed6293b846147ecc2392b602264e4f1dff8ac3798eaf05da321f8,op=5) && (true)` | `O34 (mi_secondary_virtual_call / op1)` |
| `O28 (mi_primary_virtual_call / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O22 (mi_primary_virtual_call / op2)` |
| `O28 (mi_primary_virtual_call / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O22 (mi_primary_virtual_call / op2)` |
| `O41 (mi_secondary_virtual_call / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O35 (mi_secondary_virtual_call / op2)` |
| `O41 (mi_secondary_virtual_call / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O35 (mi_secondary_virtual_call / op2)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / mi_get_id / G0 +0x8 / 8 bytes / operation mi_get_id O2 / constant address / original guard C0 `true` | field #6 / mi_primary_virtual_call / G1 +0x8 / 8 bytes (delta +0x0, may; constant address; context C12: true) | mi_primary_virtual_call O1 -> mi_get_id O4 | C5 / mi_primary_virtual_call / `callsite(psm-function-sha256-v1-6b6caf06e8af9af6cba9f625ae10bc632ff7c8c5cb70e1f8b78a9d9df56489ee,op=5) && (true)` |
| field #5 / local observation / mi_get_health / G5 +0x20 / 8 bytes / operation mi_get_health O2 / constant address / original guard C3 `true` | field #7 / mi_secondary_get_health_thunk / G8 +0x10 / 8 bytes (delta -0x10, may; constant address; context C13: true) | mi_secondary_get_health_thunk O2 -> mi_get_health O4 | C4 / mi_secondary_get_health_thunk / `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` |
| field #7 / immediate parent #5 / mi_secondary_get_health_thunk / G8 +0x10 / 8 bytes / operation mi_get_health O2 / constant address / original guard C3 `true` | field #8 / mi_secondary_virtual_call / G3 +0x10 / 8 bytes (delta +0x0, may; constant address; context C14: true) | mi_secondary_virtual_call O1 -> mi_secondary_get_health_thunk O3 | C6 / mi_secondary_virtual_call / `callsite(psm-function-sha256-v1-ef75886bb44ed6293b846147ecc2392b602264e4f1dff8ac3798eaf05da321f8,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C4 | 0 | yes | F0 | O54 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O17 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F3 | O6 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C12 | C0 | mi_get_id / F1 | `true` |
| C12 | C5 | mi_primary_virtual_call / F2 | `callsite(psm-function-sha256-v1-6b6caf06e8af9af6cba9f625ae10bc632ff7c8c5cb70e1f8b78a9d9df56489ee,op=5) && (true)` |
| C13 | C3 | mi_get_health / F4 | `true` |
| C13 | C4 | mi_secondary_get_health_thunk / F0 | `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` |
| C14 | C6 | mi_secondary_virtual_call / F3 | `callsite(psm-function-sha256-v1-ef75886bb44ed6293b846147ecc2392b602264e4f1dff8ac3798eaf05da321f8,op=5) && (true)` |
| C14 | C13 | function-neutral | `projected F0 AND(context#4, context#3)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O14["F1 / V1"]
  O15["F1 / V2"]
  O16["F1 / V3"]
  O17["F1 / V4"]
  O18["F1 / V5"]
  O19["F1 / V6"]
  O27["F2 / V1"]
  O28["F2 / V2"]
  O29["F2 / V3"]
  O30["F2 / V4"]
  O31["F2 / V5"]
  O32["F2 / V6"]
  O33["F2 / V7"]
  O40["F3 / V1"]
  O41["F3 / V2"]
  O42["F3 / V3"]
  O43["F3 / V4"]
  O44["F3 / V5"]
  O45["F3 / V6"]
  O46["F3 / V7"]
  O51["F4 / V1"]
  O52["F4 / V2"]
  O53["F4 / V3"]
  O54["F4 / V4"]
  O55["F4 / V5"]
  O56["F4 / V6"]
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O14
  O28 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O29
  O41 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O42
  O54 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O48| O51
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O4 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O5
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O14
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O14
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O15
  O15 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O16
  O31 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O21| O27
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O28
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O28
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O29
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O29
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O30
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O30
  O44 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O34| O40
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O41
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O41
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O42
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O42
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O43
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O43
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O51
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O51
  O56 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O48| O52
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O48| O52
  O52 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O49| O53
  O5 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O54
  O5 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O54
  O6 -.->|address expression / delta -16 bytes / address calculation / unspecified to unspecified / c4 / boundary O2| O4
  O27 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O25| O17
  O27 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O25| O17
  O40 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O38| O6
  O40 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O38| O6
  O4 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O1| O5
  O31 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O21| O27
  O44 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O34| O40
  O5 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O54
  O27 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O25| O17
  O40 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O38| O6
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O14
  O54 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O48| O51
  O4 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O2| O6
  O6 -.->|address expression / delta -16 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O14
  O28 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O29
  O41 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O36| O42
  O54 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O47| O51
  O4 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O6
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O14
  O54 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O47| O51
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +0 bytes | address calculation | O28 | unspecified | O29 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +0 bytes | address calculation | O41 | unspecified | O42 | unspecified | 2 | `true` | must | 37 |
| address expression / delta +32 bytes | address calculation | O54 | unspecified | O51 | unspecified | 3 | `true` | must | 48 |
| computed dependency | address calculation | O6 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O4 | [0,64) | O5 | [0,64) | - | `true` | must | 1 |
| computed dependency | address calculation | O17 | unspecified | O14 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O18 | unspecified | O14 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O19 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| exact bits | exact identity | O15 | [0,64) | O16 | [0,64) | - | `true` | must | 12 |
| exact bits | exact identity | O31 | [0,64) | O27 | [0,64) | - | `true` | must | 21 |
| computed dependency | address calculation | O32 | unspecified | O28 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O31 | unspecified | O28 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O28 | unspecified | O29 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O33 | unspecified | O29 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O32 | unspecified | O30 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O29 | unspecified | O30 | unspecified | - | `true` | may | 24 |
| exact bits | exact identity | O44 | [0,64) | O40 | [0,64) | - | `true` | must | 34 |
| computed dependency | address calculation | O45 | unspecified | O41 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O44 | unspecified | O41 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O41 | unspecified | O42 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O46 | unspecified | O42 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O45 | unspecified | O43 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O42 | unspecified | O43 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O54 | unspecified | O51 | unspecified | - | `true` | may | 47 |
| computed dependency | address calculation | O55 | unspecified | O51 | unspecified | - | `true` | may | 47 |
| computed dependency | memory load | O56 | unspecified | O52 | unspecified | - | `true` | may | 48 |
| computed dependency | memory load | O51 | unspecified | O52 | unspecified | - | `true` | may | 48 |
| exact bits | exact identity | O52 | [0,64) | O53 | [0,64) | - | `true` | must | 49 |
| call argument | call argument transfer | O5 | [0,64) | O54 | [0,64) | 4 | `true` | may | 2 |
| exact bits | call argument transfer | O5 | [0,64) | O54 | [0,64) | 4 | `true` | may | 2 |
| address expression / delta -16 bytes | address calculation | O6 | unspecified | O4 | unspecified | 4 | `true` | may | 2 |
| call argument | call argument transfer | O27 | [0,64) | O17 | [0,64) | 5 | `true` | may | 25 |
| exact bits | call argument transfer | O27 | [0,64) | O17 | [0,64) | 5 | `true` | may | 25 |
| call argument | call argument transfer | O40 | [0,64) | O6 | [0,64) | 6 | `true` | may | 38 |
| exact bits | call argument transfer | O40 | [0,64) | O6 | [0,64) | 6 | `true` | may | 38 |
| same object | exact identity | O4 | [0,64) | O5 | [0,64) | - | `true` | must | 1 |
| same object | exact identity | O31 | [0,64) | O27 | [0,64) | - | `true` | must | 21 |
| same object | exact identity | O44 | [0,64) | O40 | [0,64) | - | `true` | must | 34 |
| same object | call argument transfer | O5 | [0,64) | O54 | [0,64) | 4 | `true` | may | 2 |
| same object | call argument transfer | O27 | [0,64) | O17 | [0,64) | 5 | `true` | may | 25 |
| same object | call argument transfer | O40 | [0,64) | O6 | [0,64) | 6 | `true` | may | 38 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +32 bytes | address calculation | O54 | unspecified | O51 | unspecified | 3 | `true` | must | 48 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O6 | unspecified | 4 | `true` | may | 2 |
| address expression / delta -16 bytes | address calculation | O6 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +0 bytes | address calculation | O28 | unspecified | O29 | unspecified | 1 | `true` | must | 23 |
| address expression / delta +0 bytes | address calculation | O41 | unspecified | O42 | unspecified | 2 | `true` | must | 36 |
| address expression / delta +32 bytes | address calculation | O54 | unspecified | O51 | unspecified | 3 | `true` | must | 47 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O6 | unspecified | 4 | `callsite(psm-function-sha256-v1-21fc6299587fd2e2d39ee71cf9ee7f3d42994888d62f74b48be0de8932d3b1bd,op=3) && (true)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +32 bytes | address calculation | O54 | unspecified | O51 | unspecified | 3 | `true` | must | 47 |

## Independent machine oracle

### MUST

- The primary vptr resolves to the id implementation and the secondary vptr resolves to the health thunk.
- The health implementation locally reads an eight-byte field at receiver offset +0x20.

### MAY

- Each read-only image relocation remains a candidate while the call target keeps residual uncertainty.
- The -0x10 thunk arithmetic yields SubobjectAt(+0x10) with may strength because the indirect call retains a residual target path.
- Primary and secondary views remain linked as separate navigation groups without claiming separate allocations.

### MUST NOT

- The +0x10 receiver view is not ExactBits or SameObject with the complete-object pointer.
- The health field is not unconditionally rebased to +0x10 on a separate allocation.
- Shared code or table shape alone does not merge the primary and secondary views.

## Unresolved frontiers

- **call_target_residual_unknown** at `mi_primary_virtual_call/O5` / context C5: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `mi_secondary_virtual_call/O5` / context C6: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `mi_primary_virtual_call/O2` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `mi_primary_virtual_call/O4` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `mi_secondary_virtual_call/O2` / G3 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `mi_secondary_virtual_call/O4` / G4 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
