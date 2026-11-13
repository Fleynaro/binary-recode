# S2_6SecondaryVfptrAdjustsToCompleteObject

A complete object has primary and secondary vfptr locations at +0x00 and +0x10. The secondary table selects an adjusting thunk that subtracts 0x10 from its receiver before the shared implementation reads health at complete-object offset +0x20.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S2.6_secondary_vfptr_rebases_this_to_complete_object` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 4 / 28 / 38 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 9 / 10 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 59 / 12 / 63 / 15 |
| Source instructions / exact encodings / observed bytes | 28 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `primary_field_method` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `secondary_receiver_adjusting_thunk` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `complete_object_health_method` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `complete_object_secondary_dispatch` | 0 / 16 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-1bd4161b67c0354d...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-8a4186dd07b530f2...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-afb788d060cff48f...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 72 B / 3 / 6 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x850000 (absolute fallback)` | 40 B | `gdf-machine-data-region-sha256-v1-2c34ce1df23b838c...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-978c6d885c8a2c46...` | writable, non-executable | little-endian | absolute fallback |
| `ram:0x851000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x851100 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x850000 (absolute fallback)` | 8 B | absolute | `ram:0x851000 (absolute fallback)` | 0 |
| `ram:0x850010 (absolute fallback)` | 8 B | absolute | `ram:0x851100 (absolute fallback)` | 0 |
| `ram:0x851000 (absolute fallback)` | 8 B | absolute | `ram:0xd61000 (absolute fallback)` | 0 |
| `ram:0x851008 (absolute fallback)` | 8 B | absolute | `ram:0xd61300 (absolute fallback)` | 0 |
| `ram:0x851100 (absolute fallback)` | 8 B | absolute | `ram:0xd61100 (absolute fallback)` | 0 |
| `ram:0x851108 (absolute fallback)` | 8 B | absolute | `ram:0xd61400 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `primary_field_method` at `ram:0xd61000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `secondary_receiver_adjusting_thunk` at `ram:0xd61100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `complete_object_health_method` at `ram:0xd61200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `complete_object_secondary_dispatch` at `ram:0xd60000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| complete_object_secondary_dispatch | `ram:0x850000` | 40 | `00000000000000000000000000000000000000000000000000000000000000000000000000000000` | writable, non-executable | little-endian |
| complete_object_secondary_dispatch | `ram:0x851000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| complete_object_secondary_dispatch | `ram:0x851100` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| complete_object_secondary_dispatch | `ram:0x850000` | 8 bytes | absolute | `ram:0x851000` | 0 |
| complete_object_secondary_dispatch | `ram:0x850010` | 8 bytes | absolute | `ram:0x851100` | 0 |
| complete_object_secondary_dispatch | `ram:0x851000` | 8 bytes | absolute | `ram:0xd61000` | 0 |
| complete_object_secondary_dispatch | `ram:0x851008` | 8 bytes | absolute | `ram:0xd61300` | 0 |
| complete_object_secondary_dispatch | `ram:0x851100` | 8 bytes | absolute | `ram:0xd61100` | 0 |
| complete_object_secondary_dispatch | `ram:0x851108` | 8 bytes | absolute | `ram:0xd61400` | 0 |

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F3/O10 | primary_field_method | `ram:0xd61000` | 6 | yes | no |
| F3/O15 | secondary_receiver_adjusting_thunk | `ram:0xd61100` | 7 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F3/O6 | F3/O10 | `ram:0x850000` | 8 bytes | 8 / 8 bytes | not read-only, non-executable | absolute | `sha256:d1db41771926...` | unresolved |
| F3/O8 | F3/O10 | `ram:0x851000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:60d0cc07973b...` | absolute relocation |
| F3/O11 | F3/O15 | `ram:0x850010` | 8 bytes | 8 / 8 bytes | not read-only, non-executable | absolute | `sha256:78650f9381cb...` | unresolved |
| F3/O13 | F3/O15 | `ram:0x851100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:f0b89b25315a...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F3/O10"])
  STATIC_FLOW_0_32["complete_object_secondary_dispatch/O1 / STORE"]
  STATIC_FLOW_0_37["complete_object_secondary_dispatch/O6 / LOAD"]
  STATIC_FLOW_0_32 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_37
  STATIC_FLOW_0_36["complete_object_secondary_dispatch/O5 / STORE"]
  STATIC_FLOW_0_37["complete_object_secondary_dispatch/O6 / LOAD"]
  STATIC_FLOW_0_36 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_37
  STATIC_FLOW_0_37["complete_object_secondary_dispatch/O6 / LOAD"]
  STATIC_FLOW_0_38["complete_object_secondary_dispatch/O7 / INT_ADD"]
  STATIC_FLOW_0_37 -->|SSA dependency / must| STATIC_FLOW_0_38
  STATIC_FLOW_0_36["complete_object_secondary_dispatch/O5 / STORE"]
  STATIC_FLOW_0_39["complete_object_secondary_dispatch/O8 / LOAD"]
  STATIC_FLOW_0_36 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_39
  STATIC_FLOW_0_38["complete_object_secondary_dispatch/O7 / INT_ADD"]
  STATIC_FLOW_0_39["complete_object_secondary_dispatch/O8 / LOAD"]
  STATIC_FLOW_0_38 -->|SSA dependency / must| STATIC_FLOW_0_39
  STATIC_FLOW_0_39["complete_object_secondary_dispatch/O8 / LOAD"]
  STATIC_FLOW_0_41["complete_object_secondary_dispatch/O10 / CALLIND"]
  STATIC_FLOW_0_39 -.->|indirect target / may| STATIC_FLOW_0_41
  STATIC_READ_0_0["ram:0x850000 / 8 byte(s) / unresolved"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_37
  STATIC_READ_0_1["ram:0x851000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_39
  STATIC_TARGET_0_0(["ram:0xd61000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F3/O15"])
  STATIC_FLOW_1_33["complete_object_secondary_dispatch/O2 / INT_ADD"]
  STATIC_FLOW_1_42["complete_object_secondary_dispatch/O11 / LOAD"]
  STATIC_FLOW_1_33 -->|SSA dependency / must| STATIC_FLOW_1_42
  STATIC_FLOW_1_34["complete_object_secondary_dispatch/O3 / STORE"]
  STATIC_FLOW_1_42["complete_object_secondary_dispatch/O11 / LOAD"]
  STATIC_FLOW_1_34 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_42
  STATIC_FLOW_1_36["complete_object_secondary_dispatch/O5 / STORE"]
  STATIC_FLOW_1_42["complete_object_secondary_dispatch/O11 / LOAD"]
  STATIC_FLOW_1_36 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_42
  STATIC_FLOW_1_42["complete_object_secondary_dispatch/O11 / LOAD"]
  STATIC_FLOW_1_43["complete_object_secondary_dispatch/O12 / INT_ADD"]
  STATIC_FLOW_1_42 -->|SSA dependency / must| STATIC_FLOW_1_43
  STATIC_FLOW_1_36["complete_object_secondary_dispatch/O5 / STORE"]
  STATIC_FLOW_1_44["complete_object_secondary_dispatch/O13 / LOAD"]
  STATIC_FLOW_1_36 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_44
  STATIC_FLOW_1_43["complete_object_secondary_dispatch/O12 / INT_ADD"]
  STATIC_FLOW_1_44["complete_object_secondary_dispatch/O13 / LOAD"]
  STATIC_FLOW_1_43 -->|SSA dependency / must| STATIC_FLOW_1_44
  STATIC_FLOW_1_44["complete_object_secondary_dispatch/O13 / LOAD"]
  STATIC_FLOW_1_46["complete_object_secondary_dispatch/O15 / CALLIND"]
  STATIC_FLOW_1_44 -.->|indirect target / may| STATIC_FLOW_1_46
  STATIC_READ_1_0["ram:0x850010 / 8 byte(s) / unresolved"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_42
  STATIC_READ_1_1["ram:0x851100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_44
  STATIC_TARGET_1_0(["ram:0xd61100"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function complete_object_secondary_dispatch

Entry: `ram:0xd60000`; graph revision: 1; operations: 16; values: 18.

### Independent source-model oracle

```c
struct fx_PrimaryImage { void **vptr; unsigned long long id; }; // size 0x10
struct fx_SecondaryImage { void **vptr; unsigned int faction; unsigned int pad; }; // size 0x10
struct fx_MIEnemyImage { fx_PrimaryImage primary; fx_SecondaryImage secondary; unsigned long long health; }; // health +0x20
struct fx_PrimaryTable { codeptr get_id; codeptr destroy; };
struct fx_SecondaryTable { codeptr get_health_thunk; codeptr destroy_thunk; };
void fx_mi_driver(fx_MIEnemyImage *p) {
    write64((addr)p + 0x00, VT_MI_PRIMARY);
    write64((addr)p + 0x10, VT_MI_SECONDARY);
    write64((addr)p + 0x20, 200);
    call_indirect(read64(read64((addr)p + 0x00) + 0x00), p);
    fx_SecondaryImage *s = (fx_SecondaryImage *)((addr)p + 0x10);
    call_indirect(read64(read64((addr)s + 0x00) + 0x00), s);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd60000 | 0 | STORE | - | const:0x1:8, const:0x850000:8, const:0x851000:8 |
| ram:0xd60001 | 0 | INT_ADD | unique:0xd60100:8 | const:0x850000:8, const:0x10:8 |
| ram:0xd60002 | 0 | STORE | - | const:0x1:8, unique:0xd60100:8, const:0x851100:8 |
| ram:0xd60003 | 0 | INT_ADD | unique:0xd60138:8 | const:0x850000:8, const:0x20:8 |
| ram:0xd60004 | 0 | STORE | - | const:0x1:8, unique:0xd60138:8, const:0xc8:8 |
| ram:0xd60005 | 0 | LOAD | unique:0xd60108:8 | const:0x1:8, const:0x850000:8 |
| ram:0xd60006 | 0 | INT_ADD | unique:0xd60110:8 | unique:0xd60108:8, const:0x0:8 |
| ram:0xd60007 | 0 | LOAD | unique:0xd60118:8 | const:0x1:8, unique:0xd60110:8 |
| ram:0xd60008 | 0 | COPY | register:0x8:8 | const:0x850000:8 |
| ram:0xd60009 | 0 | CALLIND | - | unique:0xd60118:8 |
| ram:0xd6000a | 0 | LOAD | unique:0xd60120:8 | const:0x1:8, unique:0xd60100:8 |
| ram:0xd6000b | 0 | INT_ADD | unique:0xd60128:8 | unique:0xd60120:8, const:0x0:8 |
| ram:0xd6000c | 0 | LOAD | unique:0xd60130:8 | const:0x1:8, unique:0xd60128:8 |
| ram:0xd6000d | 0 | COPY | register:0x8:8 | unique:0xd60100:8 |
| ram:0xd6000e | 0 | CALLIND | - | unique:0xd60130:8 |
| ram:0xd6000f | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | write | 0 | no |
| 2 | 3 | 8 bytes | write | 8716288 | no |
| 3 | 5 | 8 bytes | write | 8716288 | no |
| 4 | 6 | 8 bytes | read | 0 | no |
| 5 | 8 | 8 bytes | read | 0 | no |
| 6 | 11 | 8 bytes | read | 8716288 | yes |
| 7 | 13 | 8 bytes | read | 0 | yes |

## Function primary_field_method

Entry: `ram:0xd61000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
u64 fx_enemy_get_id(fx_MIEnemyImage *complete_this) {
    return read64((addr)complete_this + 0x08);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd61000 | 0 | INT_ADD | unique:0xd61100:8 | register:0x8:8, const:0x8:8 |
| ram:0xd61001 | 0 | LOAD | unique:0xd61108:8 | const:0x1:8, unique:0xd61100:8 |
| ram:0xd61002 | 0 | COPY | register:0x0:8 | unique:0xd61108:8 |
| ram:0xd61003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 8 | no |

## Function secondary_receiver_adjusting_thunk

Entry: `ram:0xd61100`; graph revision: 3; operations: 4; values: 6.

### Independent source-model oracle

```c
u64 fx_enemy_secondary_get_health_thunk(fx_SecondaryImage *secondary_this) {
    fx_MIEnemyImage *complete_this = (fx_MIEnemyImage *)((addr)secondary_this - 0x10);
    return fx_enemy_get_health(complete_this);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd61100 | 0 | INT_SUB | unique:0xd61200:8 | register:0x8:8, const:0x10:8 |
| ram:0xd61101 | 0 | COPY | register:0x8:8 | unique:0xd61200:8 |
| ram:0xd61102 | 0 | CALL | - | const:0xd61200:8 |
| ram:0xd61103 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function complete_object_health_method

Entry: `ram:0xd61200`; graph revision: 4; operations: 4; values: 7.

### Independent source-model oracle

```c
u64 fx_enemy_get_health(fx_MIEnemyImage *complete_this) {
    return read64((addr)complete_this + 0x20);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd61200 | 0 | INT_ADD | unique:0xd61300:8 | register:0x8:8, const:0x20:8 |
| ram:0xd61201 | 0 | LOAD | unique:0xd61308:8 | const:0x1:8, unique:0xd61300:8 |
| ram:0xd61202 | 0 | COPY | register:0x0:8 | unique:0xd61308:8 |
| ram:0xd61203 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  ENTRY_F3 -->|entry e1| B_F3_1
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
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O15 (F1/V1), O16 (F1/V2) |
| 2 | O26 (F2/V2), O27 (F2/V3) |
| 3 | O48 (F3/V1), O57 (F3/V10) |
| 4 | O53 (F3/V6), O59 (F3/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O15, O16 | `copy.same-width.bits.v1` |
| 2 | O26, O27 | `copy.same-width.bits.v1` |
| 3 | O48, O57 | `copy.same-width.bits.v1` |
| 4 | O53, O59 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O10 / actual O6 / delta 0 |
| G3 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G6 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G6 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #10 / original machine field #1 / source guard context C1 `true` via call O15 / actual O10 / delta 0 |
| G7 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G11 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O2 / delta -16 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/8B / R | F0 |
| S1 | G1 | 1 | yes | +0x20/8B / R | F1 |
| S2 | G2 | 2 | yes | +0x0/8B / RW / data pointer<br>+0x8/8B / R | F2, F5, F9 |
| S3 | G3, G4 | 1 | no | +0x0/8B / W | F3, F4 |
| S4 | G5, G7 | 1 | yes | +0x0/8B / R / code pointer | F6, F8 |
| S5 | G6 | 2 | no | +0x0/8B / R / data pointer<br>+0x10/8B / R | F7, F11 |
| S6 | G11 | 1 | yes | +0x10/8B / R | F10 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | absolute addressed storage | ram:0x850000 | - | must |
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
| `O7 (primary_field_method / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (primary_field_method / op2)` |
| `O7 (primary_field_method / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (primary_field_method / op2)` |
| `O4 (primary_field_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (primary_field_method / op2)` |
| `O4 (primary_field_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (primary_field_method / op2)` |
| `O28 (complete_object_health_method / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (complete_object_health_method / op2)` |
| `O28 (complete_object_health_method / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (complete_object_health_method / op2)` |
| `O25 (complete_object_health_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (complete_object_health_method / op2)` |
| `O25 (complete_object_health_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (complete_object_health_method / op2)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O34 (complete_object_secondary_dispatch / op3)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O34 (complete_object_secondary_dispatch / op3)` |
| `O49 (complete_object_secondary_dispatch / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O36 (complete_object_secondary_dispatch / op5)` |
| `O49 (complete_object_secondary_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O36 (complete_object_secondary_dispatch / op5)` |
| `O50 (complete_object_secondary_dispatch / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (complete_object_secondary_dispatch / op8)` |
| `O50 (complete_object_secondary_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (complete_object_secondary_dispatch / op8)` |
| `O51 (complete_object_secondary_dispatch / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (complete_object_secondary_dispatch / op8)` |
| `O51 (complete_object_secondary_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (complete_object_secondary_dispatch / op8)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O42 (complete_object_secondary_dispatch / op11)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O42 (complete_object_secondary_dispatch / op11)` |
| `O54 (complete_object_secondary_dispatch / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O44 (complete_object_secondary_dispatch / op13)` |
| `O54 (complete_object_secondary_dispatch / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O44 (complete_object_secondary_dispatch / op13)` |
| `O55 (complete_object_secondary_dispatch / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O44 (complete_object_secondary_dispatch / op13)` |
| `O55 (complete_object_secondary_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O44 (complete_object_secondary_dispatch / op13)` |
| `O4 (primary_field_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (primary_field_method / op2)` |
| `O19 (secondary_receiver_adjusting_thunk / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (secondary_receiver_adjusting_thunk / op3)` |
| `O25 (complete_object_health_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O22 (complete_object_health_method / op2)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O34 (complete_object_secondary_dispatch / op3)` |
| `O49 (complete_object_secondary_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O36 (complete_object_secondary_dispatch / op5)` |
| `O51 (complete_object_secondary_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (complete_object_secondary_dispatch / op8)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O42 (complete_object_secondary_dispatch / op11)` |
| `O55 (complete_object_secondary_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O44 (complete_object_secondary_dispatch / op13)` |
| `O52 (complete_object_secondary_dispatch / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O41 (complete_object_secondary_dispatch / op10)` |
| `O56 (complete_object_secondary_dispatch / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O46 (complete_object_secondary_dispatch / op15)` |
| `O53 (complete_object_secondary_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=10) && (true)` | `O41 (complete_object_secondary_dispatch / op10)` |
| `O16 (secondary_receiver_adjusting_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O13 (secondary_receiver_adjusting_thunk / op3)` |
| `O57 (complete_object_secondary_dispatch / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O45 (complete_object_secondary_dispatch / op14)` |
| `O7 (primary_field_method / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (primary_field_method / op2)` |
| `O28 (complete_object_health_method / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O22 (complete_object_health_method / op2)` |
| `O50 (complete_object_secondary_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (complete_object_secondary_dispatch / op8)` |
| `O54 (complete_object_secondary_dispatch / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O44 (complete_object_secondary_dispatch / op13)` |
| `O59 (complete_object_secondary_dispatch / V12)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=10) && (true)` | `O40 (complete_object_secondary_dispatch / op9)` |
| `O15 (secondary_receiver_adjusting_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O12 (secondary_receiver_adjusting_thunk / op2)` |
| `O17 (secondary_receiver_adjusting_thunk / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=15) && (true)` | `O46 (complete_object_secondary_dispatch / op15)` |
| `O53 (complete_object_secondary_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=10) && (true)` | `O41 (complete_object_secondary_dispatch / op10)` |
| `O16 (secondary_receiver_adjusting_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O13 (secondary_receiver_adjusting_thunk / op3)` |
| `O17 (secondary_receiver_adjusting_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O13 (secondary_receiver_adjusting_thunk / op3)` |
| `O15 (secondary_receiver_adjusting_thunk / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O13 (secondary_receiver_adjusting_thunk / op3)` |
| `O59 (complete_object_secondary_dispatch / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=10) && (true)` | `O40 (complete_object_secondary_dispatch / op9)` |
| `O15 (secondary_receiver_adjusting_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O12 (secondary_receiver_adjusting_thunk / op2)` |
| `O57 (complete_object_secondary_dispatch / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=15) && (true)` | `O46 (complete_object_secondary_dispatch / op15)` |
| `O16 (secondary_receiver_adjusting_thunk / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O12 (secondary_receiver_adjusting_thunk / op2)` |
| `O17 (secondary_receiver_adjusting_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O13 (secondary_receiver_adjusting_thunk / op3)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=15) && (true)` | `O45 (complete_object_secondary_dispatch / op14)` |
| `O28 (complete_object_health_method / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O13 (secondary_receiver_adjusting_thunk / op3)` |
| `O57 (complete_object_secondary_dispatch / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=15) && (true)` | `O46 (complete_object_secondary_dispatch / op15)` |
| `O25 (complete_object_health_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O22 (complete_object_health_method / op2)` |
| `O48 (complete_object_secondary_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=15) && (true)` | `O45 (complete_object_secondary_dispatch / op14)` |
| `O25 (complete_object_health_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O21 (complete_object_health_method / op1)` |
| `O28 (complete_object_health_method / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O21 (complete_object_health_method / op1)` |
| `O28 (complete_object_health_method / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | `O21 (complete_object_health_method / op1)` |
| `O50 (complete_object_secondary_dispatch / V3)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O37 (complete_object_secondary_dispatch / op6)` |
| `O50 (complete_object_secondary_dispatch / V3)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O37 (complete_object_secondary_dispatch / op6)` |
| `O54 (complete_object_secondary_dispatch / V7)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O42 (complete_object_secondary_dispatch / op11)` |
| `O54 (complete_object_secondary_dispatch / V7)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O42 (complete_object_secondary_dispatch / op11)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / primary_field_method / G0 +0x8 / 8 bytes / operation primary_field_method O2 / constant address / original guard C0 `true` | field #9 / complete_object_secondary_dispatch / G2 +0x8 / 8 bytes (delta +0x0, may; constant address; context C10: true) | complete_object_secondary_dispatch O6 -> primary_field_method O4 | C4 / complete_object_secondary_dispatch / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=10) && (true)` |
| field #1 / local observation / complete_object_health_method / G1 +0x20 / 8 bytes / operation complete_object_health_method O2 / constant address / original guard C1 `true` | field #10 / secondary_receiver_adjusting_thunk / G11 +0x10 / 8 bytes (delta -0x10, may; constant address; context C11: true) | secondary_receiver_adjusting_thunk O2 -> complete_object_health_method O4 | C3 / secondary_receiver_adjusting_thunk / `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` |
| field #10 / immediate parent #1 / secondary_receiver_adjusting_thunk / G11 +0x10 / 8 bytes / operation complete_object_health_method O2 / constant address / original guard C1 `true` | field #11 / complete_object_secondary_dispatch / G6 +0x10 / 8 bytes (delta +0x0, may; constant address; context C12: true) | complete_object_secondary_dispatch O10 -> secondary_receiver_adjusting_thunk O3 | C5 / complete_object_secondary_dispatch / `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=15) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O28 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F3 | O7 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F3 | O17 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C0 | primary_field_method / F0 | `true` |
| C10 | C4 | complete_object_secondary_dispatch / F3 | `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=10) && (true)` |
| C11 | C1 | complete_object_health_method / F2 | `true` |
| C11 | C3 | secondary_receiver_adjusting_thunk / F1 | `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` |
| C12 | C5 | complete_object_secondary_dispatch / F3 | `callsite(psm-function-sha256-v1-ef3fe26099a67a58305d5ebeb73bb89562f03de26b68cb28722cace4e99f49ce,op=15) && (true)` |
| C12 | C11 | function-neutral | `projected F1 AND(context#3, context#1)` |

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
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O25["F2 / V1"]
  O26["F2 / V2"]
  O27["F2 / V3"]
  O28["F2 / V4"]
  O29["F2 / V5"]
  O30["F2 / V6"]
  O48["F3 / V1"]
  O49["F3 / V2"]
  O50["F3 / V3"]
  O51["F3 / V4"]
  O52["F3 / V5"]
  O53["F3 / V6"]
  O54["F3 / V7"]
  O55["F3 / V8"]
  O56["F3 / V9"]
  O57["F3 / V10"]
  O58["F3 / V11"]
  O59["F3 / V12"]
  O61["F3 / V14"]
  O63["F3 / V16"]
  O65["F3 / V18"]
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O25
  O50 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O51
  O54 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O44| O55
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O15 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O16
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O25
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O25
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O26
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O26
  O26 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O23| O27
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O48
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O48
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O49
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O49
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O50
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O50
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O51
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O51
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O52
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O52
  O59 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O40| O53
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O54
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O54
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O55
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O55
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O56
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O56
  O48 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O45| O57
  O16 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O28
  O16 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O28
  O17 -.->|address expression / delta -16 bytes / address calculation / unspecified to unspecified / c3 / boundary O13| O15
  O53 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O41| O7
  O53 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O41| O7
  O57 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O46| O17
  O57 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O46| O17
  O15 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O12| O16
  O59 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O40| O53
  O48 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O45| O57
  O16 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O28
  O53 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O41| O7
  O57 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O46| O17
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O25
  O15 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O13| O17
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O25
  O28 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O25
  O50 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O51
  O54 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O43| O55
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O25
  O28 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O25
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O25 | unspecified | 1 | `true` | must | 22 |
| address expression / delta +0 bytes | address calculation | O50 | unspecified | O51 | unspecified | 2 | `true` | must | 39 |
| address expression / delta +0 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 44 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| computed dependency | address calculation | O17 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| exact bits | exact identity | O15 | [0,64) | O16 | [0,64) | - | `true` | must | 12 |
| computed dependency | address calculation | O28 | unspecified | O25 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O29 | unspecified | O25 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O30 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O25 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| exact bits | exact identity | O26 | [0,64) | O27 | [0,64) | - | `true` | must | 23 |
| computed dependency | address calculation | O59 | unspecified | O48 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O61 | unspecified | O48 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O59 | unspecified | O49 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O63 | unspecified | O49 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O58 | unspecified | O50 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O59 | unspecified | O50 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O50 | unspecified | O51 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O65 | unspecified | O51 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O58 | unspecified | O52 | unspecified | - | `true` | may | 39 |
| computed dependency | address calculation | O51 | unspecified | O52 | unspecified | - | `true` | may | 39 |
| exact bits | exact identity | O59 | [0,64) | O53 | [0,64) | - | `true` | must | 40 |
| computed dependency | address calculation | O58 | unspecified | O54 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O48 | unspecified | O54 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O54 | unspecified | O55 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O65 | unspecified | O55 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O58 | unspecified | O56 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O55 | unspecified | O56 | unspecified | - | `true` | may | 44 |
| exact bits | exact identity | O48 | [0,64) | O57 | [0,64) | - | `true` | must | 45 |
| call argument | call argument transfer | O16 | [0,64) | O28 | [0,64) | 3 | `true` | may | 13 |
| exact bits | call argument transfer | O16 | [0,64) | O28 | [0,64) | 3 | `true` | may | 13 |
| address expression / delta -16 bytes | address calculation | O17 | unspecified | O15 | unspecified | 3 | `true` | may | 13 |
| call argument | call argument transfer | O53 | [0,64) | O7 | [0,64) | 4 | `true` | may | 41 |
| exact bits | call argument transfer | O53 | [0,64) | O7 | [0,64) | 4 | `true` | may | 41 |
| call argument | call argument transfer | O57 | [0,64) | O17 | [0,64) | 5 | `true` | may | 46 |
| exact bits | call argument transfer | O57 | [0,64) | O17 | [0,64) | 5 | `true` | may | 46 |
| same object | exact identity | O15 | [0,64) | O16 | [0,64) | - | `true` | must | 12 |
| same object | exact identity | O59 | [0,64) | O53 | [0,64) | - | `true` | must | 40 |
| same object | exact identity | O48 | [0,64) | O57 | [0,64) | - | `true` | must | 45 |
| same object | call argument transfer | O16 | [0,64) | O28 | [0,64) | 3 | `true` | may | 13 |
| same object | call argument transfer | O53 | [0,64) | O7 | [0,64) | 4 | `true` | may | 41 |
| same object | call argument transfer | O57 | [0,64) | O17 | [0,64) | 5 | `true` | may | 46 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O25 | unspecified | 1 | `true` | must | 22 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O17 | unspecified | 3 | `true` | may | 13 |
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O25 | unspecified | 1 | `true` | must | 21 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O25 | unspecified | 3 | `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | may | 21 |
| address expression / delta +0 bytes | address calculation | O50 | unspecified | O51 | unspecified | 2 | `true` | must | 38 |
| address expression / delta +0 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 43 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O25 | unspecified | 1 | `true` | must | 21 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O25 | unspecified | 3 | `callsite(psm-function-sha256-v1-88659dc24c18a1b3f11e7e44faebdddfb7ab946ab0a0ed128289185ac0f24668,op=3) && (true)` | may | 21 |

## Independent machine oracle

### MUST

- Two independent vptr STORE/LOAD routes select the primary method and the secondary adjusting thunk.
- The secondary indirect-call receiver is the complete-object address plus 0x10; the thunk's direct callee receives its computed complete-object pointer.
- The health LOAD is recorded at +0x20 from the rebased complete-object origin.

### MAY

- Both image-backed table resolutions retain residual unknown targets because the captured relocations do not prove the runtime call set exhaustive.

### MUST NOT

- The primary and secondary vfptr fields are treated as one pointer field or one table identity.
- The secondary view and the complete object are joined by ExactBits or assigned separate allocation roots because the thunk adjusts the pointer.
- The complete-object health LOAD is attributed unconditionally to secondary-relative offset +0x10.

## Unresolved frontiers

- **opaque_address_root** at `complete_object_secondary_dispatch/O3` / G3 / context C2: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **opaque_address_root** at `complete_object_secondary_dispatch/O5` / G4 / context C2: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **opaque_address_root** at `complete_object_secondary_dispatch/O11` / G6 / context C2: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **object_lifetime_may_have_changed** at `complete_object_secondary_dispatch/O11` / G6 / context C2: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **residual_call_target** at `complete_object_secondary_dispatch/O1` / context C2: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **residual_call_target** at `complete_object_secondary_dispatch/O3` / context C2: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **residual_call_target** at `complete_object_secondary_dispatch/O5` / context C2: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **static_dispatch_runtime_memory_incomplete** at `complete_object_secondary_dispatch/O10` / context C4: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_runtime_memory_incomplete** at `complete_object_secondary_dispatch/O15` / context C5: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `complete_object_secondary_dispatch/O10` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `complete_object_secondary_dispatch/O15` / context C5: The call has an unresolved target alternative; known targets remain indexed separately.
- **may_alias_write** at `complete_object_secondary_dispatch/O6` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **may_alias_write** at `complete_object_secondary_dispatch/O8` / G5 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `complete_object_secondary_dispatch/O11` / G6 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `complete_object_secondary_dispatch/O13` / G7 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
