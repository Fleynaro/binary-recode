# DiamondDispatchKeepsThreeReceiverViewsDistinct

Three independent vfptr routes call one shared method body through VLeft*, VRight*, and the table-resolved VBase*. Their RCX actuals are complete-object +0x00, +0x18, and +0x40; each callsite keeps a distinct candidate receiver-to-formal relation even though all three image-backed slots identify the same code address.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `diamond-three-receiver-vfptr-routes-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 2 / 30 / 33 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 8 / 7 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 88 / 8 / 69 / 11 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `diamond_shared_virtual_method` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `diamond_dispatch_from_left_right_and_vbase` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-184b199097589f71...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-d0ab5c346e233a43...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-f916d9baa3d96e1a...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 112 B / 5 / 7 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x8c0000 (absolute fallback)` | 80 B | `gdf-machine-data-region-sha256-v1-5b6fb58e61fa4759...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-21800a5beaffcab3...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8d0000 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8d0100 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8d0200 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8d0300 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-f976b84a6792a2ba...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-f976b84a6792a2ba...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8c0000 (absolute fallback)` | 8 B | absolute | `ram:0x8d0000 (absolute fallback)` | 0 |
| `ram:0x8c0018 (absolute fallback)` | 8 B | absolute | `ram:0x8d0100 (absolute fallback)` | 0 |
| `ram:0x8c0020 (absolute fallback)` | 8 B | absolute | `ram:0x8d0300 (absolute fallback)` | 0 |
| `ram:0x8c0040 (absolute fallback)` | 8 B | absolute | `ram:0x8d0200 (absolute fallback)` | 0 |
| `ram:0x8d0000 (absolute fallback)` | 8 B | absolute | `ram:0xd35000 (absolute fallback)` | 0 |
| `ram:0x8d0100 (absolute fallback)` | 8 B | absolute | `ram:0xd35000 (absolute fallback)` | 0 |
| `ram:0x8d0200 (absolute fallback)` | 8 B | absolute | `ram:0xd35000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `diamond_shared_virtual_method` at `ram:0xd35000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `diamond_dispatch_from_left_right_and_vbase` at `ram:0xd34000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8c0000` | 80 | `0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8d0000` | 8 | `0000000000000000` | read-only, non-executable | little-endian |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8d0100` | 8 | `0000000000000000` | read-only, non-executable | little-endian |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8d0200` | 8 | `0000000000000000` | read-only, non-executable | little-endian |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8d0300` | 8 | `0000000020000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8c0000` | 8 bytes | absolute | `ram:0x8d0000` | 0 |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8c0018` | 8 bytes | absolute | `ram:0x8d0100` | 0 |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8c0020` | 8 bytes | absolute | `ram:0x8d0300` | 0 |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8c0040` | 8 bytes | absolute | `ram:0x8d0200` | 0 |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8d0000` | 8 bytes | absolute | `ram:0xd35000` | 0 |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8d0100` | 8 bytes | absolute | `ram:0xd35000` | 0 |
| diamond_dispatch_from_left_right_and_vbase | `ram:0x8d0200` | 8 bytes | absolute | `ram:0xd35000` | 0 |

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O22 | diamond_shared_virtual_method | `ram:0xd35000` | 5 | yes | yes |
| F1/O24 | diamond_shared_virtual_method | `ram:0xd35000` | 6 | yes | yes |
| F1/O26 | diamond_shared_virtual_method | `ram:0xd35000` | 13 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O4 | F1/O26 | `ram:0x8c0020` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:dbb101e5d31a...` | absolute relocation |
| F1/O6 | F1/O26 | `ram:0x8d0304` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | `sha256:9eecc49f0ed8...` | read-only bytes |
| F1/O10 | F1/O22 | `ram:0x8c0000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:d1001d446dd7...` | absolute relocation |
| F1/O12 | F1/O22 | `ram:0x8d0000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:821ad993b6fc...` | absolute relocation |
| F1/O14 | F1/O24 | `ram:0x8c0018` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:db2d7792b397...` | absolute relocation |
| F1/O16 | F1/O24 | `ram:0x8d0100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:878085b8be45...` | absolute relocation |
| F1/O18 | F1/O26 | `ram:0x8c0040` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:3283990c3094...` | absolute relocation |
| F1/O20 | F1/O26 | `ram:0x8d0200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:4349340a6dc0...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O22"])
  STATIC_FLOW_0_7["diamond_dispatch_from_left_right_and_vbase/O1 / COPY"]
  STATIC_FLOW_0_15["diamond_dispatch_from_left_right_and_vbase/O9 / INT_ADD"]
  STATIC_FLOW_0_7 -->|SSA dependency / must| STATIC_FLOW_0_15
  STATIC_FLOW_0_15["diamond_dispatch_from_left_right_and_vbase/O9 / INT_ADD"]
  STATIC_FLOW_0_16["diamond_dispatch_from_left_right_and_vbase/O10 / LOAD"]
  STATIC_FLOW_0_15 -->|SSA dependency / must| STATIC_FLOW_0_16
  STATIC_FLOW_0_16["diamond_dispatch_from_left_right_and_vbase/O10 / LOAD"]
  STATIC_FLOW_0_17["diamond_dispatch_from_left_right_and_vbase/O11 / INT_ADD"]
  STATIC_FLOW_0_16 -->|SSA dependency / must| STATIC_FLOW_0_17
  STATIC_FLOW_0_17["diamond_dispatch_from_left_right_and_vbase/O11 / INT_ADD"]
  STATIC_FLOW_0_18["diamond_dispatch_from_left_right_and_vbase/O12 / LOAD"]
  STATIC_FLOW_0_17 -->|SSA dependency / must| STATIC_FLOW_0_18
  STATIC_FLOW_0_18["diamond_dispatch_from_left_right_and_vbase/O12 / LOAD"]
  STATIC_FLOW_0_28["diamond_dispatch_from_left_right_and_vbase/O22 / CALLIND"]
  STATIC_FLOW_0_18 -->|indirect target / must| STATIC_FLOW_0_28
  STATIC_READ_0_0["ram:0x8c0000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_16
  STATIC_READ_0_1["ram:0x8d0000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_18
  STATIC_TARGET_0_0(["ram:0xd35000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F1/O24"])
  STATIC_FLOW_1_7["diamond_dispatch_from_left_right_and_vbase/O1 / COPY"]
  STATIC_FLOW_1_8["diamond_dispatch_from_left_right_and_vbase/O2 / INT_ADD"]
  STATIC_FLOW_1_7 -->|SSA dependency / must| STATIC_FLOW_1_8
  STATIC_FLOW_1_8["diamond_dispatch_from_left_right_and_vbase/O2 / INT_ADD"]
  STATIC_FLOW_1_19["diamond_dispatch_from_left_right_and_vbase/O13 / INT_ADD"]
  STATIC_FLOW_1_8 -->|SSA dependency / must| STATIC_FLOW_1_19
  STATIC_FLOW_1_19["diamond_dispatch_from_left_right_and_vbase/O13 / INT_ADD"]
  STATIC_FLOW_1_20["diamond_dispatch_from_left_right_and_vbase/O14 / LOAD"]
  STATIC_FLOW_1_19 -->|SSA dependency / must| STATIC_FLOW_1_20
  STATIC_FLOW_1_20["diamond_dispatch_from_left_right_and_vbase/O14 / LOAD"]
  STATIC_FLOW_1_21["diamond_dispatch_from_left_right_and_vbase/O15 / INT_ADD"]
  STATIC_FLOW_1_20 -->|SSA dependency / must| STATIC_FLOW_1_21
  STATIC_FLOW_1_21["diamond_dispatch_from_left_right_and_vbase/O15 / INT_ADD"]
  STATIC_FLOW_1_22["diamond_dispatch_from_left_right_and_vbase/O16 / LOAD"]
  STATIC_FLOW_1_21 -->|SSA dependency / must| STATIC_FLOW_1_22
  STATIC_FLOW_1_22["diamond_dispatch_from_left_right_and_vbase/O16 / LOAD"]
  STATIC_FLOW_1_30["diamond_dispatch_from_left_right_and_vbase/O24 / CALLIND"]
  STATIC_FLOW_1_22 -->|indirect target / must| STATIC_FLOW_1_30
  STATIC_READ_1_0["ram:0x8c0018 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_20
  STATIC_READ_1_1["ram:0x8d0100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_22
  STATIC_TARGET_1_0(["ram:0xd35000"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
  STATIC_CALL_2(["CALLIND F1/O26"])
  STATIC_FLOW_2_7["diamond_dispatch_from_left_right_and_vbase/O1 / COPY"]
  STATIC_FLOW_2_8["diamond_dispatch_from_left_right_and_vbase/O2 / INT_ADD"]
  STATIC_FLOW_2_7 -->|SSA dependency / must| STATIC_FLOW_2_8
  STATIC_FLOW_2_8["diamond_dispatch_from_left_right_and_vbase/O2 / INT_ADD"]
  STATIC_FLOW_2_9["diamond_dispatch_from_left_right_and_vbase/O3 / INT_ADD"]
  STATIC_FLOW_2_8 -->|SSA dependency / must| STATIC_FLOW_2_9
  STATIC_FLOW_2_9["diamond_dispatch_from_left_right_and_vbase/O3 / INT_ADD"]
  STATIC_FLOW_2_10["diamond_dispatch_from_left_right_and_vbase/O4 / LOAD"]
  STATIC_FLOW_2_9 -->|SSA dependency / must| STATIC_FLOW_2_10
  STATIC_FLOW_2_10["diamond_dispatch_from_left_right_and_vbase/O4 / LOAD"]
  STATIC_FLOW_2_11["diamond_dispatch_from_left_right_and_vbase/O5 / INT_ADD"]
  STATIC_FLOW_2_10 -->|SSA dependency / must| STATIC_FLOW_2_11
  STATIC_FLOW_2_11["diamond_dispatch_from_left_right_and_vbase/O5 / INT_ADD"]
  STATIC_FLOW_2_12["diamond_dispatch_from_left_right_and_vbase/O6 / LOAD"]
  STATIC_FLOW_2_11 -->|SSA dependency / must| STATIC_FLOW_2_12
  STATIC_FLOW_2_12["diamond_dispatch_from_left_right_and_vbase/O6 / LOAD"]
  STATIC_FLOW_2_13["diamond_dispatch_from_left_right_and_vbase/O7 / INT_SEXT"]
  STATIC_FLOW_2_12 -->|SSA dependency / must| STATIC_FLOW_2_13
  STATIC_FLOW_2_9["diamond_dispatch_from_left_right_and_vbase/O3 / INT_ADD"]
  STATIC_FLOW_2_14["diamond_dispatch_from_left_right_and_vbase/O8 / INT_ADD"]
  STATIC_FLOW_2_9 -->|SSA dependency / must| STATIC_FLOW_2_14
  STATIC_FLOW_2_13["diamond_dispatch_from_left_right_and_vbase/O7 / INT_SEXT"]
  STATIC_FLOW_2_14["diamond_dispatch_from_left_right_and_vbase/O8 / INT_ADD"]
  STATIC_FLOW_2_13 -->|SSA dependency / must| STATIC_FLOW_2_14
  STATIC_FLOW_2_14["diamond_dispatch_from_left_right_and_vbase/O8 / INT_ADD"]
  STATIC_FLOW_2_23["diamond_dispatch_from_left_right_and_vbase/O17 / INT_ADD"]
  STATIC_FLOW_2_14 -->|SSA dependency / must| STATIC_FLOW_2_23
  STATIC_FLOW_2_23["diamond_dispatch_from_left_right_and_vbase/O17 / INT_ADD"]
  STATIC_FLOW_2_24["diamond_dispatch_from_left_right_and_vbase/O18 / LOAD"]
  STATIC_FLOW_2_23 -->|SSA dependency / must| STATIC_FLOW_2_24
  STATIC_FLOW_2_24["diamond_dispatch_from_left_right_and_vbase/O18 / LOAD"]
  STATIC_FLOW_2_25["diamond_dispatch_from_left_right_and_vbase/O19 / INT_ADD"]
  STATIC_FLOW_2_24 -->|SSA dependency / must| STATIC_FLOW_2_25
  STATIC_FLOW_2_25["diamond_dispatch_from_left_right_and_vbase/O19 / INT_ADD"]
  STATIC_FLOW_2_26["diamond_dispatch_from_left_right_and_vbase/O20 / LOAD"]
  STATIC_FLOW_2_25 -->|SSA dependency / must| STATIC_FLOW_2_26
  STATIC_FLOW_2_26["diamond_dispatch_from_left_right_and_vbase/O20 / LOAD"]
  STATIC_FLOW_2_32["diamond_dispatch_from_left_right_and_vbase/O26 / CALLIND"]
  STATIC_FLOW_2_26 -->|indirect target / must| STATIC_FLOW_2_32
  STATIC_READ_2_0["ram:0x8c0020 / 8 byte(s) / absolute relocation"]
  STATIC_READ_2_0 -->|image bytes consumed by LOAD| STATIC_FLOW_2_10
  STATIC_READ_2_1["ram:0x8d0304 / 4 byte(s) / read-only bytes"]
  STATIC_READ_2_1 -->|image bytes consumed by LOAD| STATIC_FLOW_2_12
  STATIC_READ_2_2["ram:0x8c0040 / 8 byte(s) / absolute relocation"]
  STATIC_READ_2_2 -->|image bytes consumed by LOAD| STATIC_FLOW_2_24
  STATIC_READ_2_3["ram:0x8d0200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_2_3 -->|image bytes consumed by LOAD| STATIC_FLOW_2_26
  STATIC_TARGET_2_0(["ram:0xd35000"])
  STATIC_TARGET_2_0 --> STATIC_CALL_2
  STATIC_UNKNOWN_2(["residual unknown target"])
  STATIC_CALL_2 -.-> STATIC_UNKNOWN_2
```

## Function diamond_dispatch_from_left_right_and_vbase

Entry: `ram:0xd34000`; graph revision: 1; operations: 27; values: 29.

### Independent source-model oracle

```c
struct fx_VBaseImage {
    void **vfptr;
    unsigned int shared_value;
};
struct fx_VLeftImage {
    void **vfptr;
    void **vbptr;
};
struct fx_VRightImage {
    void **vfptr;
    void **vbptr;
};
struct fx_VDiamondImage {
    fx_VLeftImage left;                 // +0x00
    unsigned long long gap_10;          // +0x10
    fx_VRightImage right;                // +0x18
    unsigned long long own_value;        // +0x28
    unsigned long long reserved_30;      // +0x30
    unsigned long long reserved_38;      // +0x38
    fx_VBaseImage shared;                // +0x40
};
unsigned int fx_shared_method(void *self);
void call_each_view(fx_VDiamondImage *d) {
    fx_VLeftImage *left = &d->left;
    fx_VRightImage *right = &d->right;
    fx_VBaseImage *base = (fx_VBaseImage *)((char *)d + 0x20 + 0x20);
    left->vfptr[0](left);
    right->vfptr[0](right);
    base->vfptr[0](base);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd34000 | 0 | COPY | unique:0xd34100:8 | const:0x8c0000:8 |
| ram:0xd34000 | 1 | INT_ADD | unique:0xd34108:8 | unique:0xd34100:8, const:0x18:8 |
| ram:0xd34000 | 2 | INT_ADD | unique:0xd34110:8 | unique:0xd34108:8, const:0x8:8 |
| ram:0xd34000 | 3 | LOAD | unique:0xd34118:8 | const:0x1:8, unique:0xd34110:8 |
| ram:0xd34000 | 4 | INT_ADD | unique:0xd34120:8 | unique:0xd34118:8, const:0x4:8 |
| ram:0xd34000 | 5 | LOAD | unique:0xd34128:4 | const:0x1:8, unique:0xd34120:8 |
| ram:0xd34000 | 6 | INT_SEXT | unique:0xd34130:8 | unique:0xd34128:4 |
| ram:0xd34000 | 7 | INT_ADD | unique:0xd34138:8 | unique:0xd34110:8, unique:0xd34130:8 |
| ram:0xd34000 | 8 | INT_ADD | unique:0xd34148:8 | unique:0xd34100:8, const:0x0:8 |
| ram:0xd34000 | 9 | LOAD | unique:0xd34140:8 | const:0x1:8, unique:0xd34148:8 |
| ram:0xd34000 | 10 | INT_ADD | unique:0xd34148:8 | unique:0xd34140:8, const:0x0:8 |
| ram:0xd34000 | 11 | LOAD | unique:0xd34150:8 | const:0x1:8, unique:0xd34148:8 |
| ram:0xd34000 | 12 | INT_ADD | unique:0xd34160:8 | unique:0xd34108:8, const:0x0:8 |
| ram:0xd34000 | 13 | LOAD | unique:0xd34158:8 | const:0x1:8, unique:0xd34160:8 |
| ram:0xd34000 | 14 | INT_ADD | unique:0xd34160:8 | unique:0xd34158:8, const:0x0:8 |
| ram:0xd34000 | 15 | LOAD | unique:0xd34168:8 | const:0x1:8, unique:0xd34160:8 |
| ram:0xd34000 | 16 | INT_ADD | unique:0xd34178:8 | unique:0xd34138:8, const:0x0:8 |
| ram:0xd34000 | 17 | LOAD | unique:0xd34170:8 | const:0x1:8, unique:0xd34178:8 |
| ram:0xd34000 | 18 | INT_ADD | unique:0xd34178:8 | unique:0xd34170:8, const:0x0:8 |
| ram:0xd34000 | 19 | LOAD | unique:0xd34180:8 | const:0x1:8, unique:0xd34178:8 |
| ram:0xd34000 | 20 | COPY | register:0x8:8 | unique:0xd34100:8 |
| ram:0xd34000 | 21 | CALLIND | - | unique:0xd34150:8 |
| ram:0xd34000 | 22 | COPY | register:0x8:8 | unique:0xd34108:8 |
| ram:0xd34000 | 23 | CALLIND | - | unique:0xd34168:8 |
| ram:0xd34000 | 24 | COPY | register:0x8:8 | unique:0xd34138:8 |
| ram:0xd34000 | 25 | CALLIND | - | unique:0xd34180:8 |
| ram:0xd34000 | 26 | RETURN | - | const:0x0:8 |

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
| 1 | 4 | 8 bytes | read | 32 | no |
| 2 | 6 | 4 bytes | read | 4 | no |
| 3 | 10 | 8 bytes | read | 0 | no |
| 4 | 12 | 8 bytes | read | 0 | no |
| 5 | 14 | 8 bytes | read | 24 | no |
| 6 | 16 | 8 bytes | read | 0 | no |
| 7 | 18 | 8 bytes | read | unknown | no |
| 8 | 20 | 8 bytes | read | 0 | no |

## Function diamond_shared_virtual_method

Entry: `ram:0xd35000`; graph revision: 2; operations: 3; values: 4.

### Independent source-model oracle

```c
unsigned int fx_shared_method(void *self) {
    (void)self;
    return 0;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd35000 | 0 | COPY | unique:0xd35100:8 | register:0x8:8 |
| ram:0xd35000 | 1 | COPY | register:0x0:8 | const:0x0:8 |
| ram:0xd35000 | 2 | RETURN | - | const:0x0:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O5 (F0/V3) |
| 1 | O4 (F0/V2), O6 (F0/V4) |
| 2 | O34 (F1/V1), O54 (F1/V21), O57 (F1/V24) |
| 3 | O35 (F1/V2), O55 (F1/V22) |
| 4 | O41 (F1/V8), O56 (F1/V23) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O5 | `copy.same-width.bits.v1` |
| 1 | O4, O6 | `copy.same-width.bits.v1` |
| 2 | O34, O54, O57 | `copy.same-width.bits.v1` |
| 3 | O35, O55 | `copy.same-width.bits.v1` |
| 4 | O41, O56 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 24 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 32 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 3 | yes | +0x0/8B / R / data pointer<br>+0x18/8B / R / data pointer<br>+0x20/8B / R / data pointer | F0, F2, F4 |
| S1 | G1 | 1 | yes | +0x4/4B / R | F1 |
| S2 | G2, G3, G5 | 1 | yes | +0x0/8B / R / code pointer | F3, F5, F7 |
| S3 | G4 | 1 | yes | +0x0/8B / R / data pointer | F6 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0x8c0000 | - | must |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O36 (diamond_dispatch_from_left_right_and_vbase / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O36 (diamond_dispatch_from_left_right_and_vbase / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O37 (diamond_dispatch_from_left_right_and_vbase / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O12 (diamond_dispatch_from_left_right_and_vbase / op6)` |
| `O37 (diamond_dispatch_from_left_right_and_vbase / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (diamond_dispatch_from_left_right_and_vbase / op6)` |
| `O38 (diamond_dispatch_from_left_right_and_vbase / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O12 (diamond_dispatch_from_left_right_and_vbase / op6)` |
| `O38 (diamond_dispatch_from_left_right_and_vbase / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (diamond_dispatch_from_left_right_and_vbase / op6)` |
| `O42 (diamond_dispatch_from_left_right_and_vbase / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O16 (diamond_dispatch_from_left_right_and_vbase / op10)` |
| `O42 (diamond_dispatch_from_left_right_and_vbase / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O16 (diamond_dispatch_from_left_right_and_vbase / op10)` |
| `O43 (diamond_dispatch_from_left_right_and_vbase / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O18 (diamond_dispatch_from_left_right_and_vbase / op12)` |
| `O43 (diamond_dispatch_from_left_right_and_vbase / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O18 (diamond_dispatch_from_left_right_and_vbase / op12)` |
| `O44 (diamond_dispatch_from_left_right_and_vbase / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O18 (diamond_dispatch_from_left_right_and_vbase / op12)` |
| `O44 (diamond_dispatch_from_left_right_and_vbase / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O18 (diamond_dispatch_from_left_right_and_vbase / op12)` |
| `O46 (diamond_dispatch_from_left_right_and_vbase / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O20 (diamond_dispatch_from_left_right_and_vbase / op14)` |
| `O46 (diamond_dispatch_from_left_right_and_vbase / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O20 (diamond_dispatch_from_left_right_and_vbase / op14)` |
| `O47 (diamond_dispatch_from_left_right_and_vbase / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O22 (diamond_dispatch_from_left_right_and_vbase / op16)` |
| `O47 (diamond_dispatch_from_left_right_and_vbase / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O22 (diamond_dispatch_from_left_right_and_vbase / op16)` |
| `O48 (diamond_dispatch_from_left_right_and_vbase / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O22 (diamond_dispatch_from_left_right_and_vbase / op16)` |
| `O48 (diamond_dispatch_from_left_right_and_vbase / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O22 (diamond_dispatch_from_left_right_and_vbase / op16)` |
| `O41 (diamond_dispatch_from_left_right_and_vbase / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |
| `O41 (diamond_dispatch_from_left_right_and_vbase / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |
| `O50 (diamond_dispatch_from_left_right_and_vbase / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |
| `O50 (diamond_dispatch_from_left_right_and_vbase / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |
| `O51 (diamond_dispatch_from_left_right_and_vbase / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O26 (diamond_dispatch_from_left_right_and_vbase / op20)` |
| `O51 (diamond_dispatch_from_left_right_and_vbase / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O26 (diamond_dispatch_from_left_right_and_vbase / op20)` |
| `O52 (diamond_dispatch_from_left_right_and_vbase / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O26 (diamond_dispatch_from_left_right_and_vbase / op20)` |
| `O52 (diamond_dispatch_from_left_right_and_vbase / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O26 (diamond_dispatch_from_left_right_and_vbase / op20)` |
| `O36 (diamond_dispatch_from_left_right_and_vbase / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O38 (diamond_dispatch_from_left_right_and_vbase / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O12 (diamond_dispatch_from_left_right_and_vbase / op6)` |
| `O42 (diamond_dispatch_from_left_right_and_vbase / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O16 (diamond_dispatch_from_left_right_and_vbase / op10)` |
| `O44 (diamond_dispatch_from_left_right_and_vbase / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O18 (diamond_dispatch_from_left_right_and_vbase / op12)` |
| `O46 (diamond_dispatch_from_left_right_and_vbase / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O20 (diamond_dispatch_from_left_right_and_vbase / op14)` |
| `O48 (diamond_dispatch_from_left_right_and_vbase / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O22 (diamond_dispatch_from_left_right_and_vbase / op16)` |
| `O50 (diamond_dispatch_from_left_right_and_vbase / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |
| `O52 (diamond_dispatch_from_left_right_and_vbase / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O26 (diamond_dispatch_from_left_right_and_vbase / op20)` |
| `O45 (diamond_dispatch_from_left_right_and_vbase / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O28 (diamond_dispatch_from_left_right_and_vbase / op22)` |
| `O49 (diamond_dispatch_from_left_right_and_vbase / V16)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O30 (diamond_dispatch_from_left_right_and_vbase / op24)` |
| `O53 (diamond_dispatch_from_left_right_and_vbase / V20)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O32 (diamond_dispatch_from_left_right_and_vbase / op26)` |
| `O35 (diamond_dispatch_from_left_right_and_vbase / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O34 (diamond_dispatch_from_left_right_and_vbase / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O16 (diamond_dispatch_from_left_right_and_vbase / op10)` |
| `O56 (diamond_dispatch_from_left_right_and_vbase / V23)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O31 (diamond_dispatch_from_left_right_and_vbase / op25)` |
| `O35 (diamond_dispatch_from_left_right_and_vbase / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O37 (diamond_dispatch_from_left_right_and_vbase / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O12 (diamond_dispatch_from_left_right_and_vbase / op6)` |
| `O34 (diamond_dispatch_from_left_right_and_vbase / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O16 (diamond_dispatch_from_left_right_and_vbase / op10)` |
| `O43 (diamond_dispatch_from_left_right_and_vbase / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O18 (diamond_dispatch_from_left_right_and_vbase / op12)` |
| `O47 (diamond_dispatch_from_left_right_and_vbase / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O22 (diamond_dispatch_from_left_right_and_vbase / op16)` |
| `O41 (diamond_dispatch_from_left_right_and_vbase / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |
| `O51 (diamond_dispatch_from_left_right_and_vbase / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O26 (diamond_dispatch_from_left_right_and_vbase / op20)` |
| `O34 (diamond_dispatch_from_left_right_and_vbase / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | `O30 (diamond_dispatch_from_left_right_and_vbase / op24)` |
| `O57 (diamond_dispatch_from_left_right_and_vbase / V24)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (diamond_dispatch_from_left_right_and_vbase / op1)` |
| `O5 (diamond_shared_virtual_method / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=26) && (true)` | `O32 (diamond_dispatch_from_left_right_and_vbase / op26)` |
| `O34 (diamond_dispatch_from_left_right_and_vbase / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | `O30 (diamond_dispatch_from_left_right_and_vbase / op24)` |
| `O57 (diamond_dispatch_from_left_right_and_vbase / V24)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O7 (diamond_dispatch_from_left_right_and_vbase / op1)` |
| `O57 (diamond_dispatch_from_left_right_and_vbase / V24)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | `O7 (diamond_dispatch_from_left_right_and_vbase / op1)` |
| `O3 (diamond_shared_virtual_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=26) && (true)` | `O0 (diamond_shared_virtual_method / op1)` |
| `O57 (diamond_dispatch_from_left_right_and_vbase / V24)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | `O7 (diamond_dispatch_from_left_right_and_vbase / op1)` |
| `O35 (diamond_dispatch_from_left_right_and_vbase / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | `O9 (diamond_dispatch_from_left_right_and_vbase / op3)` |
| `O35 (diamond_dispatch_from_left_right_and_vbase / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | `O9 (diamond_dispatch_from_left_right_and_vbase / op3)` |
| `O34 (diamond_dispatch_from_left_right_and_vbase / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O34 (diamond_dispatch_from_left_right_and_vbase / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O57 (diamond_dispatch_from_left_right_and_vbase / V24)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O7 (diamond_dispatch_from_left_right_and_vbase / op1)` |
| `O57 (diamond_dispatch_from_left_right_and_vbase / V24)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O7 (diamond_dispatch_from_left_right_and_vbase / op1)` |
| `O37 (diamond_dispatch_from_left_right_and_vbase / V4)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O37 (diamond_dispatch_from_left_right_and_vbase / V4)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O10 (diamond_dispatch_from_left_right_and_vbase / op4)` |
| `O43 (diamond_dispatch_from_left_right_and_vbase / V10)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O16 (diamond_dispatch_from_left_right_and_vbase / op10)` |
| `O43 (diamond_dispatch_from_left_right_and_vbase / V10)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O16 (diamond_dispatch_from_left_right_and_vbase / op10)` |
| `O47 (diamond_dispatch_from_left_right_and_vbase / V14)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O20 (diamond_dispatch_from_left_right_and_vbase / op14)` |
| `O47 (diamond_dispatch_from_left_right_and_vbase / V14)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O20 (diamond_dispatch_from_left_right_and_vbase / op14)` |
| `O51 (diamond_dispatch_from_left_right_and_vbase / V18)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |
| `O51 (diamond_dispatch_from_left_right_and_vbase / V18)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O24 (diamond_dispatch_from_left_right_and_vbase / op18)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | O5 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F1 | O5 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O5 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O34["F1 / V1"]
  O35["F1 / V2"]
  O36["F1 / V3"]
  O37["F1 / V4"]
  O38["F1 / V5"]
  O39["F1 / V6"]
  O40["F1 / V7"]
  O41["F1 / V8"]
  O42["F1 / V9"]
  O43["F1 / V10"]
  O44["F1 / V11"]
  O45["F1 / V12"]
  O46["F1 / V13"]
  O47["F1 / V14"]
  O48["F1 / V15"]
  O49["F1 / V16"]
  O50["F1 / V17"]
  O51["F1 / V18"]
  O52["F1 / V19"]
  O53["F1 / V20"]
  O54["F1 / V21"]
  O55["F1 / V22"]
  O56["F1 / V23"]
  O57["F1 / V24"]
  O58["F1 / V25"]
  O59["F1 / V26"]
  O60["F1 / V27"]
  O61["F1 / V28"]
  O62["F1 / V29"]
  O34 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O35
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O36
  O37 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O38
  O34 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O16| O42
  O43 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O18| O44
  O34 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O20| O35
  O35 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O20| O46
  O47 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O48
  O41 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O24| O50
  O51 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O26| O52
  O57 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c- / boundary O14| O41
  O5 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O3
  O6 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O4
  O57 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O34
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O35
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O35
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O36
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O36
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O37
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O37
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O38
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O38
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O39
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O39
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O40
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O41
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O41
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O42
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O42
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O43
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O43
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O45
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O45
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O46
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O46
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O47
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O47
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O48
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O48
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O49
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O49
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O50
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O50
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O51
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O51
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O52
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O52
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O53
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O53
  O34 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27| O54
  O35 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O29| O55
  O41 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O31| O56
  O54 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1 / boundary O28| O5
  O54 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1 / boundary O28| O5
  O55 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O30| O5
  O55 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O30| O5
  O34 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O35
  O56 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O32| O5
  O56 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O32| O5
  O5 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O3
  O57 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O7| O34
  O41 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O31| O56
  O56 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O32| O5
  O34 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O35
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O36
  O37 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O38
  O34 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O20| O35
  O34 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O35
  O34 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O35
  O34 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O8| O35
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O36
  O35 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O9| O36
  O37 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O38
  O34 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O15| O42
  O34 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O15| O42
  O43 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O17| O44
  O35 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O19| O46
  O35 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O46
  O47 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O21| O48
  O41 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O23| O50
  O51 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O25| O52
  O34 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O35
  O34 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O8| O35
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O36
  O35 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O9| O36
  O37 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O38
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +4 bytes | address calculation | O37 | unspecified | O38 | unspecified | 0 | `true` | must | 12 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O42 | unspecified | 0 | `true` | must | 16 |
| address expression / delta +0 bytes | address calculation | O43 | unspecified | O44 | unspecified | 0 | `true` | must | 18 |
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 20 |
| address expression / delta +0 bytes | address calculation | O35 | unspecified | O46 | unspecified | 0 | `true` | must | 20 |
| address expression / delta +0 bytes | address calculation | O47 | unspecified | O48 | unspecified | 0 | `true` | must | 22 |
| address expression / delta +0 bytes | address calculation | O41 | unspecified | O50 | unspecified | 0 | `true` | must | 24 |
| address expression / delta +0 bytes | address calculation | O51 | unspecified | O52 | unspecified | 0 | `true` | must | 26 |
| subobject / delta +64 bytes | address calculation | O57 | unspecified | O41 | unspecified | - | `true` | must | 14 |
| exact bits | exact identity | O5 | [0,64) | O3 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O6 | [0,64) | O4 | [0,64) | - | `true` | must | 1 |
| exact bits | exact identity | O57 | [0,64) | O34 | [0,64) | - | `true` | must | 7 |
| computed dependency | address calculation | O34 | unspecified | O35 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O58 | unspecified | O35 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O35 | unspecified | O36 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O59 | unspecified | O36 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O60 | unspecified | O37 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O36 | unspecified | O37 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O37 | unspecified | O38 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O61 | unspecified | O38 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O60 | unspecified | O39 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O38 | unspecified | O39 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O39 | unspecified | O40 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O36 | unspecified | O41 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O40 | unspecified | O41 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O34 | unspecified | O42 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O62 | unspecified | O42 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O60 | unspecified | O43 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O42 | unspecified | O43 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O43 | unspecified | O44 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O62 | unspecified | O44 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O60 | unspecified | O45 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O44 | unspecified | O45 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O35 | unspecified | O46 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O62 | unspecified | O46 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O60 | unspecified | O47 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O46 | unspecified | O47 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O47 | unspecified | O48 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O62 | unspecified | O48 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O60 | unspecified | O49 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O48 | unspecified | O49 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O41 | unspecified | O50 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O62 | unspecified | O50 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O60 | unspecified | O51 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O50 | unspecified | O51 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O51 | unspecified | O52 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O62 | unspecified | O52 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O60 | unspecified | O53 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O52 | unspecified | O53 | unspecified | - | `true` | may | 26 |
| exact bits | exact identity | O34 | [0,64) | O54 | [0,64) | - | `true` | must | 27 |
| exact bits | exact identity | O35 | [0,64) | O55 | [0,64) | - | `true` | must | 29 |
| exact bits | exact identity | O41 | [0,64) | O56 | [0,64) | - | `true` | must | 31 |
| call argument | call argument transfer | O54 | [0,64) | O5 | [0,64) | 1 | `true` | may | 28 |
| exact bits | call argument transfer | O54 | [0,64) | O5 | [0,64) | 1 | `true` | may | 28 |
| call argument | call argument transfer | O55 | [0,64) | O5 | [0,64) | 2 | `true` | may | 30 |
| exact bits | call argument transfer | O55 | [0,64) | O5 | [0,64) | 2 | `true` | may | 30 |
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 2 | `true` | may | 30 |
| call argument | call argument transfer | O56 | [0,64) | O5 | [0,64) | 3 | `true` | may | 32 |
| exact bits | call argument transfer | O56 | [0,64) | O5 | [0,64) | 3 | `true` | may | 32 |
| same object | exact identity | O5 | [0,64) | O3 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O57 | [0,64) | O34 | [0,64) | - | `true` | must | 7 |
| same object | exact identity | O41 | [0,64) | O56 | [0,64) | - | `true` | must | 31 |
| same object | call argument transfer | O56 | [0,64) | O5 | [0,64) | 3 | `true` | may | 32 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +4 bytes | address calculation | O37 | unspecified | O38 | unspecified | 0 | `true` | must | 12 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 20 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 2 | `true` | may | 30 |
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 2 | `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | may | 8 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | may | 9 |
| address expression / delta +4 bytes | address calculation | O37 | unspecified | O38 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O42 | unspecified | 0 | `true` | must | 15 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O42 | unspecified | 2 | `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | may | 15 |
| address expression / delta +0 bytes | address calculation | O43 | unspecified | O44 | unspecified | 0 | `true` | must | 17 |
| address expression / delta +0 bytes | address calculation | O35 | unspecified | O46 | unspecified | 0 | `true` | must | 19 |
| address expression / delta +0 bytes | address calculation | O35 | unspecified | O46 | unspecified | 2 | `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | may | 19 |
| address expression / delta +0 bytes | address calculation | O47 | unspecified | O48 | unspecified | 0 | `true` | must | 21 |
| address expression / delta +0 bytes | address calculation | O41 | unspecified | O50 | unspecified | 0 | `true` | must | 23 |
| address expression / delta +0 bytes | address calculation | O51 | unspecified | O52 | unspecified | 0 | `true` | must | 25 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O35 | unspecified | 2 | `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | may | 8 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `callsite(psm-function-sha256-v1-e637f9d16c491053a55caa5b833fdf90e99ab1e44435674b0e5ffc4e87e49522,op=24) && (true)` | may | 9 |
| subobject / delta +4 bytes | address calculation | O37 | unspecified | O38 | unspecified | 0 | `true` | must | 11 |

## Independent machine oracle

### MUST

- The VLeft call uses the complete-object address, the VRight call uses the +0x18 subobject view, and the VBase call uses the vbtable-resolved +0x40 shared-base view.
- The three independently computed receiver SSA values are copied into RCX immediately before their own CALLIND operations; each concrete callsite-to-formal edge remains conditional because the target set retains an unknown alternative.

### MAY

- All three target expressions are read from image-backed tables before any call effect, so candidate discovery is complete. The concrete shared-method candidate is still not treated as the only possible runtime target, and its receiver transfer is therefore a may relation.

### MUST NOT

- Shared code identity proves that the three receiver pointers have equal addresses or are one subobject.
- The right intermediate base at +0x18 is merged with the shared base at +0x40.

## Unresolved frontiers

- **call_target_residual_unknown** at `diamond_dispatch_from_left_right_and_vbase/O22`: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `diamond_dispatch_from_left_right_and_vbase/O24` / context C2: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `diamond_dispatch_from_left_right_and_vbase/O26` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `diamond_dispatch_from_left_right_and_vbase/O4` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `diamond_dispatch_from_left_right_and_vbase/O6` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `diamond_dispatch_from_left_right_and_vbase/O10` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `diamond_dispatch_from_left_right_and_vbase/O12` / G2 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `diamond_dispatch_from_left_right_and_vbase/O14` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `diamond_dispatch_from_left_right_and_vbase/O16` / G3 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **field_memory_address_unresolved** at `diamond_dispatch_from_left_right_and_vbase/O18` / G4 / context C0: The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
- **local_store_not_proven_reaching** at `diamond_dispatch_from_left_right_and_vbase/O20` / G5 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
