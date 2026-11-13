# RelocationBackedVirtualDispatchClassRecovery

A receiver vptr and a vtable slot are loaded from a read-only image region. Exact relocations identify one installed candidate in the PSM query view while preserving residual uncertainty. Repointing the slot changes the next model without mutating the caller's canonical graph or the shared Global DFG target registry.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `relocation-virtual-dispatch-fixture-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 4 / 18 / 28 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 6 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 45 / 8 / 34 / 6 |
| Source instructions / exact encodings / observed bytes | 18 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `relocation_virtual_method_B` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relocation_virtual_method_A` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relocation_virtual_dispatch_caller` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `relative_relocation_virtual_dispatch_caller` | 0 / 7 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-d68be057368e01fe...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-5d004043dc792e4b...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-5da5f06b4db558f1...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 784 B / 1 / 4 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xa00000 (absolute fallback)` | 784 B | `gdf-machine-data-region-sha256-v1-0c37ddc45244523c...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-8a8c9f5731c794d4...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xa00000 (absolute fallback)` | 8 B | absolute | `ram:0xa00100 (absolute fallback)` | 0 |
| `ram:0xa00108 (absolute fallback)` | 8 B | absolute | `ram:0xa20000 (absolute fallback)` | 0 |
| `ram:0xa00200 (absolute fallback)` | 8 B | absolute | `ram:0xa00300 (absolute fallback)` | 0 |
| `ram:0xa00308 (absolute fallback)` | 4 B | relative-to-place | `ram:0xa30000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `relocation_virtual_method_B` at `ram:0xa30000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relocation_virtual_method_A` at `ram:0xa20000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relocation_virtual_dispatch_caller` at `ram:0xa10000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relative_relocation_virtual_dispatch_caller` at `ram:0xa11000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O4 | relocation_virtual_method_A | `ram:0xa20000` | 3 | yes | yes |
| F3/O6 | relocation_virtual_method_B | `ram:0xa30000` | 6 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F2/O1 | F2/O4 | `ram:0xa00000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:23af5253ad9a...` | absolute relocation |
| F2/O3 | F2/O4 | `ram:0xa00108` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:f9e3d499e911...` | absolute relocation |
| F3/O1 | F3/O6 | `ram:0xa00200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:f370c09e6c90...` | absolute relocation |
| F3/O3 | F3/O6 | `ram:0xa00308` | 4 bytes | 4 / 4 bytes | read-only, non-executable | relative-to-place | `sha256:3cd63eb24dec...` | place-relative relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O4"])
  STATIC_FLOW_0_18["relocation_virtual_dispatch_caller/O1 / LOAD"]
  STATIC_FLOW_0_19["relocation_virtual_dispatch_caller/O2 / INT_ADD"]
  STATIC_FLOW_0_18 -->|SSA dependency / must| STATIC_FLOW_0_19
  STATIC_FLOW_0_19["relocation_virtual_dispatch_caller/O2 / INT_ADD"]
  STATIC_FLOW_0_20["relocation_virtual_dispatch_caller/O3 / LOAD"]
  STATIC_FLOW_0_19 -->|SSA dependency / must| STATIC_FLOW_0_20
  STATIC_FLOW_0_20["relocation_virtual_dispatch_caller/O3 / LOAD"]
  STATIC_FLOW_0_21["relocation_virtual_dispatch_caller/O4 / CALLIND"]
  STATIC_FLOW_0_20 -->|indirect target / must| STATIC_FLOW_0_21
  STATIC_READ_0_0["ram:0xa00000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_18
  STATIC_READ_0_1["ram:0xa00108 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_20
  STATIC_TARGET_0_0(["ram:0xa20000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F3/O6"])
  STATIC_FLOW_1_30["relative_relocation_virtual_dispatch_caller/O1 / LOAD"]
  STATIC_FLOW_1_31["relative_relocation_virtual_dispatch_caller/O2 / INT_ADD"]
  STATIC_FLOW_1_30 -->|SSA dependency / must| STATIC_FLOW_1_31
  STATIC_FLOW_1_31["relative_relocation_virtual_dispatch_caller/O2 / INT_ADD"]
  STATIC_FLOW_1_32["relative_relocation_virtual_dispatch_caller/O3 / LOAD"]
  STATIC_FLOW_1_31 -->|SSA dependency / must| STATIC_FLOW_1_32
  STATIC_FLOW_1_32["relative_relocation_virtual_dispatch_caller/O3 / LOAD"]
  STATIC_FLOW_1_33["relative_relocation_virtual_dispatch_caller/O4 / INT_SEXT"]
  STATIC_FLOW_1_32 -->|SSA dependency / must| STATIC_FLOW_1_33
  STATIC_FLOW_1_31["relative_relocation_virtual_dispatch_caller/O2 / INT_ADD"]
  STATIC_FLOW_1_34["relative_relocation_virtual_dispatch_caller/O5 / INT_ADD"]
  STATIC_FLOW_1_31 -->|SSA dependency / must| STATIC_FLOW_1_34
  STATIC_FLOW_1_33["relative_relocation_virtual_dispatch_caller/O4 / INT_SEXT"]
  STATIC_FLOW_1_34["relative_relocation_virtual_dispatch_caller/O5 / INT_ADD"]
  STATIC_FLOW_1_33 -->|SSA dependency / must| STATIC_FLOW_1_34
  STATIC_FLOW_1_34["relative_relocation_virtual_dispatch_caller/O5 / INT_ADD"]
  STATIC_FLOW_1_35["relative_relocation_virtual_dispatch_caller/O6 / CALLIND"]
  STATIC_FLOW_1_34 -->|indirect target / must| STATIC_FLOW_1_35
  STATIC_READ_1_0["ram:0xa00200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_30
  STATIC_READ_1_1["ram:0xa00308 / 4 byte(s) / place-relative relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_32
  STATIC_TARGET_1_0(["ram:0xa30000"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Virtual-table metadata evidence

The analyzer probes the pointer-sized slot immediately before an inferred address point. A supported record is reported only after its mapped bytes, relocations, schema fields, and bounded encoded name pass validation. A mapped unrecognized slot remains unresolved; no row means the preceding slot was unmapped, so RTTI presence or absence remains unknown. These facts do not prove source class identity, inheritance, or an exhaustive call-target set.

| CALLIND occurrence(s) | Address point | table[-1] slot | Metadata record | ABI schema | Resolution | Encoded type name | Object offset | MSVC hierarchy attributes | Base count | Unresolved reason |
|---|---|---|---|---|---|---|---:|---:|---:|---|
F2/O4 | `ram:0xa00100` | `ram:0xa000f8` | unresolved | unrecognized | unresolved; RTTI remains unknown | - (not inferred) | - | - | - | metadata_slot_did_not_match_a_supported_schema |

### Metadata byte and relocation provenance

Each digest identifies a bounded read and its permissions/relocations; raw bytes are not retained in the semantic model.

| Fact | Read address | Width | Mapped | Permissions | Relocation | Resolution | Content digest |
|---|---|---:|---:|---|---|---|---|
| metadata 0 | `ram:0xa000f8` | 8 bytes | 8 / 8 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:5850315b9524...` |

### Address-point metadata routes

```mermaid
flowchart LR
  META_CALL_0(["CALLIND evidence F2/O4 relocation_virtual_dispatch_caller"])
  META_POINT_0(["address point ram:0xa00100"])
  META_SLOT_0["table[-1] ram:0xa000f8"]
  META_CALL_0 -->|indirect target uses table entry| META_POINT_0
  META_POINT_0 -->|preceding metadata slot| META_SLOT_0
  META_UNKNOWN_0(["RTTI remains unknown"])
  META_SLOT_0 -.->|no supported schema| META_UNKNOWN_0
```

## Function relocation_virtual_dispatch_caller

Entry: `ram:0xa10000`; graph revision: 1; operations: 5; values: 7.

### Independent source-model oracle

```c
struct VirtualOwner { unsigned long long (*vptr)[2]; unsigned long long payload; };
unsigned long long invoke(VirtualOwner *object) {
    return ((unsigned long long (*)(VirtualOwner *))object->vptr[1])(object);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa10000 | 0 | LOAD | unique:0xa10100:8 | const:0x1:8, const:0xa00000:8 |
| ram:0xa10001 | 0 | INT_ADD | unique:0xa10108:8 | unique:0xa10100:8, const:0x8:8 |
| ram:0xa10002 | 0 | LOAD | unique:0xa10110:8 | const:0x1:8, unique:0xa10108:8 |
| ram:0xa10003 | 0 | CALLIND | - | unique:0xa10110:8 |
| ram:0xa10004 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 3 | 8 bytes | read | 8 | no |

## Function relative_relocation_virtual_dispatch_caller

Entry: `ram:0xa11000`; graph revision: 2; operations: 7; values: 9.

### Independent source-model oracle

```c
unsigned long long invoke_relative(VirtualOwner *object) {
    auto displacement = *(int *)(object->vptr + 1);
    auto method = (void *)((char *)(object->vptr + 1) + displacement);
    return ((unsigned long long (*)(VirtualOwner *))method)(object);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa11000 | 0 | LOAD | unique:0xa11100:8 | const:0x1:8, const:0xa00200:8 |
| ram:0xa11001 | 0 | INT_ADD | unique:0xa11108:8 | unique:0xa11100:8, const:0x8:8 |
| ram:0xa11002 | 0 | LOAD | unique:0xa11110:4 | const:0x1:8, unique:0xa11108:8 |
| ram:0xa11003 | 0 | INT_SEXT | unique:0xa11118:8 | unique:0xa11110:4 |
| ram:0xa11004 | 0 | INT_ADD | unique:0xa11120:8 | unique:0xa11108:8, unique:0xa11118:8 |
| ram:0xa11005 | 0 | CALLIND | - | unique:0xa11120:8 |
| ram:0xa11006 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |
| 2 | 3 | 4 bytes | read | 8 | no |

## Function relocation_virtual_method_A

Entry: `ram:0xa20000`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned long long virtual_method_A(VirtualOwner *object) { return object->payload; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20000 | 0 | INT_ADD | unique:0xa20100:8 | register:0x8:8, const:0x20:8 |
| ram:0xa20001 | 0 | LOAD | unique:0xa20108:4 | const:0x1:8, unique:0xa20100:8 |
| ram:0xa20002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function relocation_virtual_method_B

Entry: `ram:0xa30000`; graph revision: 4; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned long long virtual_method_B(VirtualOwner *object) { return object->payload; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa30000 | 0 | INT_ADD | unique:0xa30100:8 | register:0x8:8, const:0x20:8 |
| ram:0xa30001 | 0 | LOAD | unique:0xa30108:4 | const:0x1:8, unique:0xa30100:8 |
| ram:0xa30002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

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
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G3 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C3: true)<br/>data pointer (unspecified width, must, C3: true) | `true` | must | machine observation |
| G5 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G10 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O4 / actual O9223372036854775854 / delta 0 |
| G11 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O6 / actual O9223372036854775855 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G10, G11 | 1 | yes | +0x20/4B / R | F0, F1, F6, F7 |
| S1 | G2, G4 | 1 | yes | +0x0/8B / R / data pointer | F2, F4 |
| S2 | G3 | 1 | yes | +0x8/8B / R / code pointer | F3 |
| S3 | G5 | 1 | yes | +0x8/4B / R | F5 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | absolute addressed storage | ram:0xa00000 | - | must |
| G3 | unknown origin | - | - | unknown |
| G4 | absolute addressed storage | ram:0xa00200 | - | must |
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
| `O5 (relocation_virtual_method_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (relocation_virtual_method_B / op2)` |
| `O5 (relocation_virtual_method_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (relocation_virtual_method_B / op2)` |
| `O3 (relocation_virtual_method_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (relocation_virtual_method_B / op2)` |
| `O3 (relocation_virtual_method_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (relocation_virtual_method_B / op2)` |
| `O14 (relocation_virtual_method_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (relocation_virtual_method_A / op2)` |
| `O14 (relocation_virtual_method_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (relocation_virtual_method_A / op2)` |
| `O12 (relocation_virtual_method_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (relocation_virtual_method_A / op2)` |
| `O12 (relocation_virtual_method_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (relocation_virtual_method_A / op2)` |
| `O23 (relocation_virtual_dispatch_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O20 (relocation_virtual_dispatch_caller / op3)` |
| `O23 (relocation_virtual_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O20 (relocation_virtual_dispatch_caller / op3)` |
| `O24 (relocation_virtual_dispatch_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O20 (relocation_virtual_dispatch_caller / op3)` |
| `O24 (relocation_virtual_dispatch_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O20 (relocation_virtual_dispatch_caller / op3)` |
| `O37 (relative_relocation_virtual_dispatch_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O32 (relative_relocation_virtual_dispatch_caller / op3)` |
| `O37 (relative_relocation_virtual_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O32 (relative_relocation_virtual_dispatch_caller / op3)` |
| `O38 (relative_relocation_virtual_dispatch_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O32 (relative_relocation_virtual_dispatch_caller / op3)` |
| `O38 (relative_relocation_virtual_dispatch_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O32 (relative_relocation_virtual_dispatch_caller / op3)` |
| `O3 (relocation_virtual_method_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (relocation_virtual_method_B / op2)` |
| `O12 (relocation_virtual_method_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O10 (relocation_virtual_method_A / op2)` |
| `O24 (relocation_virtual_dispatch_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O20 (relocation_virtual_dispatch_caller / op3)` |
| `O25 (relocation_virtual_dispatch_caller / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O21 (relocation_virtual_dispatch_caller / op4)` |
| `O38 (relative_relocation_virtual_dispatch_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O32 (relative_relocation_virtual_dispatch_caller / op3)` |
| `O41 (relative_relocation_virtual_dispatch_caller / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O35 (relative_relocation_virtual_dispatch_caller / op6)` |
| `O47 (relative_relocation_virtual_dispatch_caller / V9223372036854775855)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-df588a3e03de5d2916dad02247d91997978ca7044574886002d9bdb7875c0066,op=6) && (true)` | `O35 (relative_relocation_virtual_dispatch_caller / op6)` |
| `O46 (relocation_virtual_dispatch_caller / V9223372036854775854)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-9401d7da292631c42eeaa3056899b3fabfeba55dd4ae5bdd1bfaca8ca05342d8,op=4) && (true)` | `O21 (relocation_virtual_dispatch_caller / op4)` |
| `O5 (relocation_virtual_method_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (relocation_virtual_method_B / op2)` |
| `O14 (relocation_virtual_method_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O10 (relocation_virtual_method_A / op2)` |
| `O23 (relocation_virtual_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O20 (relocation_virtual_dispatch_caller / op3)` |
| `O37 (relative_relocation_virtual_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O32 (relative_relocation_virtual_dispatch_caller / op3)` |
| `O47 (relative_relocation_virtual_dispatch_caller / V9223372036854775855)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-df588a3e03de5d2916dad02247d91997978ca7044574886002d9bdb7875c0066,op=6) && (true)` | `O35 (relative_relocation_virtual_dispatch_caller / op6)` |
| `O46 (relocation_virtual_dispatch_caller / V9223372036854775854)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-9401d7da292631c42eeaa3056899b3fabfeba55dd4ae5bdd1bfaca8ca05342d8,op=4) && (true)` | `O21 (relocation_virtual_dispatch_caller / op4)` |
| `O23 (relocation_virtual_dispatch_caller / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O18 (relocation_virtual_dispatch_caller / op1)` |
| `O23 (relocation_virtual_dispatch_caller / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O18 (relocation_virtual_dispatch_caller / op1)` |
| `O37 (relative_relocation_virtual_dispatch_caller / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C3 / `true` | `O30 (relative_relocation_virtual_dispatch_caller / op1)` |
| `O37 (relative_relocation_virtual_dispatch_caller / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C3 / `true` | `O30 (relative_relocation_virtual_dispatch_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / relocation_virtual_method_B / G0 +0x20 / 4 bytes / operation relocation_virtual_method_B O2 / constant address / original guard C0 `true` | field #6 / relative_relocation_virtual_dispatch_caller / G11 +0x20 / 4 bytes (delta +0x0, may; constant address; context C10: true) | relative_relocation_virtual_dispatch_caller O9223372036854775855 -> relocation_virtual_method_B O3 | C5 / relative_relocation_virtual_dispatch_caller / `callsite(psm-function-sha256-v1-df588a3e03de5d2916dad02247d91997978ca7044574886002d9bdb7875c0066,op=6) && (true)` |
| field #1 / local observation / relocation_virtual_method_A / G1 +0x20 / 4 bytes / operation relocation_virtual_method_A O2 / constant address / original guard C1 `true` | field #7 / relocation_virtual_dispatch_caller / G10 +0x20 / 4 bytes (delta +0x0, may; constant address; context C11: true) | relocation_virtual_dispatch_caller O9223372036854775854 -> relocation_virtual_method_A O3 | C4 / relocation_virtual_dispatch_caller / `callsite(psm-function-sha256-v1-9401d7da292631c42eeaa3056899b3fabfeba55dd4ae5bdd1bfaca8ca05342d8,op=4) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C4 | 0 | yes | F2 | O14 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F3 | O5 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C0 | relocation_virtual_method_B / F0 | `true` |
| C10 | C5 | relative_relocation_virtual_dispatch_caller / F3 | `callsite(psm-function-sha256-v1-df588a3e03de5d2916dad02247d91997978ca7044574886002d9bdb7875c0066,op=6) && (true)` |
| C11 | C1 | relocation_virtual_method_A / F1 | `true` |
| C11 | C4 | relocation_virtual_dispatch_caller / F2 | `callsite(psm-function-sha256-v1-9401d7da292631c42eeaa3056899b3fabfeba55dd4ae5bdd1bfaca8ca05342d8,op=4) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O46 | F2 | `register:0x8:8` |
| O47 | F3 | `register:0x8:8` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O12["F1 / V1"]
  O13["F1 / V2"]
  O14["F1 / V3"]
  O15["F1 / V4"]
  O16["F1 / V5"]
  O23["F2 / V1"]
  O24["F2 / V2"]
  O25["F2 / V3"]
  O26["F2 / V4"]
  O27["F2 / V5"]
  O28["F2 / V6"]
  O37["F3 / V1"]
  O38["F3 / V2"]
  O39["F3 / V3"]
  O40["F3 / V4"]
  O41["F3 / V5"]
  O42["F3 / V6"]
  O43["F3 / V7"]
  O44["F3 / V8"]
  O46["F2 / implicit input register:0x8:8"]
  O47["F3 / implicit input register:0x8:8"]
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O23 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O24
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O32| O38
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O13
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O23
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O23
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O24
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O24
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O25
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O25
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O37
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O37
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O38
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O38
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O39
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O39
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O40
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O41
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O41
  O46 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O21| O14
  O46 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O21| O14
  O47 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O35| O5
  O47 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O35| O5
  O46 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O21| O14
  O47 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O35| O5
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O23 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O24
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O32| O38
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O23 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O24
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O31| O38
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O23 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O24
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O31| O38
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +8 bytes | address calculation | O23 | unspecified | O24 | unspecified | 2 | `true` | must | 20 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O38 | unspecified | 3 | `true` | must | 32 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O14 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O15 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O16 | unspecified | O13 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O26 | unspecified | O23 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O27 | unspecified | O23 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O23 | unspecified | O24 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O28 | unspecified | O24 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O26 | unspecified | O25 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O24 | unspecified | O25 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O42 | unspecified | O37 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O43 | unspecified | O37 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O37 | unspecified | O38 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O44 | unspecified | O38 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O42 | unspecified | O39 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O38 | unspecified | O39 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O39 | unspecified | O40 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O38 | unspecified | O41 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O40 | unspecified | O41 | unspecified | - | `true` | may | 34 |
| call argument | call argument transfer | O46 | [0,64) | O14 | [0,64) | 4 | `true` | may | 21 |
| exact bits | call argument transfer | O46 | [0,64) | O14 | [0,64) | 4 | `true` | may | 21 |
| call argument | call argument transfer | O47 | [0,64) | O5 | [0,64) | 5 | `true` | may | 35 |
| exact bits | call argument transfer | O47 | [0,64) | O5 | [0,64) | 5 | `true` | may | 35 |
| same object | call argument transfer | O46 | [0,64) | O14 | [0,64) | 4 | `true` | may | 21 |
| same object | call argument transfer | O47 | [0,64) | O5 | [0,64) | 5 | `true` | may | 35 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O23 | unspecified | O24 | unspecified | 2 | `true` | must | 20 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O38 | unspecified | 3 | `true` | must | 32 |
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O23 | unspecified | O24 | unspecified | 2 | `true` | must | 19 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O38 | unspecified | 3 | `true` | must | 31 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O23 | unspecified | O24 | unspecified | 2 | `true` | must | 19 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O38 | unspecified | 3 | `true` | must | 31 |

## Independent machine oracle

### MUST

- Both exact image loads retain width, mapped coverage, permissions, relocation kind, and the selected target in the semantic snapshot.
- The PSM target fact identifies method A while default Global DFG queries remain isolated.

### MAY

- The candidate remains open because an image permission bit does not prove runtime immutability.

### MUST NOT

- The vtable slot is not reported as a field of the receiver object.
- An unselected installed method B is not included in the call-site target candidates.

## Unresolved frontiers

- **call_target_residual_unknown** at `relocation_virtual_dispatch_caller/O4` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `relative_relocation_virtual_dispatch_caller/O6` / context C5: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `relocation_virtual_dispatch_caller/O1` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `relocation_virtual_dispatch_caller/O3` / G3 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `relative_relocation_virtual_dispatch_caller/O1` / G4 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `relative_relocation_virtual_dispatch_caller/O3` / G5 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
