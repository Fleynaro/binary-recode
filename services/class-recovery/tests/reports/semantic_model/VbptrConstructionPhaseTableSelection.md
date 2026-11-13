# VbptrConstructionPhaseTableSelection

The same mutable VRight vbptr slot is written first with a base-constructor vbtable and then with a derived-constructor vbtable. Both signed entries encode +0x40 from the object origin to the shared VBase at +0x40, and each vptr store selects its phase's method candidate. The first route proves an exact SubobjectAt relation; after its CALLIND leaves an unknown memory effect, the second route keeps the exact candidate but does not claim a second MUST layout relation.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `vbptr-construction-phases-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 34 / 42 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 14 / 14 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 76 / 16 / 72 / 18 |
| Source instructions / exact encodings / observed bytes | 34 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `vbase_base_constructor_query` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `vbptr_construction_phase_dispatch` | 0 / 28 | 0 B | partial | `unavailable` | 0 |
| `vbase_derived_constructor_query` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-a95ed450206da009...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-05cfeef4b36b7158...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-d9364aa0028912af...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 112 B / 5 / 2 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x8e0000 (absolute fallback)` | 80 B | `gdf-machine-data-region-sha256-v1-5b6fb58e61fa4759...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-21800a5beaffcab3...` | writable, non-executable | little-endian | absolute fallback |
| `ram:0x8f0000 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-94039884329d3732...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-9a455449548ed064...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8f0100 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-94039884329d3732...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-9a455449548ed064...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8f0200 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8f0300 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8f0200 (absolute fallback)` | 8 B | absolute | `ram:0xd6b000 (absolute fallback)` | 0 |
| `ram:0x8f0300 (absolute fallback)` | 8 B | absolute | `ram:0xd6c000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `vbase_base_constructor_query` at `ram:0xd6b000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `vbptr_construction_phase_dispatch` at `ram:0xd6a000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `vbase_derived_constructor_query` at `ram:0xd6c000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O15 | vbase_base_constructor_query | `ram:0xd6b000` | 14 | yes | yes |
| F1/O27 | vbase_derived_constructor_query | `ram:0xd6c000` | 15 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O7 | F1/O15 | `ram:0x8f0004` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | `sha256:d66afa4419d9...` | read-only bytes |
| F1/O19 | F1/O27 | `ram:0x8f0104` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | `sha256:e807202e7d6d...` | read-only bytes |
| F1/O13 | F1/O15 | `ram:0x8f0200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:cb2654d3381e...` | absolute relocation |
| F1/O25 | F1/O27 | `ram:0x8f0300` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:e145e8235353...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O15"])
  STATIC_FLOW_0_9["vbptr_construction_phase_dispatch/O1 / COPY"]
  STATIC_FLOW_0_10["vbptr_construction_phase_dispatch/O2 / COPY"]
  STATIC_FLOW_0_9 -->|SSA dependency / must| STATIC_FLOW_0_10
  STATIC_FLOW_0_10["vbptr_construction_phase_dispatch/O2 / COPY"]
  STATIC_FLOW_0_11["vbptr_construction_phase_dispatch/O3 / COPY"]
  STATIC_FLOW_0_10 -->|SSA dependency / must| STATIC_FLOW_0_11
  STATIC_FLOW_0_12["vbptr_construction_phase_dispatch/O4 / STORE"]
  STATIC_FLOW_0_13["vbptr_construction_phase_dispatch/O5 / LOAD"]
  STATIC_FLOW_0_12 -->|reaching STORE to LOAD / must| STATIC_FLOW_0_13
  STATIC_FLOW_0_13["vbptr_construction_phase_dispatch/O5 / LOAD"]
  STATIC_FLOW_0_14["vbptr_construction_phase_dispatch/O6 / INT_ADD"]
  STATIC_FLOW_0_13 -->|SSA dependency / must| STATIC_FLOW_0_14
  STATIC_FLOW_0_14["vbptr_construction_phase_dispatch/O6 / INT_ADD"]
  STATIC_FLOW_0_15["vbptr_construction_phase_dispatch/O7 / LOAD"]
  STATIC_FLOW_0_14 -->|SSA dependency / must| STATIC_FLOW_0_15
  STATIC_FLOW_0_15["vbptr_construction_phase_dispatch/O7 / LOAD"]
  STATIC_FLOW_0_16["vbptr_construction_phase_dispatch/O8 / INT_SEXT"]
  STATIC_FLOW_0_15 -->|SSA dependency / must| STATIC_FLOW_0_16
  STATIC_FLOW_0_11["vbptr_construction_phase_dispatch/O3 / COPY"]
  STATIC_FLOW_0_17["vbptr_construction_phase_dispatch/O9 / INT_ADD"]
  STATIC_FLOW_0_11 -->|SSA dependency / must| STATIC_FLOW_0_17
  STATIC_FLOW_0_16["vbptr_construction_phase_dispatch/O8 / INT_SEXT"]
  STATIC_FLOW_0_17["vbptr_construction_phase_dispatch/O9 / INT_ADD"]
  STATIC_FLOW_0_16 -->|SSA dependency / must| STATIC_FLOW_0_17
  STATIC_FLOW_0_17["vbptr_construction_phase_dispatch/O9 / INT_ADD"]
  STATIC_FLOW_0_19["vbptr_construction_phase_dispatch/O11 / LOAD"]
  STATIC_FLOW_0_17 -->|SSA dependency / must| STATIC_FLOW_0_19
  STATIC_FLOW_0_18["vbptr_construction_phase_dispatch/O10 / STORE"]
  STATIC_FLOW_0_19["vbptr_construction_phase_dispatch/O11 / LOAD"]
  STATIC_FLOW_0_18 -->|reaching STORE to LOAD / must| STATIC_FLOW_0_19
  STATIC_FLOW_0_19["vbptr_construction_phase_dispatch/O11 / LOAD"]
  STATIC_FLOW_0_20["vbptr_construction_phase_dispatch/O12 / INT_ADD"]
  STATIC_FLOW_0_19 -->|SSA dependency / must| STATIC_FLOW_0_20
  STATIC_FLOW_0_18["vbptr_construction_phase_dispatch/O10 / STORE"]
  STATIC_FLOW_0_21["vbptr_construction_phase_dispatch/O13 / LOAD"]
  STATIC_FLOW_0_18 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_21
  STATIC_FLOW_0_20["vbptr_construction_phase_dispatch/O12 / INT_ADD"]
  STATIC_FLOW_0_21["vbptr_construction_phase_dispatch/O13 / LOAD"]
  STATIC_FLOW_0_20 -->|SSA dependency / must| STATIC_FLOW_0_21
  STATIC_FLOW_0_21["vbptr_construction_phase_dispatch/O13 / LOAD"]
  STATIC_FLOW_0_23["vbptr_construction_phase_dispatch/O15 / CALLIND"]
  STATIC_FLOW_0_21 -->|indirect target / must| STATIC_FLOW_0_23
  STATIC_READ_0_0["ram:0x8f0004 / 4 byte(s) / read-only bytes"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_15
  STATIC_READ_0_1["ram:0x8f0200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_21
  STATIC_TARGET_0_0(["ram:0xd6b000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F1/O27"])
  STATIC_FLOW_1_9["vbptr_construction_phase_dispatch/O1 / COPY"]
  STATIC_FLOW_1_10["vbptr_construction_phase_dispatch/O2 / COPY"]
  STATIC_FLOW_1_9 -->|SSA dependency / must| STATIC_FLOW_1_10
  STATIC_FLOW_1_10["vbptr_construction_phase_dispatch/O2 / COPY"]
  STATIC_FLOW_1_11["vbptr_construction_phase_dispatch/O3 / COPY"]
  STATIC_FLOW_1_10 -->|SSA dependency / must| STATIC_FLOW_1_11
  STATIC_FLOW_1_24["vbptr_construction_phase_dispatch/O16 / STORE"]
  STATIC_FLOW_1_25["vbptr_construction_phase_dispatch/O17 / LOAD"]
  STATIC_FLOW_1_24 -->|reaching STORE to LOAD / must| STATIC_FLOW_1_25
  STATIC_FLOW_1_25["vbptr_construction_phase_dispatch/O17 / LOAD"]
  STATIC_FLOW_1_26["vbptr_construction_phase_dispatch/O18 / INT_ADD"]
  STATIC_FLOW_1_25 -->|SSA dependency / must| STATIC_FLOW_1_26
  STATIC_FLOW_1_26["vbptr_construction_phase_dispatch/O18 / INT_ADD"]
  STATIC_FLOW_1_27["vbptr_construction_phase_dispatch/O19 / LOAD"]
  STATIC_FLOW_1_26 -->|SSA dependency / must| STATIC_FLOW_1_27
  STATIC_FLOW_1_27["vbptr_construction_phase_dispatch/O19 / LOAD"]
  STATIC_FLOW_1_28["vbptr_construction_phase_dispatch/O20 / INT_SEXT"]
  STATIC_FLOW_1_27 -->|SSA dependency / must| STATIC_FLOW_1_28
  STATIC_FLOW_1_11["vbptr_construction_phase_dispatch/O3 / COPY"]
  STATIC_FLOW_1_29["vbptr_construction_phase_dispatch/O21 / INT_ADD"]
  STATIC_FLOW_1_11 -->|SSA dependency / must| STATIC_FLOW_1_29
  STATIC_FLOW_1_28["vbptr_construction_phase_dispatch/O20 / INT_SEXT"]
  STATIC_FLOW_1_29["vbptr_construction_phase_dispatch/O21 / INT_ADD"]
  STATIC_FLOW_1_28 -->|SSA dependency / must| STATIC_FLOW_1_29
  STATIC_FLOW_1_29["vbptr_construction_phase_dispatch/O21 / INT_ADD"]
  STATIC_FLOW_1_31["vbptr_construction_phase_dispatch/O23 / LOAD"]
  STATIC_FLOW_1_29 -->|SSA dependency / must| STATIC_FLOW_1_31
  STATIC_FLOW_1_30["vbptr_construction_phase_dispatch/O22 / STORE"]
  STATIC_FLOW_1_31["vbptr_construction_phase_dispatch/O23 / LOAD"]
  STATIC_FLOW_1_30 -->|reaching STORE to LOAD / must| STATIC_FLOW_1_31
  STATIC_FLOW_1_31["vbptr_construction_phase_dispatch/O23 / LOAD"]
  STATIC_FLOW_1_32["vbptr_construction_phase_dispatch/O24 / INT_ADD"]
  STATIC_FLOW_1_31 -->|SSA dependency / must| STATIC_FLOW_1_32
  STATIC_FLOW_1_18["vbptr_construction_phase_dispatch/O10 / STORE"]
  STATIC_FLOW_1_33["vbptr_construction_phase_dispatch/O25 / LOAD"]
  STATIC_FLOW_1_18 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_33
  STATIC_FLOW_1_30["vbptr_construction_phase_dispatch/O22 / STORE"]
  STATIC_FLOW_1_33["vbptr_construction_phase_dispatch/O25 / LOAD"]
  STATIC_FLOW_1_30 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_33
  STATIC_FLOW_1_32["vbptr_construction_phase_dispatch/O24 / INT_ADD"]
  STATIC_FLOW_1_33["vbptr_construction_phase_dispatch/O25 / LOAD"]
  STATIC_FLOW_1_32 -->|SSA dependency / must| STATIC_FLOW_1_33
  STATIC_FLOW_1_33["vbptr_construction_phase_dispatch/O25 / LOAD"]
  STATIC_FLOW_1_35["vbptr_construction_phase_dispatch/O27 / CALLIND"]
  STATIC_FLOW_1_33 -.->|indirect target / may| STATIC_FLOW_1_35
  STATIC_READ_1_0["ram:0x8f0104 / 4 byte(s) / read-only bytes"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_27
  STATIC_READ_1_1["ram:0x8f0300 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_33
  STATIC_TARGET_1_0(["ram:0xd6c000"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function vbptr_construction_phase_dispatch

Entry: `ram:0xd6a000`; graph revision: 1; operations: 28; values: 30.

### Independent source-model oracle

```c
struct fx_VBaseImage {
    void **vfptr;                    // +0x00
    unsigned int payload;             // +0x08
};
struct fx_VRightImage {
    int *vbptr;                       // complete +0x00
};
struct fx_VConstructionObject {
    fx_VRightImage right;             // +0x00
    unsigned char reserved_08[0x38];
    fx_VBaseImage shared;              // +0x40
};
extern int fx_BaseConstructionVBTable[];
extern int fx_DerivedConstructionVBTable[];
extern void *fx_BaseConstructionVTable[];
extern void *fx_DerivedConstructionVTable[];
void construct_and_query(fx_VConstructionObject *p) {
    p->right.vbptr = fx_BaseConstructionVBTable;
    fx_VBaseImage *base_phase = (fx_VBaseImage *)((char *)p + p->right.vbptr[1]);
    base_phase->vfptr = fx_BaseConstructionVTable;
    base_phase->vfptr[0](base_phase);
    p->right.vbptr = fx_DerivedConstructionVBTable;
    fx_VBaseImage *derived_phase = (fx_VBaseImage *)((char *)p + p->right.vbptr[1]);
    derived_phase->vfptr = fx_DerivedConstructionVTable;
    derived_phase->vfptr[0](derived_phase);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd6a000 | 0 | COPY | unique:0xd6a100:8 | const:0x8e0000:8 |
| ram:0xd6a001 | 0 | COPY | unique:0xd6a108:8 | unique:0xd6a100:8 |
| ram:0xd6a002 | 0 | COPY | unique:0xd6a110:8 | unique:0xd6a108:8 |
| ram:0xd6a003 | 0 | STORE | - | const:0x1:8, const:0x8e0000:8, const:0x8f0000:8 |
| ram:0xd6a004 | 0 | LOAD | unique:0xd6a400:8 | const:0x1:8, const:0x8e0000:8 |
| ram:0xd6a005 | 0 | INT_ADD | unique:0xd6a408:8 | unique:0xd6a400:8, const:0x4:8 |
| ram:0xd6a006 | 0 | LOAD | unique:0xd6a410:4 | const:0x1:8, unique:0xd6a408:8 |
| ram:0xd6a007 | 0 | INT_SEXT | unique:0xd6a418:8 | unique:0xd6a410:4 |
| ram:0xd6a008 | 0 | INT_ADD | unique:0xd6a420:8 | unique:0xd6a110:8, unique:0xd6a418:8 |
| ram:0xd6a009 | 0 | STORE | - | const:0x1:8, const:0x8e0040:8, const:0x8f0200:8 |
| ram:0xd6a00a | 0 | LOAD | unique:0xd6a428:8 | const:0x1:8, unique:0xd6a420:8 |
| ram:0xd6a00b | 0 | INT_ADD | unique:0xd6a430:8 | unique:0xd6a428:8, const:0x0:8 |
| ram:0xd6a00c | 0 | LOAD | unique:0xd6a438:8 | const:0x1:8, unique:0xd6a430:8 |
| ram:0xd6a00d | 0 | COPY | register:0x8:8 | unique:0xd6a420:8 |
| ram:0xd6a00e | 0 | CALLIND | - | unique:0xd6a438:8 |
| ram:0xd6a00f | 0 | STORE | - | const:0x1:8, const:0x8e0000:8, const:0x8f0100:8 |
| ram:0xd6a010 | 0 | LOAD | unique:0xd6a480:8 | const:0x1:8, const:0x8e0000:8 |
| ram:0xd6a011 | 0 | INT_ADD | unique:0xd6a488:8 | unique:0xd6a480:8, const:0x4:8 |
| ram:0xd6a012 | 0 | LOAD | unique:0xd6a490:4 | const:0x1:8, unique:0xd6a488:8 |
| ram:0xd6a013 | 0 | INT_SEXT | unique:0xd6a498:8 | unique:0xd6a490:4 |
| ram:0xd6a014 | 0 | INT_ADD | unique:0xd6a4a0:8 | unique:0xd6a110:8, unique:0xd6a498:8 |
| ram:0xd6a015 | 0 | STORE | - | const:0x1:8, const:0x8e0040:8, const:0x8f0300:8 |
| ram:0xd6a016 | 0 | LOAD | unique:0xd6a4a8:8 | const:0x1:8, unique:0xd6a4a0:8 |
| ram:0xd6a017 | 0 | INT_ADD | unique:0xd6a4b0:8 | unique:0xd6a4a8:8, const:0x0:8 |
| ram:0xd6a018 | 0 | LOAD | unique:0xd6a4b8:8 | const:0x1:8, unique:0xd6a4b0:8 |
| ram:0xd6a019 | 0 | COPY | register:0x8:8 | unique:0xd6a4a0:8 |
| ram:0xd6a01a | 0 | CALLIND | - | unique:0xd6a4b8:8 |
| ram:0xd6a01b | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 4 | 8 bytes | write | 0 | no |
| 2 | 5 | 8 bytes | read | 0 | no |
| 3 | 7 | 4 bytes | read | 4 | no |
| 4 | 10 | 8 bytes | write | 0 | no |
| 5 | 11 | 8 bytes | read | unknown | no |
| 6 | 13 | 8 bytes | read | 0 | no |
| 7 | 16 | 8 bytes | write | 0 | yes |
| 8 | 17 | 8 bytes | read | 0 | yes |
| 9 | 19 | 4 bytes | read | 4 | yes |
| 10 | 22 | 8 bytes | write | 0 | yes |
| 11 | 23 | 8 bytes | read | unknown | yes |
| 12 | 25 | 8 bytes | read | 0 | yes |

## Function vbase_base_constructor_query

Entry: `ram:0xd6b000`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned int fx_base_constructor_query(fx_VBaseImage *self) {
    return self->payload;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd6b000 | 0 | INT_ADD | unique:0xd6b100:8 | register:0x8:8, const:0x8:8 |
| ram:0xd6b001 | 0 | LOAD | unique:0xd6b108:4 | const:0x1:8, unique:0xd6b100:8 |
| ram:0xd6b002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 8 | no |

## Function vbase_derived_constructor_query

Entry: `ram:0xd6c000`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned int fx_derived_constructor_query(fx_VBaseImage *self) {
    return self->payload;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd6c000 | 0 | INT_ADD | unique:0xd6c100:8 | register:0x8:8, const:0x8:8 |
| ram:0xd6c001 | 0 | LOAD | unique:0xd6c108:4 | const:0x1:8, unique:0xd6c100:8 |
| ram:0xd6c002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O37 (F1/V1), O38 (F1/V2), O39 (F1/V3), O58 (F1/V22) |
| 1 | O44 (F1/V8), O48 (F1/V12) |
| 2 | O53 (F1/V17), O57 (F1/V21) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O37, O38, O39, O58 | `copy.same-width.bits.v1` |
| 1 | O44, O48 | `copy.same-width.bits.v1` |
| 2 | O53, O57 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G4 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O15 / actual O12 / delta 0 |
| G5 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G6 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G6 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G7 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G8 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G9 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G9 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #13 / original machine field #13 / source guard context C2 `true` via call O27 / actual O21 / delta 0 |
| G10 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G11 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G11 | 1 | yes | +0x8/4B / R | F0, F13 |
| S1 | G1, G6 | 1 | no | +0x0/8B / RW / data pointer | F1, F2, F7, F8 |
| S2 | G2, G7 | 1 | yes | +0x4/4B / R | F3, F9 |
| S3 | G3, G8 | 1 | no | +0x0/8B / W | F4, F10 |
| S4 | G4, G9 | 2 | no | +0x0/8B / R / data pointer<br>+0x8/4B / R | F5, F11, F14, F15 |
| S5 | G5, G10 | 1 | yes | +0x0/8B / R / code pointer | F6, F12 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0x8e0000 | - | must |
| G2 | unknown origin | - | - | unknown |
| G3 | absolute addressed storage | ram:0x8e0040 | - | must |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | absolute addressed storage | ram:0x8e0000 | - | must |
| G7 | unknown origin | - | - | unknown |
| G8 | absolute addressed storage | ram:0x8e0040 | - | must |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O5 (vbase_base_constructor_query / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (vbase_base_constructor_query / op2)` |
| `O5 (vbase_base_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (vbase_base_constructor_query / op2)` |
| `O3 (vbase_base_constructor_query / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (vbase_base_constructor_query / op2)` |
| `O3 (vbase_base_constructor_query / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (vbase_base_constructor_query / op2)` |
| `O40 (vbptr_construction_phase_dispatch / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (vbptr_construction_phase_dispatch / op7)` |
| `O40 (vbptr_construction_phase_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (vbptr_construction_phase_dispatch / op7)` |
| `O41 (vbptr_construction_phase_dispatch / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (vbptr_construction_phase_dispatch / op7)` |
| `O41 (vbptr_construction_phase_dispatch / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (vbptr_construction_phase_dispatch / op7)` |
| `O44 (vbptr_construction_phase_dispatch / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O19 (vbptr_construction_phase_dispatch / op11)` |
| `O44 (vbptr_construction_phase_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O19 (vbptr_construction_phase_dispatch / op11)` |
| `O45 (vbptr_construction_phase_dispatch / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O21 (vbptr_construction_phase_dispatch / op13)` |
| `O45 (vbptr_construction_phase_dispatch / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O21 (vbptr_construction_phase_dispatch / op13)` |
| `O46 (vbptr_construction_phase_dispatch / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O21 (vbptr_construction_phase_dispatch / op13)` |
| `O46 (vbptr_construction_phase_dispatch / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O21 (vbptr_construction_phase_dispatch / op13)` |
| `O49 (vbptr_construction_phase_dispatch / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O27 (vbptr_construction_phase_dispatch / op19)` |
| `O49 (vbptr_construction_phase_dispatch / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O27 (vbptr_construction_phase_dispatch / op19)` |
| `O50 (vbptr_construction_phase_dispatch / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O27 (vbptr_construction_phase_dispatch / op19)` |
| `O50 (vbptr_construction_phase_dispatch / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O27 (vbptr_construction_phase_dispatch / op19)` |
| `O53 (vbptr_construction_phase_dispatch / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (vbptr_construction_phase_dispatch / op23)` |
| `O53 (vbptr_construction_phase_dispatch / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (vbptr_construction_phase_dispatch / op23)` |
| `O54 (vbptr_construction_phase_dispatch / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O33 (vbptr_construction_phase_dispatch / op25)` |
| `O54 (vbptr_construction_phase_dispatch / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O33 (vbptr_construction_phase_dispatch / op25)` |
| `O55 (vbptr_construction_phase_dispatch / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O33 (vbptr_construction_phase_dispatch / op25)` |
| `O55 (vbptr_construction_phase_dispatch / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O33 (vbptr_construction_phase_dispatch / op25)` |
| `O72 (vbase_derived_constructor_query / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O68 (vbase_derived_constructor_query / op2)` |
| `O72 (vbase_derived_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O68 (vbase_derived_constructor_query / op2)` |
| `O70 (vbase_derived_constructor_query / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O68 (vbase_derived_constructor_query / op2)` |
| `O70 (vbase_derived_constructor_query / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O68 (vbase_derived_constructor_query / op2)` |
| `O3 (vbase_base_constructor_query / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (vbase_base_constructor_query / op2)` |
| `O41 (vbptr_construction_phase_dispatch / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (vbptr_construction_phase_dispatch / op7)` |
| `O44 (vbptr_construction_phase_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O19 (vbptr_construction_phase_dispatch / op11)` |
| `O46 (vbptr_construction_phase_dispatch / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O21 (vbptr_construction_phase_dispatch / op13)` |
| `O50 (vbptr_construction_phase_dispatch / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O27 (vbptr_construction_phase_dispatch / op19)` |
| `O53 (vbptr_construction_phase_dispatch / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (vbptr_construction_phase_dispatch / op23)` |
| `O55 (vbptr_construction_phase_dispatch / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O33 (vbptr_construction_phase_dispatch / op25)` |
| `O47 (vbptr_construction_phase_dispatch / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23 (vbptr_construction_phase_dispatch / op15)` |
| `O56 (vbptr_construction_phase_dispatch / V20)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O35 (vbptr_construction_phase_dispatch / op27)` |
| `O70 (vbase_derived_constructor_query / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O68 (vbase_derived_constructor_query / op2)` |
| `O48 (vbptr_construction_phase_dispatch / V12)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O23 (vbptr_construction_phase_dispatch / op15)` |
| `O48 (vbptr_construction_phase_dispatch / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (vbptr_construction_phase_dispatch / op14)` |
| `O57 (vbptr_construction_phase_dispatch / V21)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O34 (vbptr_construction_phase_dispatch / op26)` |
| `O57 (vbptr_construction_phase_dispatch / V21)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O35 (vbptr_construction_phase_dispatch / op27)` |
| `O5 (vbase_base_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (vbase_base_constructor_query / op2)` |
| `O40 (vbptr_construction_phase_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (vbptr_construction_phase_dispatch / op7)` |
| `O45 (vbptr_construction_phase_dispatch / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O21 (vbptr_construction_phase_dispatch / op13)` |
| `O49 (vbptr_construction_phase_dispatch / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O27 (vbptr_construction_phase_dispatch / op19)` |
| `O54 (vbptr_construction_phase_dispatch / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O33 (vbptr_construction_phase_dispatch / op25)` |
| `O72 (vbase_derived_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O68 (vbase_derived_constructor_query / op2)` |
| `O44 (vbptr_construction_phase_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O22 (vbptr_construction_phase_dispatch / op14)` |
| `O5 (vbase_base_constructor_query / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O23 (vbptr_construction_phase_dispatch / op15)` |
| `O72 (vbase_derived_constructor_query / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O35 (vbptr_construction_phase_dispatch / op27)` |
| `O53 (vbptr_construction_phase_dispatch / V17)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O34 (vbptr_construction_phase_dispatch / op26)` |
| `O48 (vbptr_construction_phase_dispatch / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O23 (vbptr_construction_phase_dispatch / op15)` |
| `O57 (vbptr_construction_phase_dispatch / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O35 (vbptr_construction_phase_dispatch / op27)` |
| `O3 (vbase_base_constructor_query / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (vbase_base_constructor_query / op2)` |
| `O70 (vbase_derived_constructor_query / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O68 (vbase_derived_constructor_query / op2)` |
| `O44 (vbptr_construction_phase_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O22 (vbptr_construction_phase_dispatch / op14)` |
| `O53 (vbptr_construction_phase_dispatch / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O34 (vbptr_construction_phase_dispatch / op26)` |
| `O3 (vbase_base_constructor_query / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O0 (vbase_base_constructor_query / op1)` |
| `O5 (vbase_base_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O0 (vbase_base_constructor_query / op1)` |
| `O70 (vbase_derived_constructor_query / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O67 (vbase_derived_constructor_query / op1)` |
| `O72 (vbase_derived_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O67 (vbase_derived_constructor_query / op1)` |
| `O5 (vbase_base_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | `O0 (vbase_base_constructor_query / op1)` |
| `O72 (vbase_derived_constructor_query / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | `O67 (vbase_derived_constructor_query / op1)` |
| `O40 (vbptr_construction_phase_dispatch / V4)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O13 (vbptr_construction_phase_dispatch / op5)` |
| `O40 (vbptr_construction_phase_dispatch / V4)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O13 (vbptr_construction_phase_dispatch / op5)` |
| `O45 (vbptr_construction_phase_dispatch / V9)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O19 (vbptr_construction_phase_dispatch / op11)` |
| `O45 (vbptr_construction_phase_dispatch / V9)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O19 (vbptr_construction_phase_dispatch / op11)` |
| `O49 (vbptr_construction_phase_dispatch / V13)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O25 (vbptr_construction_phase_dispatch / op17)` |
| `O49 (vbptr_construction_phase_dispatch / V13)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O25 (vbptr_construction_phase_dispatch / op17)` |
| `O54 (vbptr_construction_phase_dispatch / V18)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O31 (vbptr_construction_phase_dispatch / op23)` |
| `O54 (vbptr_construction_phase_dispatch / V18)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O31 (vbptr_construction_phase_dispatch / op23)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / vbase_base_constructor_query / G0 +0x8 / 4 bytes / operation vbase_base_constructor_query O2 / constant address / original guard C0 `true` | field #14 / vbptr_construction_phase_dispatch / G4 +0x8 / 4 bytes (delta +0x0, may; constant address; context C11: true) | vbptr_construction_phase_dispatch O12 -> vbase_base_constructor_query O3 | C3 / vbptr_construction_phase_dispatch / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` |
| field #13 / local observation / vbase_derived_constructor_query / G11 +0x8 / 4 bytes / operation vbase_derived_constructor_query O2 / constant address / original guard C2 `true` | field #15 / vbptr_construction_phase_dispatch / G9 +0x8 / 4 bytes (delta +0x0, may; constant address; context C12: true) | vbptr_construction_phase_dispatch O21 -> vbase_derived_constructor_query O3 | C4 / vbptr_construction_phase_dispatch / `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O5 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O72 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C11 | C0 | vbase_base_constructor_query / F0 | `true` |
| C11 | C3 | vbptr_construction_phase_dispatch / F1 | `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` |
| C12 | C2 | vbase_derived_constructor_query / F2 | `true` |
| C12 | C4 | vbptr_construction_phase_dispatch / F1 | `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O37["F1 / V1"]
  O38["F1 / V2"]
  O39["F1 / V3"]
  O40["F1 / V4"]
  O41["F1 / V5"]
  O42["F1 / V6"]
  O43["F1 / V7"]
  O44["F1 / V8"]
  O45["F1 / V9"]
  O46["F1 / V10"]
  O47["F1 / V11"]
  O48["F1 / V12"]
  O49["F1 / V13"]
  O50["F1 / V14"]
  O51["F1 / V15"]
  O52["F1 / V16"]
  O53["F1 / V17"]
  O54["F1 / V18"]
  O55["F1 / V19"]
  O56["F1 / V20"]
  O57["F1 / V21"]
  O58["F1 / V22"]
  O59["F1 / V23"]
  O61["F1 / V25"]
  O64["F1 / V28"]
  O70["F2 / V1"]
  O71["F2 / V2"]
  O72["F2 / V3"]
  O73["F2 / V4"]
  O74["F2 / V5"]
  O5 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O40 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O41
  O45 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O46
  O49 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O50
  O54 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O33| O55
  O72 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O68| O70
  O58 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O58 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O37
  O37 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O10| O38
  O38 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11| O39
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O40
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O40
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O41
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O41
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O42
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O42
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O43
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O45
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O45
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O46
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O46
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O47
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O47
  O44 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O22| O48
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O49
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O49
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O50
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O50
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O51
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O51
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O52
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O53
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O53
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O54
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O54
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O55
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O55
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O56
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O56
  O53 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O34| O57
  O72 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O67| O70
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O67| O70
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O68| O71
  O70 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O68| O71
  O48 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O5
  O48 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O5
  O57 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O35| O72
  O57 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O35| O72
  O44 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O22| O48
  O53 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O34| O57
  O48 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O5
  O57 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O35| O72
  O5 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O40 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O41
  O49 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O50
  O72 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O68| O70
  O5 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O5 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O40 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O41
  O45 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O46
  O49 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O50
  O54 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O32| O55
  O72 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O67| O70
  O72 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O67| O70
  O5 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O5 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O40 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O41
  O49 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O50
  O72 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O67| O70
  O72 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O67| O70
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +0 bytes | address calculation | O45 | unspecified | O46 | unspecified | 1 | `true` | must | 21 |
| address expression / delta +4 bytes | address calculation | O49 | unspecified | O50 | unspecified | 1 | `true` | must | 27 |
| address expression / delta +0 bytes | address calculation | O54 | unspecified | O55 | unspecified | 1 | `true` | must | 33 |
| address expression / delta +8 bytes | address calculation | O72 | unspecified | O70 | unspecified | 2 | `true` | must | 68 |
| subobject / delta +64 bytes | address calculation | O58 | unspecified | O44 | unspecified | - | `true` | must | 17 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O58 | [0,64) | O37 | [0,64) | - | `true` | must | 9 |
| exact bits | exact identity | O37 | [0,64) | O38 | [0,64) | - | `true` | must | 10 |
| exact bits | exact identity | O38 | [0,64) | O39 | [0,64) | - | `true` | must | 11 |
| computed dependency | address calculation | O59 | unspecified | O40 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O58 | unspecified | O40 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O40 | unspecified | O41 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O61 | unspecified | O41 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O59 | unspecified | O42 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O41 | unspecified | O42 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O42 | unspecified | O43 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O39 | unspecified | O44 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O43 | unspecified | O44 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O59 | unspecified | O45 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O44 | unspecified | O45 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O45 | unspecified | O46 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O64 | unspecified | O46 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O59 | unspecified | O47 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O46 | unspecified | O47 | unspecified | - | `true` | may | 21 |
| exact bits | exact identity | O44 | [0,64) | O48 | [0,64) | - | `true` | must | 22 |
| computed dependency | address calculation | O59 | unspecified | O49 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O58 | unspecified | O49 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O49 | unspecified | O50 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O61 | unspecified | O50 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O59 | unspecified | O51 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O50 | unspecified | O51 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O51 | unspecified | O52 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O39 | unspecified | O53 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O52 | unspecified | O53 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O59 | unspecified | O54 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O53 | unspecified | O54 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O54 | unspecified | O55 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O64 | unspecified | O55 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O59 | unspecified | O56 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O55 | unspecified | O56 | unspecified | - | `true` | may | 33 |
| exact bits | exact identity | O53 | [0,64) | O57 | [0,64) | - | `true` | must | 34 |
| computed dependency | address calculation | O72 | unspecified | O70 | unspecified | - | `true` | may | 67 |
| computed dependency | address calculation | O73 | unspecified | O70 | unspecified | - | `true` | may | 67 |
| computed dependency | memory load | O74 | unspecified | O71 | unspecified | - | `true` | may | 68 |
| computed dependency | memory load | O70 | unspecified | O71 | unspecified | - | `true` | may | 68 |
| call argument | call argument transfer | O48 | [0,64) | O5 | [0,64) | 3 | `true` | may | 23 |
| exact bits | call argument transfer | O48 | [0,64) | O5 | [0,64) | 3 | `true` | may | 23 |
| call argument | call argument transfer | O57 | [0,64) | O72 | [0,64) | 4 | `true` | may | 35 |
| exact bits | call argument transfer | O57 | [0,64) | O72 | [0,64) | 4 | `true` | may | 35 |
| same object | exact identity | O44 | [0,64) | O48 | [0,64) | - | `true` | must | 22 |
| same object | exact identity | O53 | [0,64) | O57 | [0,64) | - | `true` | must | 34 |
| same object | call argument transfer | O48 | [0,64) | O5 | [0,64) | 3 | `true` | may | 23 |
| same object | call argument transfer | O57 | [0,64) | O72 | [0,64) | 4 | `true` | may | 35 |
| subobject / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 1 | `true` | must | 15 |
| subobject / delta +4 bytes | address calculation | O49 | unspecified | O50 | unspecified | 1 | `true` | must | 27 |
| subobject / delta +8 bytes | address calculation | O72 | unspecified | O70 | unspecified | 2 | `true` | must | 68 |
| address expression / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | may | 0 |
| address expression / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 1 | `true` | must | 14 |
| address expression / delta +0 bytes | address calculation | O45 | unspecified | O46 | unspecified | 1 | `true` | must | 20 |
| address expression / delta +4 bytes | address calculation | O49 | unspecified | O50 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +0 bytes | address calculation | O54 | unspecified | O55 | unspecified | 1 | `true` | must | 32 |
| address expression / delta +8 bytes | address calculation | O72 | unspecified | O70 | unspecified | 2 | `true` | must | 67 |
| address expression / delta +8 bytes | address calculation | O72 | unspecified | O70 | unspecified | 4 | `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | may | 67 |
| subobject / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=15) && (true)` | may | 0 |
| subobject / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +4 bytes | address calculation | O49 | unspecified | O50 | unspecified | 1 | `true` | must | 26 |
| subobject / delta +8 bytes | address calculation | O72 | unspecified | O70 | unspecified | 2 | `true` | must | 67 |
| subobject / delta +8 bytes | address calculation | O72 | unspecified | O70 | unspecified | 4 | `callsite(psm-function-sha256-v1-909dbc2bb3d2d951e12d3b5797c1d72c84323b84ef08e97e5cba45e4a2bef0fd,op=27) && (true)` | may | 67 |

## Independent machine oracle

### MUST

- The base-phase vbptr LOAD is supplied by the base constructor STORE and its table-entry LOAD supports SubobjectAt(+0x40).
- The later derived-phase STORE and LOAD still select the derived vbtable and method candidate, but the preceding CALLIND leaves memory-effect uncertainty; the model therefore does not claim a second MUST SubobjectAt relation from that route.
- Both method bodies observe the four-byte payload at virtual-base-relative offset +0x08; the later receiver relation remains conditional and its unresolved frontier is shown explicitly.

### MAY

- Both CALLINDs retain a residual unknown target alternative, and the later target expression retains the prior call's effect uncertainty despite its exact phase-specific method candidate.

### MUST NOT

- The derived-phase call uses the base-constructor table or method after the later vbptr/vptr STOREs.
- A later phase inherits the first phase's unconditional layout certainty despite an unresolved call effect.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `vbptr_construction_phase_dispatch/O16` / G6 / context C1: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `vbptr_construction_phase_dispatch/O22` / G8 / context C1: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **opaque_address_root** at `vbptr_construction_phase_dispatch/O23` / G9 / context C1: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **residual_call_target** at `vbptr_construction_phase_dispatch/O4` / context C1: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **residual_call_target** at `vbptr_construction_phase_dispatch/O10` / context C1: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `vbptr_construction_phase_dispatch/O16` / context C1: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `vbptr_construction_phase_dispatch/O22` / context C1: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **static_dispatch_runtime_memory_incomplete** at `vbptr_construction_phase_dispatch/O27` / context C4: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `vbptr_construction_phase_dispatch/O15` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `vbptr_construction_phase_dispatch/O27` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **unknown_memory_endianness** at `vbptr_construction_phase_dispatch/O5` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `vbptr_construction_phase_dispatch/O7` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **field_memory_address_unresolved** at `vbptr_construction_phase_dispatch/O11` / G4 / context C1: The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
- **local_store_not_proven_reaching** at `vbptr_construction_phase_dispatch/O13` / G5 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_memory_endianness** at `vbptr_construction_phase_dispatch/O17` / G6 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `vbptr_construction_phase_dispatch/O19` / G7 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **field_memory_address_unresolved** at `vbptr_construction_phase_dispatch/O23` / G9 / context C1: The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
- **unknown_call_or_memory_history** at `vbptr_construction_phase_dispatch/O25` / G10 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
