# ReturnedPointersReachTheirMatchedVirtualDispatches

Two static callsites pass distinct object addresses through one pointer-return bridge. Each exact RAX call effect is retained across the other call and then selects its own image-backed vptr, slot, and indirect method target. The raw graph report includes both return origins so cross-return contamination is visible.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s2-3-returned-pointer-dispatch-feedback-v1` |
| Global DFG target epoch | 6 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 4 / 29 / 41 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 6 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 4 |
| Relations / fields / type uses / frontiers | 89 / 8 / 94 / 9 |
| Source instructions / exact encodings / observed bytes | 29 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `ped_virtual_update` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `vehicle_virtual_update` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `dispatch_returned_receivers` | 0 / 19 | 0 B | partial | `unavailable` | 0 |
| `return_virtual_receiver` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-34407644514322d3...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-215fa67e888ee7e8...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-aab8d1da6f214388...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 96 B / 4 / 4 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x8b0000 (absolute fallback)` | 32 B | `gdf-machine-data-region-sha256-v1-66687aadf862bd77...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-7bd9f104be2c9146...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8b0100 (absolute fallback)` | 32 B | `gdf-machine-data-region-sha256-v1-66687aadf862bd77...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-7bd9f104be2c9146...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8b1000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8b1100 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8b0000 (absolute fallback)` | 8 B | absolute | `ram:0x8b1000 (absolute fallback)` | 0 |
| `ram:0x8b0100 (absolute fallback)` | 8 B | absolute | `ram:0x8b1100 (absolute fallback)` | 0 |
| `ram:0x8b1008 (absolute fallback)` | 8 B | absolute | `ram:0xd94100 (absolute fallback)` | 0 |
| `ram:0x8b1108 (absolute fallback)` | 8 B | absolute | `ram:0xd94200 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `ped_virtual_update` at `ram:0xd94200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `vehicle_virtual_update` at `ram:0xd94100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `dispatch_returned_receivers` at `ram:0xd94300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `return_virtual_receiver` at `ram:0xd94000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O12 | vehicle_virtual_update | `ram:0xd94100` | 6 | yes | no |
| F2/O18 | ped_virtual_update | `ram:0xd94200` | 6 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F2/O9 | F2/O12 | `ram:0x8b0000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:95339333416b...` | absolute relocation |
| F2/O11 | F2/O12 | `ram:0x8b1008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:8e1e1fcfece0...` | absolute relocation |
| F2/O15 | F2/O18 | `ram:0x8b0100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:a136f516f767...` | absolute relocation |
| F2/O17 | F2/O18 | `ram:0x8b1108` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:517f45d9f0d6...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O12"])
  STATIC_FLOW_0_26["dispatch_returned_receivers/O5 / CALL"]
  STATIC_FLOW_0_28["dispatch_returned_receivers/O7 / COPY"]
  STATIC_FLOW_0_26 -->|SSA dependency / must| STATIC_FLOW_0_28
  STATIC_FLOW_0_28["dispatch_returned_receivers/O7 / COPY"]
  STATIC_FLOW_0_29["dispatch_returned_receivers/O8 / INT_ADD"]
  STATIC_FLOW_0_28 -->|SSA dependency / must| STATIC_FLOW_0_29
  STATIC_FLOW_0_29["dispatch_returned_receivers/O8 / INT_ADD"]
  STATIC_FLOW_0_30["dispatch_returned_receivers/O9 / LOAD"]
  STATIC_FLOW_0_29 -->|SSA dependency / must| STATIC_FLOW_0_30
  STATIC_FLOW_0_30["dispatch_returned_receivers/O9 / LOAD"]
  STATIC_FLOW_0_31["dispatch_returned_receivers/O10 / INT_ADD"]
  STATIC_FLOW_0_30 -->|SSA dependency / must| STATIC_FLOW_0_31
  STATIC_FLOW_0_31["dispatch_returned_receivers/O10 / INT_ADD"]
  STATIC_FLOW_0_32["dispatch_returned_receivers/O11 / LOAD"]
  STATIC_FLOW_0_31 -->|SSA dependency / must| STATIC_FLOW_0_32
  STATIC_FLOW_0_32["dispatch_returned_receivers/O11 / LOAD"]
  STATIC_FLOW_0_33["dispatch_returned_receivers/O12 / CALLIND"]
  STATIC_FLOW_0_32 -.->|indirect target / may| STATIC_FLOW_0_33
  STATIC_READ_0_0["ram:0x8b0000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_30
  STATIC_READ_0_1["ram:0x8b1008 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_32
  STATIC_TARGET_0_0(["ram:0xd94100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F2/O18"])
  STATIC_FLOW_1_33["dispatch_returned_receivers/O12 / CALLIND"]
  STATIC_FLOW_1_34["dispatch_returned_receivers/O13 / COPY"]
  STATIC_FLOW_1_33 -->|SSA dependency / must| STATIC_FLOW_1_34
  STATIC_FLOW_1_34["dispatch_returned_receivers/O13 / COPY"]
  STATIC_FLOW_1_35["dispatch_returned_receivers/O14 / INT_ADD"]
  STATIC_FLOW_1_34 -->|SSA dependency / must| STATIC_FLOW_1_35
  STATIC_FLOW_1_35["dispatch_returned_receivers/O14 / INT_ADD"]
  STATIC_FLOW_1_36["dispatch_returned_receivers/O15 / LOAD"]
  STATIC_FLOW_1_35 -->|SSA dependency / must| STATIC_FLOW_1_36
  STATIC_FLOW_1_36["dispatch_returned_receivers/O15 / LOAD"]
  STATIC_FLOW_1_37["dispatch_returned_receivers/O16 / INT_ADD"]
  STATIC_FLOW_1_36 -->|SSA dependency / must| STATIC_FLOW_1_37
  STATIC_FLOW_1_37["dispatch_returned_receivers/O16 / INT_ADD"]
  STATIC_FLOW_1_38["dispatch_returned_receivers/O17 / LOAD"]
  STATIC_FLOW_1_37 -->|SSA dependency / must| STATIC_FLOW_1_38
  STATIC_FLOW_1_38["dispatch_returned_receivers/O17 / LOAD"]
  STATIC_FLOW_1_39["dispatch_returned_receivers/O18 / CALLIND"]
  STATIC_FLOW_1_38 -.->|indirect target / may| STATIC_FLOW_1_39
  STATIC_READ_1_0["ram:0x8b0100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_36
  STATIC_READ_1_1["ram:0x8b1108 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_38
  STATIC_TARGET_1_0(["ram:0xd94200"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function return_virtual_receiver

Entry: `ram:0xd94000`; graph revision: 1; operations: 2; values: 3.

### Independent source-model oracle

```c
template <class T> T *return_virtual_receiver(T *value) {
    return value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94000 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0xd94001 | 0 | RETURN | - | const:0x0:8 |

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

## Function vehicle_virtual_update

Entry: `ram:0xd94100`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
struct fx_VehicleImage { void **vptr; unsigned long long marker; unsigned long long vehicle_payload; };
unsigned long long vehicle_virtual_update(fx_VehicleImage *self) {
    return self->vehicle_payload; // field at +0x10
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94100 | 0 | INT_ADD | unique:0xd94200:8 | register:0x8:8, const:0x10:8 |
| ram:0xd94101 | 0 | LOAD | unique:0xd94208:8 | const:0x1:8, unique:0xd94200:8 |
| ram:0xd94102 | 0 | COPY | register:0x0:8 | unique:0xd94208:8 |
| ram:0xd94103 | 0 | RETURN | - | const:0x0:8 |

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

## Function ped_virtual_update

Entry: `ram:0xd94200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
struct fx_PedImage { void **vptr; unsigned long long marker; unsigned long long reserved_0x10; unsigned int ped_payload; };
unsigned int ped_virtual_update(fx_PedImage *self) {
    return self->ped_payload; // field at +0x18
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94200 | 0 | INT_ADD | unique:0xd94300:8 | register:0x8:8, const:0x18:8 |
| ram:0xd94201 | 0 | LOAD | unique:0xd94308:4 | const:0x1:8, unique:0xd94300:8 |
| ram:0xd94202 | 0 | COPY | register:0x0:8 | unique:0xd94308:4 |
| ram:0xd94203 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 24 | no |

## Function dispatch_returned_receivers

Entry: `ram:0xd94300`; graph revision: 4; operations: 19; values: 24.

### Independent source-model oracle

```c
void dispatch_returned_receivers(void) {
    fx_VehicleImage *vehicle = return_virtual_receiver((fx_VehicleImage *)0x8b0000); // call site 1
    fx_PedImage *ped = return_virtual_receiver((fx_PedImage *)0x8b0100); // call site 2
    vehicle->vptr[1](vehicle); // follows only call site's returned vehicle pointer
    ped->vptr[1](ped);         // follows only call site's returned ped pointer
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd94300 | 0 | COPY | register:0x8:8 | const:0x8b0000:8 |
| ram:0xd94301 | 0 | CALL | - | const:0xd94000:8 |
| ram:0xd94302 | 0 | COPY | register:0x30:8 | register:0x0:8 |
| ram:0xd94303 | 0 | COPY | register:0x8:8 | const:0x8b0100:8 |
| ram:0xd94304 | 0 | CALL | - | const:0xd94000:8 |
| ram:0xd94305 | 0 | COPY | register:0x38:8 | register:0x0:8 |
| ram:0xd94306 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0xd94307 | 0 | INT_ADD | unique:0xd94400:8 | register:0x8:8, const:0x0:8 |
| ram:0xd94308 | 0 | LOAD | unique:0xd94408:8 | const:0x1:8, unique:0xd94400:8 |
| ram:0xd94309 | 0 | INT_ADD | unique:0xd94410:8 | unique:0xd94408:8, const:0x8:8 |
| ram:0xd9430a | 0 | LOAD | unique:0xd94418:8 | const:0x1:8, unique:0xd94410:8 |
| ram:0xd9430b | 0 | CALLIND | - | unique:0xd94418:8 |
| ram:0xd9430c | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0xd9430d | 0 | INT_ADD | unique:0xd94420:8 | register:0x8:8, const:0x0:8 |
| ram:0xd9430e | 0 | LOAD | unique:0xd94428:8 | const:0x1:8, unique:0xd94420:8 |
| ram:0xd9430f | 0 | INT_ADD | unique:0xd94430:8 | unique:0xd94428:8, const:0x8:8 |
| ram:0xd94310 | 0 | LOAD | unique:0xd94438:8 | const:0x1:8, unique:0xd94430:8 |
| ram:0xd94311 | 0 | CALLIND | - | unique:0xd94438:8 |
| ram:0xd94312 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  B_F3_4["block 4"]
  B_F3_5["block 5"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / unconditional| B_F3_2
  B_F3_2 -->|e3 / unconditional| B_F3_3
  B_F3_3 -->|e4 / unconditional| B_F3_4
  B_F3_4 -->|e5 / unconditional| B_F3_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |
| 4 | 3 | 4 | `true` | no |
| 5 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 9 | 8 bytes | read | 0 | yes |
| 2 | 11 | 8 bytes | read | 8 | yes |
| 3 | 15 | 8 bytes | read | 0 | yes |
| 4 | 17 | 8 bytes | read | 8 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O16 (F1/V2), O17 (F1/V3) |
| 1 | O41 (F2/V1), O46 (F2/V6) |
| 2 | O42 (F2/V2), O48 (F2/V8) |
| 3 | O43 (F2/V3), O49 (F2/V9) |
| 4 | O44 (F2/V4), O54 (F2/V14) |
| 5 | O45 (F2/V5), O59 (F2/V19) |
| 6 | O47 (F2/V7), O61 (F2/V21) |
| 7 | O67 (F3/V1), O68 (F3/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O16, O17 | `copy.same-width.bits.v1` |
| 1 | O41, O46 | `copy.same-width.bits.v1` |
| 2 | O42, O48 | `copy.same-width.bits.v1` |
| 3 | O43, O49 | `copy.same-width.bits.v1` |
| 4 | O44, O54 | `copy.same-width.bits.v1` |
| 5 | O45, O59 | `copy.same-width.bits.v1` |
| 6 | O47, O61 | `copy.same-width.bits.v1` |
| 7 | O67, O68 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G3 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G5 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G8 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O12 / actual O9 / delta 0 |
| G9 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O18 / actual O14 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G9 | 1 | yes | +0x18/4B / R | F0, F6 |
| S1 | G1, G8 | 1 | yes | +0x10/8B / R | F1, F7 |
| S2 | G2, G4 | 1 | yes | +0x0/8B / R / data pointer | F2, F4 |
| S3 | G3, G5 | 1 | yes | +0x8/8B / R / code pointer | F3, F5 |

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
| G17 | unknown origin | - | - | unknown |
| G18 | unknown origin | - | - | unknown |
| G19 | unknown origin | - | - | unknown |
| G20 | unknown origin | - | - | unknown |
| G21 | unknown origin | - | - | unknown |
| G22 | unknown origin | - | - | unknown |
| G23 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (ped_virtual_update / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (ped_virtual_update / op2)` |
| `O7 (ped_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (ped_virtual_update / op2)` |
| `O4 (ped_virtual_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (ped_virtual_update / op2)` |
| `O4 (ped_virtual_update / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (ped_virtual_update / op2)` |
| `O18 (vehicle_virtual_update / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (vehicle_virtual_update / op2)` |
| `O18 (vehicle_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (vehicle_virtual_update / op2)` |
| `O15 (vehicle_virtual_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (vehicle_virtual_update / op2)` |
| `O15 (vehicle_virtual_update / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (vehicle_virtual_update / op2)` |
| `O43 (dispatch_returned_receivers / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O43 (dispatch_returned_receivers / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O50 (dispatch_returned_receivers / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O50 (dispatch_returned_receivers / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O51 (dispatch_returned_receivers / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O32 (dispatch_returned_receivers / op11)` |
| `O51 (dispatch_returned_receivers / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O32 (dispatch_returned_receivers / op11)` |
| `O52 (dispatch_returned_receivers / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O32 (dispatch_returned_receivers / op11)` |
| `O52 (dispatch_returned_receivers / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O32 (dispatch_returned_receivers / op11)` |
| `O44 (dispatch_returned_receivers / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O44 (dispatch_returned_receivers / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O55 (dispatch_returned_receivers / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O55 (dispatch_returned_receivers / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O56 (dispatch_returned_receivers / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O38 (dispatch_returned_receivers / op17)` |
| `O56 (dispatch_returned_receivers / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O38 (dispatch_returned_receivers / op17)` |
| `O57 (dispatch_returned_receivers / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O38 (dispatch_returned_receivers / op17)` |
| `O57 (dispatch_returned_receivers / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O38 (dispatch_returned_receivers / op17)` |
| `O4 (ped_virtual_update / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (ped_virtual_update / op2)` |
| `O15 (vehicle_virtual_update / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (vehicle_virtual_update / op2)` |
| `O50 (dispatch_returned_receivers / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O52 (dispatch_returned_receivers / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O32 (dispatch_returned_receivers / op11)` |
| `O55 (dispatch_returned_receivers / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O57 (dispatch_returned_receivers / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O38 (dispatch_returned_receivers / op17)` |
| `O60 (dispatch_returned_receivers / V20)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23 (dispatch_returned_receivers / op2)` |
| `O60 (dispatch_returned_receivers / V20)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O26 (dispatch_returned_receivers / op5)` |
| `O53 (dispatch_returned_receivers / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O33 (dispatch_returned_receivers / op12)` |
| `O58 (dispatch_returned_receivers / V18)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O39 (dispatch_returned_receivers / op18)` |
| `O54 (dispatch_returned_receivers / V14)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O39 (dispatch_returned_receivers / op18)` |
| `O49 (dispatch_returned_receivers / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O33 (dispatch_returned_receivers / op12)` |
| `O49 (dispatch_returned_receivers / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O28 (dispatch_returned_receivers / op7)` |
| `O46 (dispatch_returned_receivers / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696) && true)` | `O26 (dispatch_returned_receivers / op5)` |
| `O49 (dispatch_returned_receivers / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O54 (dispatch_returned_receivers / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O34 (dispatch_returned_receivers / op13)` |
| `O48 (dispatch_returned_receivers / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (target(vehicle_virtual_update@ram:14237952) && true)` | `O33 (dispatch_returned_receivers / op12)` |
| `O54 (dispatch_returned_receivers / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O7 (ped_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (ped_virtual_update / op2)` |
| `O18 (vehicle_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (vehicle_virtual_update / op2)` |
| `O49 (dispatch_returned_receivers / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O51 (dispatch_returned_receivers / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O32 (dispatch_returned_receivers / op11)` |
| `O54 (dispatch_returned_receivers / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O56 (dispatch_returned_receivers / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O38 (dispatch_returned_receivers / op17)` |
| `O44 (dispatch_returned_receivers / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O34 (dispatch_returned_receivers / op13)` |
| `O43 (dispatch_returned_receivers / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O28 (dispatch_returned_receivers / op7)` |
| `O18 (vehicle_virtual_update / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O33 (dispatch_returned_receivers / op12)` |
| `O41 (dispatch_returned_receivers / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696) && true)` | `O24 (dispatch_returned_receivers / op3)` |
| `O7 (ped_virtual_update / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O39 (dispatch_returned_receivers / op18)` |
| `O42 (dispatch_returned_receivers / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (target(vehicle_virtual_update@ram:14237952) && true)` | `O27 (dispatch_returned_receivers / op6)` |
| `O54 (dispatch_returned_receivers / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O39 (dispatch_returned_receivers / op18)` |
| `O49 (dispatch_returned_receivers / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O33 (dispatch_returned_receivers / op12)` |
| `O43 (dispatch_returned_receivers / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O28 (dispatch_returned_receivers / op7)` |
| `O44 (dispatch_returned_receivers / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O34 (dispatch_returned_receivers / op13)` |
| `O15 (vehicle_virtual_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O12 (vehicle_virtual_update / op2)` |
| `O67 (return_virtual_receiver / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (target(return_virtual_receiver@ram:14237696))` | `O23 (dispatch_returned_receivers / op2)` |
| `O4 (ped_virtual_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (ped_virtual_update / op2)` |
| `O67 (return_virtual_receiver / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696))` | `O26 (dispatch_returned_receivers / op5)` |
| `O44 (dispatch_returned_receivers / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O34 (dispatch_returned_receivers / op13)` |
| `O43 (dispatch_returned_receivers / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O28 (dispatch_returned_receivers / op7)` |
| `O46 (dispatch_returned_receivers / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696) && true)` | `O26 (dispatch_returned_receivers / op5)` |
| `O48 (dispatch_returned_receivers / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (target(vehicle_virtual_update@ram:14237952) && true)` | `O33 (dispatch_returned_receivers / op12)` |
| `O68 (return_virtual_receiver / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (target(return_virtual_receiver@ram:14237696))` | `O65 (return_virtual_receiver / op1)` |
| `O68 (return_virtual_receiver / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696))` | `O65 (return_virtual_receiver / op1)` |
| `O41 (dispatch_returned_receivers / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696) && true)` | `O24 (dispatch_returned_receivers / op3)` |
| `O42 (dispatch_returned_receivers / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (target(vehicle_virtual_update@ram:14237952) && true)` | `O27 (dispatch_returned_receivers / op6)` |
| `O45 (dispatch_returned_receivers / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (true)` | `O23 (dispatch_returned_receivers / op2)` |
| `O47 (dispatch_returned_receivers / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (true)` | `O26 (dispatch_returned_receivers / op5)` |
| `O67 (return_virtual_receiver / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (target(return_virtual_receiver@ram:14237696))` | `O23 (dispatch_returned_receivers / op2)` |
| `O67 (return_virtual_receiver / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696))` | `O26 (dispatch_returned_receivers / op5)` |
| `O59 (dispatch_returned_receivers / V19)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (true)` | `O22 (dispatch_returned_receivers / op1)` |
| `O61 (dispatch_returned_receivers / V21)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (true)` | `O25 (dispatch_returned_receivers / op4)` |
| `O68 (return_virtual_receiver / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (target(return_virtual_receiver@ram:14237696))` | `O65 (return_virtual_receiver / op1)` |
| `O68 (return_virtual_receiver / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696))` | `O65 (return_virtual_receiver / op1)` |
| `O45 (dispatch_returned_receivers / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (true)` | `O23 (dispatch_returned_receivers / op2)` |
| `O47 (dispatch_returned_receivers / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (true)` | `O26 (dispatch_returned_receivers / op5)` |
| `O59 (dispatch_returned_receivers / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (true)` | `O22 (dispatch_returned_receivers / op1)` |
| `O61 (dispatch_returned_receivers / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (true)` | `O25 (dispatch_returned_receivers / op4)` |
| `O4 (ped_virtual_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O0 (ped_virtual_update / op1)` |
| `O7 (ped_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O0 (ped_virtual_update / op1)` |
| `O15 (vehicle_virtual_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O11 (vehicle_virtual_update / op1)` |
| `O18 (vehicle_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O11 (vehicle_virtual_update / op1)` |
| `O7 (ped_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O0 (ped_virtual_update / op1)` |
| `O18 (vehicle_virtual_update / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O11 (vehicle_virtual_update / op1)` |
| `O50 (dispatch_returned_receivers / V10)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | `O29 (dispatch_returned_receivers / op8)` |
| `O55 (dispatch_returned_receivers / V15)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | `O35 (dispatch_returned_receivers / op14)` |
| `O51 (dispatch_returned_receivers / V11)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O51 (dispatch_returned_receivers / V11)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O30 (dispatch_returned_receivers / op9)` |
| `O56 (dispatch_returned_receivers / V16)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |
| `O56 (dispatch_returned_receivers / V16)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O36 (dispatch_returned_receivers / op15)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / ped_virtual_update / G0 +0x18 / 4 bytes / operation ped_virtual_update O2 / constant address / original guard C0 `true` | field #6 / dispatch_returned_receivers / G9 +0x18 / 4 bytes (delta +0x0, may; constant address; context C17: true) | dispatch_returned_receivers O14 -> ped_virtual_update O4 | C10 / dispatch_returned_receivers / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` |
| field #1 / local observation / vehicle_virtual_update / G1 +0x10 / 8 bytes / operation vehicle_virtual_update O2 / constant address / original guard C1 `true` | field #7 / dispatch_returned_receivers / G8 +0x10 / 8 bytes (delta +0x0, may; constant address; context C18: true) | dispatch_returned_receivers O9 -> vehicle_virtual_update O4 | C8 / dispatch_returned_receivers / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` |
| field #2 / local observation / dispatch_returned_receivers / G2 +0x0 / 8 bytes / operation dispatch_returned_receivers O9 / constant address / original guard C2 `true` | — | dispatch_returned_receivers O6 -> dispatch_returned_receivers O3 | C7 / dispatch_returned_receivers / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696) && true)` |
| field #4 / local observation / dispatch_returned_receivers / G4 +0x0 / 8 bytes / operation dispatch_returned_receivers O15 / constant address / original guard C2 `true` | — | dispatch_returned_receivers O8 -> dispatch_returned_receivers O4 | C9 / dispatch_returned_receivers / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (target(vehicle_virtual_update@ram:14237952) && true)` |
| field #6 / immediate parent #0 / dispatch_returned_receivers / G9 +0x18 / 4 bytes / operation ped_virtual_update O2 / constant address / original guard C0 `true` | — | return_virtual_receiver O1 -> dispatch_returned_receivers O2 | C6 / dispatch_returned_receivers / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=5) && (target(return_virtual_receiver@ram:14237696))` |
| field #7 / immediate parent #1 / dispatch_returned_receivers / G8 +0x10 / 8 bytes / operation vehicle_virtual_update O2 / constant address / original guard C1 `true` | — | return_virtual_receiver O1 -> dispatch_returned_receivers O1 | C4 / dispatch_returned_receivers / `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=2) && (target(return_virtual_receiver@ram:14237696))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | O68 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O41 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O68 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F2 | O42 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F2 | O43 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F2 | O18 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F2 | O44 | - | - | No typed atoms | - | - | - | - |
| C10 | 0 | yes | F2 | O7 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C17 | C0 | ped_virtual_update / F0 | `true` |
| C17 | C10 | dispatch_returned_receivers / F2 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` |
| C18 | C1 | vehicle_virtual_update / F1 | `true` |
| C18 | C8 | dispatch_returned_receivers / F2 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O9["F0 / V6"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O19["F1 / V5"]
  O20["F1 / V6"]
  O41["F2 / V1"]
  O42["F2 / V2"]
  O43["F2 / V3"]
  O44["F2 / V4"]
  O45["F2 / V5"]
  O46["F2 / V6"]
  O47["F2 / V7"]
  O48["F2 / V8"]
  O49["F2 / V9"]
  O50["F2 / V10"]
  O51["F2 / V11"]
  O52["F2 / V12"]
  O53["F2 / V13"]
  O54["F2 / V14"]
  O55["F2 / V15"]
  O56["F2 / V16"]
  O57["F2 / V17"]
  O58["F2 / V18"]
  O59["F2 / V19"]
  O61["F2 / V21"]
  O62["F2 / V22"]
  O63["F2 / V23"]
  O64["F2 / V24"]
  O67["F3 / V1"]
  O68["F3 / V2"]
  O7 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O49 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O50
  O51 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O32| O52
  O54 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O36| O55
  O56 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O57
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O17
  O59 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O22| O45
  O41 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O46
  O61 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O25| O47
  O42 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27| O48
  O43 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O28| O49
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O50
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O50
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O51
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O51
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O52
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O52
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O53
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O53
  O44 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O34| O54
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O55
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O55
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O56
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O56
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O57
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O57
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O58
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O58
  O68 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O65| O67
  O45 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O68
  O45 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O68
  O67 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O23| O41
  O67 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O23| O41
  O47 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O26| O68
  O47 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O26| O68
  O67 -.->|call return / call return transfer / 0..64 to 0..64 / c6 / boundary O26| O42
  O67 -.->|exact bits / call return transfer / 0..64 to 0..64 / c6 / boundary O26| O42
  O46 -.->|call return / call return transfer / 0..64 to 0..64 / c7 / boundary O26| O43
  O46 -.->|exact bits / call return transfer / 0..64 to 0..64 / c7 / boundary O26| O43
  O49 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O33| O18
  O49 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O33| O18
  O48 -.->|call return / call return transfer / 0..64 to 0..64 / c9 / boundary O33| O44
  O48 -.->|exact bits / call return transfer / 0..64 to 0..64 / c9 / boundary O33| O44
  O54 -.->|call argument / call argument transfer / 0..64 to 0..64 / c10 / boundary O39| O7
  O54 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c10 / boundary O39| O7
  O59 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O22| O45
  O41 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O24| O46
  O61 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O25| O47
  O42 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O27| O48
  O43 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O28| O49
  O44 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O34| O54
  O68 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O65| O67
  O45 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O68
  O67 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O23| O41
  O47 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O26| O68
  O67 -.->|same object / call return transfer / 0..64 to 0..64 / c6 / boundary O26| O42
  O46 -.->|same object / call return transfer / 0..64 to 0..64 / c7 / boundary O26| O43
  O49 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O33| O18
  O48 -.->|same object / call return transfer / 0..64 to 0..64 / c9 / boundary O33| O44
  O54 -.->|same object / call argument transfer / 0..64 to 0..64 / c10 / boundary O39| O7
  O7 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O51 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O32| O52
  O56 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O57
  O7 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O0| O4
  O18 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O18 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O11| O15
  O49 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O50
  O49 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c8 / boundary O29| O50
  O51 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O52
  O54 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O55
  O54 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c10 / boundary O35| O55
  O56 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O57
  O7 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O0| O4
  O18 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O18 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O11| O15
  O51 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O52
  O56 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O57
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +24 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +0 bytes | address calculation | O49 | unspecified | O50 | unspecified | 2 | `true` | must | 30 |
| address expression / delta +8 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 32 |
| address expression / delta +0 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 36 |
| address expression / delta +8 bytes | address calculation | O56 | unspecified | O57 | unspecified | 2 | `true` | must | 38 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O19 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O20 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O16 | [0,64) | O17 | [0,64) | - | `true` | must | 13 |
| exact bits | exact identity | O59 | [0,64) | O45 | [0,64) | - | `true` | must | 22 |
| exact bits | exact identity | O41 | [0,64) | O46 | [0,64) | - | `true` | must | 24 |
| exact bits | exact identity | O61 | [0,64) | O47 | [0,64) | - | `true` | must | 25 |
| exact bits | exact identity | O42 | [0,64) | O48 | [0,64) | - | `true` | must | 27 |
| exact bits | exact identity | O43 | [0,64) | O49 | [0,64) | - | `true` | must | 28 |
| computed dependency | address calculation | O49 | unspecified | O50 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O62 | unspecified | O50 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O63 | unspecified | O51 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O50 | unspecified | O51 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O51 | unspecified | O52 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O64 | unspecified | O52 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O63 | unspecified | O53 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O52 | unspecified | O53 | unspecified | - | `true` | may | 32 |
| exact bits | exact identity | O44 | [0,64) | O54 | [0,64) | - | `true` | must | 34 |
| computed dependency | address calculation | O54 | unspecified | O55 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O62 | unspecified | O55 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O63 | unspecified | O56 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O55 | unspecified | O56 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O56 | unspecified | O57 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O64 | unspecified | O57 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O63 | unspecified | O58 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O57 | unspecified | O58 | unspecified | - | `true` | may | 38 |
| exact bits | exact identity | O68 | [0,64) | O67 | [0,64) | - | `true` | must | 65 |
| call argument | call argument transfer | O45 | [0,64) | O68 | [0,64) | 3 | `true` | may | 23 |
| exact bits | call argument transfer | O45 | [0,64) | O68 | [0,64) | 3 | `true` | may | 23 |
| call return | call return transfer | O67 | [0,64) | O41 | [0,64) | 4 | `target(return_virtual_receiver@ram:14237696)` | may | 23 |
| exact bits | call return transfer | O67 | [0,64) | O41 | [0,64) | 4 | `target(return_virtual_receiver@ram:14237696)` | may | 23 |
| call argument | call argument transfer | O47 | [0,64) | O68 | [0,64) | 5 | `true` | may | 26 |
| exact bits | call argument transfer | O47 | [0,64) | O68 | [0,64) | 5 | `true` | may | 26 |
| call return | call return transfer | O67 | [0,64) | O42 | [0,64) | 6 | `target(return_virtual_receiver@ram:14237696)` | may | 26 |
| exact bits | call return transfer | O67 | [0,64) | O42 | [0,64) | 6 | `target(return_virtual_receiver@ram:14237696)` | may | 26 |
| call return | call return transfer | O46 | [0,64) | O43 | [0,64) | 7 | `target(return_virtual_receiver@ram:14237696) && true` | may | 26 |
| exact bits | call return transfer | O46 | [0,64) | O43 | [0,64) | 7 | `target(return_virtual_receiver@ram:14237696) && true` | may | 26 |
| call argument | call argument transfer | O49 | [0,64) | O18 | [0,64) | 8 | `true` | may | 33 |
| exact bits | call argument transfer | O49 | [0,64) | O18 | [0,64) | 8 | `true` | may | 33 |
| call return | call return transfer | O48 | [0,64) | O44 | [0,64) | 9 | `target(vehicle_virtual_update@ram:14237952) && true` | may | 33 |
| exact bits | call return transfer | O48 | [0,64) | O44 | [0,64) | 9 | `target(vehicle_virtual_update@ram:14237952) && true` | may | 33 |
| call argument | call argument transfer | O54 | [0,64) | O7 | [0,64) | 10 | `true` | may | 39 |
| exact bits | call argument transfer | O54 | [0,64) | O7 | [0,64) | 10 | `true` | may | 39 |
| same object | exact identity | O59 | [0,64) | O45 | [0,64) | - | `true` | must | 22 |
| same object | exact identity | O41 | [0,64) | O46 | [0,64) | - | `true` | must | 24 |
| same object | exact identity | O61 | [0,64) | O47 | [0,64) | - | `true` | must | 25 |
| same object | exact identity | O42 | [0,64) | O48 | [0,64) | - | `true` | must | 27 |
| same object | exact identity | O43 | [0,64) | O49 | [0,64) | - | `true` | must | 28 |
| same object | exact identity | O44 | [0,64) | O54 | [0,64) | - | `true` | must | 34 |
| same object | exact identity | O68 | [0,64) | O67 | [0,64) | - | `true` | must | 65 |
| same object | call argument transfer | O45 | [0,64) | O68 | [0,64) | 3 | `true` | may | 23 |
| same object | call return transfer | O67 | [0,64) | O41 | [0,64) | 4 | `target(return_virtual_receiver@ram:14237696)` | may | 23 |
| same object | call argument transfer | O47 | [0,64) | O68 | [0,64) | 5 | `true` | may | 26 |
| same object | call return transfer | O67 | [0,64) | O42 | [0,64) | 6 | `target(return_virtual_receiver@ram:14237696)` | may | 26 |
| same object | call return transfer | O46 | [0,64) | O43 | [0,64) | 7 | `target(return_virtual_receiver@ram:14237696) && true` | may | 26 |
| same object | call argument transfer | O49 | [0,64) | O18 | [0,64) | 8 | `true` | may | 33 |
| same object | call return transfer | O48 | [0,64) | O44 | [0,64) | 9 | `target(vehicle_virtual_update@ram:14237952) && true` | may | 33 |
| same object | call argument transfer | O54 | [0,64) | O7 | [0,64) | 10 | `true` | may | 39 |
| subobject / delta +24 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +8 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 32 |
| subobject / delta +8 bytes | address calculation | O56 | unspecified | O57 | unspecified | 2 | `true` | must | 38 |
| address expression / delta +24 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +24 bytes | address calculation | O7 | unspecified | O4 | unspecified | 10 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | may | 0 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 8 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | may | 11 |
| address expression / delta +0 bytes | address calculation | O49 | unspecified | O50 | unspecified | 2 | `true` | must | 29 |
| address expression / delta +0 bytes | address calculation | O49 | unspecified | O50 | unspecified | 8 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | may | 29 |
| address expression / delta +8 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 31 |
| address expression / delta +0 bytes | address calculation | O54 | unspecified | O55 | unspecified | 2 | `true` | must | 35 |
| address expression / delta +0 bytes | address calculation | O54 | unspecified | O55 | unspecified | 10 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | may | 35 |
| address expression / delta +8 bytes | address calculation | O56 | unspecified | O57 | unspecified | 2 | `true` | must | 37 |
| subobject / delta +24 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +24 bytes | address calculation | O7 | unspecified | O4 | unspecified | 10 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=18) && (true)` | may | 0 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 8 | `callsite(psm-function-sha256-v1-e43d29294bce30c6f15f7da8b3b66d63eefab2a9b4e55c4215b362545da5ebcd,op=12) && (true)` | may | 11 |
| subobject / delta +8 bytes | address calculation | O51 | unspecified | O52 | unspecified | 2 | `true` | must | 31 |
| subobject / delta +8 bytes | address calculation | O56 | unspecified | O57 | unspecified | 2 | `true` | must | 37 |

## Independent machine oracle

### MUST

- Both direct calls resolve RCX from distinct object-image addresses and map their RAX effects to the same static bridge copy under separate callsite identities.
- The first returned pointer reaches only the vehicle vptr/slot target and the vehicle method candidate.
- The second returned pointer reaches only the ped vptr/slot target and the ped method candidate.

### MAY

- Both indirect target facts retain residual unknown because a concrete relocation candidate is not a proof that all runtime targets are known.

### MUST NOT

- The first return reaches the second object's target LOAD or CALLIND.
- The second return reaches the first object's target LOAD or CALLIND.
- The shared bridge body implies both runtime calls returned the same object.

## Unresolved frontiers

- **static_dispatch_call_return_not_must** at `dispatch_returned_receivers/O12`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **residual_unknown_call_target** at `dispatch_returned_receivers/O18` / context C10: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `dispatch_returned_receivers/O12`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `dispatch_returned_receivers/V4` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **call_target_residual_unknown** at `dispatch_returned_receivers/O18` / context C10: The call has an unresolved target alternative; known targets remain indexed separately.
- **unknown_call_or_memory_history** at `dispatch_returned_receivers/O9` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `dispatch_returned_receivers/O11` / G3 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `dispatch_returned_receivers/O15` / G4 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `dispatch_returned_receivers/O17` / G5 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
