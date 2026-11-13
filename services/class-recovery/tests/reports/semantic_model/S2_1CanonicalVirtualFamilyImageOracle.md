# S2_1CanonicalVirtualFamilyImageOracle

The source-only oracle describes an Entity/Vehicle/Ped virtual family, while the analyzer receives generic machine labels and explicit fixture-defined object and three-slot table images. The reports show two update CALLINDs resolving through distinct vptr and +0x08 table-slot relocations. The host compiler's class layout and names are not analyzer inputs, and residual runtime targets remain open.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S2.1_canonical_virtual_family_image_oracle` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 4 / 21 / 31 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 6 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 49 / 8 / 41 / 6 |
| Source instructions / exact encodings / observed bytes | 21 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `image_callsite_A` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `image_callsite_B` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `image_method_B` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `image_method_A` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-42db08a6c7deba4c...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-55ff2851b8ab2b8d...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-6c72597bb51debe7...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 152 B / 5 / 11 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xd00000 (absolute fallback)` | 40 B | `gdf-machine-data-region-sha256-v1-8edc15d91bb0e0e9...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-5421d4b79f295f90...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd00100 (absolute fallback)` | 40 B | `gdf-machine-data-region-sha256-v1-43b63c7d2f5f5571...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-5a5449f6e31fb8dc...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd01000 (absolute fallback)` | 24 B | `gdf-machine-data-region-sha256-v1-9d908ecfb6b256de...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1a0c8572f1e47d43...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd01100 (absolute fallback)` | 24 B | `gdf-machine-data-region-sha256-v1-9d908ecfb6b256de...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1a0c8572f1e47d43...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd01200 (absolute fallback)` | 24 B | `gdf-machine-data-region-sha256-v1-9d908ecfb6b256de...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1a0c8572f1e47d43...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xd00000 (absolute fallback)` | 8 B | absolute | `ram:0xd01100 (absolute fallback)` | 0 |
| `ram:0xd00100 (absolute fallback)` | 8 B | absolute | `ram:0xd01200 (absolute fallback)` | 0 |
| `ram:0xd01000 (absolute fallback)` | 8 B | absolute | `ram:0xd20000 (absolute fallback)` | 0 |
| `ram:0xd01008 (absolute fallback)` | 8 B | absolute | `ram:0xd20100 (absolute fallback)` | 0 |
| `ram:0xd01010 (absolute fallback)` | 8 B | absolute | `ram:0xd20200 (absolute fallback)` | 0 |
| `ram:0xd01100 (absolute fallback)` | 8 B | absolute | `ram:0xd21000 (absolute fallback)` | 0 |
| `ram:0xd01108 (absolute fallback)` | 8 B | absolute | `ram:0xd21100 (absolute fallback)` | 0 |
| `ram:0xd01110 (absolute fallback)` | 8 B | absolute | `ram:0xd21200 (absolute fallback)` | 0 |
| `ram:0xd01200 (absolute fallback)` | 8 B | absolute | `ram:0xd22000 (absolute fallback)` | 0 |
| `ram:0xd01208 (absolute fallback)` | 8 B | absolute | `ram:0xd22100 (absolute fallback)` | 0 |
| `ram:0xd01210 (absolute fallback)` | 8 B | absolute | `ram:0xd22200 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `image_callsite_A` at `ram:0xd10000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `image_callsite_B` at `ram:0xd10100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `image_method_B` at `ram:0xd22100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `image_method_A` at `ram:0xd21100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F0/O5 | image_method_A | `ram:0xd21100` | 3 | yes | yes |
| F1/O5 | image_method_B | `ram:0xd22100` | 3 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F0/O1 | F0/O5 | `ram:0xd00000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:1cf59d7ccf07...` | absolute relocation |
| F0/O3 | F0/O5 | `ram:0xd01108` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:354cbf0dea1c...` | absolute relocation |
| F1/O1 | F1/O5 | `ram:0xd00100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:5d34534f9c98...` | absolute relocation |
| F1/O3 | F1/O5 | `ram:0xd01208` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:09348e4cef15...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F0/O5"])
  STATIC_FLOW_0_0["image_callsite_A/O1 / LOAD"]
  STATIC_FLOW_0_1["image_callsite_A/O2 / INT_ADD"]
  STATIC_FLOW_0_0 -->|SSA dependency / must| STATIC_FLOW_0_1
  STATIC_FLOW_0_1["image_callsite_A/O2 / INT_ADD"]
  STATIC_FLOW_0_2["image_callsite_A/O3 / LOAD"]
  STATIC_FLOW_0_1 -->|SSA dependency / must| STATIC_FLOW_0_2
  STATIC_FLOW_0_2["image_callsite_A/O3 / LOAD"]
  STATIC_FLOW_0_4["image_callsite_A/O5 / CALLIND"]
  STATIC_FLOW_0_2 -->|indirect target / must| STATIC_FLOW_0_4
  STATIC_READ_0_0["ram:0xd00000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_0
  STATIC_READ_0_1["ram:0xd01108 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_2
  STATIC_TARGET_0_0(["ram:0xd21100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F1/O5"])
  STATIC_FLOW_1_14["image_callsite_B/O1 / LOAD"]
  STATIC_FLOW_1_15["image_callsite_B/O2 / INT_ADD"]
  STATIC_FLOW_1_14 -->|SSA dependency / must| STATIC_FLOW_1_15
  STATIC_FLOW_1_15["image_callsite_B/O2 / INT_ADD"]
  STATIC_FLOW_1_16["image_callsite_B/O3 / LOAD"]
  STATIC_FLOW_1_15 -->|SSA dependency / must| STATIC_FLOW_1_16
  STATIC_FLOW_1_16["image_callsite_B/O3 / LOAD"]
  STATIC_FLOW_1_18["image_callsite_B/O5 / CALLIND"]
  STATIC_FLOW_1_16 -->|indirect target / must| STATIC_FLOW_1_18
  STATIC_READ_1_0["ram:0xd00100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_14
  STATIC_READ_1_1["ram:0xd01208 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_16
  STATIC_TARGET_1_0(["ram:0xd22100"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function image_callsite_A

Entry: `ram:0xd10000`; graph revision: 1; operations: 6; values: 8.

### Independent source-model oracle

```c
struct fx_VirtualEntity {
    virtual ~fx_VirtualEntity();
    virtual unsigned long long update(unsigned int delta) = 0;
    virtual fx_VirtualEntity *get_self();
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    void *child;
};
struct fx_VirtualVehicle : fx_VirtualEntity {
    unsigned long long speed;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualVehicle *get_self() override;
};
struct fx_VirtualPed : fx_VirtualEntity {
    unsigned int stamina;
    unsigned int pose;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualPed *get_self() override;
};
// These records document fixture bytes; the host C++ compiler layout is not used.
struct fx_EntityImage {
    unsigned long long vfptr;
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    unsigned long long child;
}; // size 0x20
struct fx_VehicleImage {
    fx_EntityImage base;
    unsigned long long speed; // +0x20
};
struct fx_PedImage {
    fx_EntityImage base;
    unsigned int stamina; // +0x20
    unsigned int pose; // +0x24
};
struct fx_VtableImage {
    unsigned long long deleting_destructor; // slot +0x00
    unsigned long long update; // slot +0x08
    unsigned long long get_self; // slot +0x10
};
static const fx_VtableImage VT_ENTITY = {0xD20000, 0xD20100, 0xD20200};
static const fx_VtableImage VT_VEHICLE = {0xD21000, 0xD21100, 0xD21200};
static const fx_VtableImage VT_PED = {0xD22000, 0xD22100, 0xD22200};
static const fx_VehicleImage VEHICLE_IMAGE = {
    {0xD01100, 0x1111222233334444, 1, 0x101, 0}, 0x200
};
static const fx_PedImage PED_IMAGE = {
    {0xD01200, 0x5555666677778888, 2, 0x202, 0}, 0x33, 0x44
};
unsigned long long call_vehicle_update(fx_VirtualVehicle *object) {
    return object->update(1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd10000 | 0 | LOAD | unique:0xd10100:8 | const:0x1:8, const:0xd00000:8 |
| ram:0xd10001 | 0 | INT_ADD | unique:0xd10108:8 | unique:0xd10100:8, const:0x8:8 |
| ram:0xd10002 | 0 | LOAD | unique:0xd10110:8 | const:0x1:8, unique:0xd10108:8 |
| ram:0xd10003 | 0 | COPY | register:0x8:8 | const:0xd00000:8 |
| ram:0xd10004 | 0 | CALLIND | - | unique:0xd10110:8 |
| ram:0xd10005 | 0 | RETURN | - | const:0x0:8 |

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

## Function image_callsite_B

Entry: `ram:0xd10100`; graph revision: 2; operations: 6; values: 8.

### Independent source-model oracle

```c
struct fx_VirtualEntity {
    virtual ~fx_VirtualEntity();
    virtual unsigned long long update(unsigned int delta) = 0;
    virtual fx_VirtualEntity *get_self();
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    void *child;
};
struct fx_VirtualVehicle : fx_VirtualEntity {
    unsigned long long speed;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualVehicle *get_self() override;
};
struct fx_VirtualPed : fx_VirtualEntity {
    unsigned int stamina;
    unsigned int pose;
    unsigned long long update(unsigned int delta) override;
    fx_VirtualPed *get_self() override;
};
// These records document fixture bytes; the host C++ compiler layout is not used.
struct fx_EntityImage {
    unsigned long long vfptr;
    unsigned long long id;
    unsigned int kind;
    unsigned int flags;
    unsigned long long child;
}; // size 0x20
struct fx_VehicleImage {
    fx_EntityImage base;
    unsigned long long speed; // +0x20
};
struct fx_PedImage {
    fx_EntityImage base;
    unsigned int stamina; // +0x20
    unsigned int pose; // +0x24
};
struct fx_VtableImage {
    unsigned long long deleting_destructor; // slot +0x00
    unsigned long long update; // slot +0x08
    unsigned long long get_self; // slot +0x10
};
static const fx_VtableImage VT_ENTITY = {0xD20000, 0xD20100, 0xD20200};
static const fx_VtableImage VT_VEHICLE = {0xD21000, 0xD21100, 0xD21200};
static const fx_VtableImage VT_PED = {0xD22000, 0xD22100, 0xD22200};
static const fx_VehicleImage VEHICLE_IMAGE = {
    {0xD01100, 0x1111222233334444, 1, 0x101, 0}, 0x200
};
static const fx_PedImage PED_IMAGE = {
    {0xD01200, 0x5555666677778888, 2, 0x202, 0}, 0x33, 0x44
};
unsigned long long call_ped_update(fx_VirtualPed *object) {
    return object->update(1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd10100 | 0 | LOAD | unique:0xd10200:8 | const:0x1:8, const:0xd00100:8 |
| ram:0xd10101 | 0 | INT_ADD | unique:0xd10208:8 | unique:0xd10200:8, const:0x8:8 |
| ram:0xd10102 | 0 | LOAD | unique:0xd10210:8 | const:0x1:8, unique:0xd10208:8 |
| ram:0xd10103 | 0 | COPY | register:0x8:8 | const:0xd00100:8 |
| ram:0xd10104 | 0 | CALLIND | - | unique:0xd10210:8 |
| ram:0xd10105 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 3 | 8 bytes | read | 8 | no |

## Function image_method_A

Entry: `ram:0xd21100`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_VirtualVehicle_update(fx_VirtualVehicle *self, unsigned int delta) {
    return self->speed;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd21100 | 0 | INT_ADD | unique:0xd21200:8 | register:0x8:8, const:0x20:8 |
| ram:0xd21101 | 0 | LOAD | unique:0xd21208:8 | const:0x1:8, unique:0xd21200:8 |
| ram:0xd21102 | 0 | COPY | register:0x0:8 | unique:0xd21208:8 |
| ram:0xd21103 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 32 | no |

## Function image_method_B

Entry: `ram:0xd22100`; graph revision: 4; operations: 5; values: 8.

### Independent source-model oracle

```c
unsigned long long fx_VirtualPed_update(fx_VirtualPed *self, unsigned int delta) {
    return (unsigned long long)self->stamina;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd22100 | 0 | INT_ADD | unique:0xd22200:8 | register:0x8:8, const:0x20:8 |
| ram:0xd22101 | 0 | LOAD | unique:0xd22208:4 | const:0x1:8, unique:0xd22200:8 |
| ram:0xd22102 | 0 | INT_ZEXT | unique:0xd22210:8 | unique:0xd22208:4 |
| ram:0xd22103 | 0 | COPY | register:0x0:8 | unique:0xd22210:8 |
| ram:0xd22104 | 0 | RETURN | - | const:0x0:8 |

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
| 0 | O9 (F0/V4), O11 (F0/V6) |
| 1 | O23 (F1/V4), O25 (F1/V6) |
| 2 | O35 (F2/V3), O36 (F2/V4) |
| 3 | O46 (F3/V2), O47 (F3/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O11 | `copy.same-width.bits.v1` |
| 1 | O23, O25 | `copy.same-width.bits.v1` |
| 2 | O35, O36 | `copy.same-width.bits.v1` |
| 3 | O46, O47 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5 / original machine field #5 / source guard context C3 `true` via call O5 / actual O4 / delta 0 |
| G1 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G2 | 32 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #4 / original machine field #4 / source guard context C2 `true` via call O5 / actual O4 / delta 0 |
| G3 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G4 | 32 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G5 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x0/8B / R / data pointer<br>+0x20/8B / R | F0, F7 |
| S1 | G1, G3 | 1 | yes | +0x8/8B / R / code pointer | F1, F3 |
| S2 | G2 | 2 | yes | +0x0/8B / R / data pointer<br>+0x20/4B / R / integer | F2, F6 |
| S3 | G4 | 1 | yes | +0x20/4B / R / integer | F4 |
| S4 | G5 | 1 | yes | +0x20/8B / R | F5 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0xd00000 | - | must |
| G1 | unknown origin | - | - | unknown |
| G2 | absolute addressed storage | ram:0xd00100 | - | must |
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
| `O6 (image_callsite_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (image_callsite_A / op3)` |
| `O6 (image_callsite_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (image_callsite_A / op3)` |
| `O7 (image_callsite_A / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (image_callsite_A / op3)` |
| `O7 (image_callsite_A / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (image_callsite_A / op3)` |
| `O20 (image_callsite_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (image_callsite_B / op3)` |
| `O20 (image_callsite_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (image_callsite_B / op3)` |
| `O21 (image_callsite_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (image_callsite_B / op3)` |
| `O21 (image_callsite_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (image_callsite_B / op3)` |
| `O37 (image_method_B / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O29 (image_method_B / op2)` |
| `O37 (image_method_B / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O29 (image_method_B / op2)` |
| `O33 (image_method_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O29 (image_method_B / op2)` |
| `O33 (image_method_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O29 (image_method_B / op2)` |
| `O48 (image_method_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O42 (image_method_A / op2)` |
| `O48 (image_method_A / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O42 (image_method_A / op2)` |
| `O45 (image_method_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O42 (image_method_A / op2)` |
| `O45 (image_method_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O42 (image_method_A / op2)` |
| `O35 (image_method_B / V3)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O30 (image_method_B / op3)` |
| `O34 (image_method_B / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O30 (image_method_B / op3)` |
| `O7 (image_callsite_A / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (image_callsite_A / op3)` |
| `O8 (image_callsite_A / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (image_callsite_A / op5)` |
| `O21 (image_callsite_B / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (image_callsite_B / op3)` |
| `O22 (image_callsite_B / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O18 (image_callsite_B / op5)` |
| `O33 (image_method_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O29 (image_method_B / op2)` |
| `O45 (image_method_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O42 (image_method_A / op2)` |
| `O23 (image_callsite_B / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-830bdd17c18ff8dd248725c0e6553f8f23f7c9c995ddb9bbfa0847cf4ec6ac65,op=5) && (true)` | `O18 (image_callsite_B / op5)` |
| `O9 (image_callsite_A / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1ad52ddda60cce7f10ca6570b3d16275968469913191d3faae427e2f5d4ef48a,op=5) && (true)` | `O4 (image_callsite_A / op5)` |
| `O6 (image_callsite_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (image_callsite_A / op3)` |
| `O20 (image_callsite_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (image_callsite_B / op3)` |
| `O37 (image_method_B / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O29 (image_method_B / op2)` |
| `O48 (image_method_A / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O42 (image_method_A / op2)` |
| `O25 (image_callsite_B / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-830bdd17c18ff8dd248725c0e6553f8f23f7c9c995ddb9bbfa0847cf4ec6ac65,op=5) && (true)` | `O17 (image_callsite_B / op4)` |
| `O11 (image_callsite_A / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1ad52ddda60cce7f10ca6570b3d16275968469913191d3faae427e2f5d4ef48a,op=5) && (true)` | `O3 (image_callsite_A / op4)` |
| `O23 (image_callsite_B / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-830bdd17c18ff8dd248725c0e6553f8f23f7c9c995ddb9bbfa0847cf4ec6ac65,op=5) && (true)` | `O18 (image_callsite_B / op5)` |
| `O9 (image_callsite_A / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-1ad52ddda60cce7f10ca6570b3d16275968469913191d3faae427e2f5d4ef48a,op=5) && (true)` | `O4 (image_callsite_A / op5)` |
| `O25 (image_callsite_B / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-830bdd17c18ff8dd248725c0e6553f8f23f7c9c995ddb9bbfa0847cf4ec6ac65,op=5) && (true)` | `O17 (image_callsite_B / op4)` |
| `O11 (image_callsite_A / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-1ad52ddda60cce7f10ca6570b3d16275968469913191d3faae427e2f5d4ef48a,op=5) && (true)` | `O3 (image_callsite_A / op4)` |
| `O36 (image_method_B / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O31 (image_method_B / op4)` |
| `O6 (image_callsite_A / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O0 (image_callsite_A / op1)` |
| `O6 (image_callsite_A / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O0 (image_callsite_A / op1)` |
| `O20 (image_callsite_B / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O14 (image_callsite_B / op1)` |
| `O20 (image_callsite_B / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O14 (image_callsite_B / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #4 / local observation / image_method_B / G4 +0x20 / 4 bytes / operation image_method_B O2 / constant address / original guard C2 `true` | field #6 / image_callsite_B / G2 +0x20 / 4 bytes (delta +0x0, may; constant address; context C10: true) | image_callsite_B O4 -> image_method_B O5 | C5 / image_callsite_B / `callsite(psm-function-sha256-v1-830bdd17c18ff8dd248725c0e6553f8f23f7c9c995ddb9bbfa0847cf4ec6ac65,op=5) && (true)` |
| field #5 / local observation / image_method_A / G5 +0x20 / 8 bytes / operation image_method_A O2 / constant address / original guard C3 `true` | field #7 / image_callsite_A / G0 +0x20 / 8 bytes (delta +0x0, may; constant address; context C11: true) | image_callsite_A O4 -> image_method_A O4 | C4 / image_callsite_A / `callsite(psm-function-sha256-v1-1ad52ddda60cce7f10ca6570b3d16275968469913191d3faae427e2f5d4ef48a,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C4 | 0 | yes | F0 | O48 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O37 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C2 | image_method_B / F2 | `true` |
| C10 | C5 | image_callsite_B / F1 | `callsite(psm-function-sha256-v1-830bdd17c18ff8dd248725c0e6553f8f23f7c9c995ddb9bbfa0847cf4ec6ac65,op=5) && (true)` |
| C11 | C3 | image_method_A / F3 | `true` |
| C11 | C4 | image_callsite_A / F0 | `callsite(psm-function-sha256-v1-1ad52ddda60cce7f10ca6570b3d16275968469913191d3faae427e2f5d4ef48a,op=5) && (true)` |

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
  O20["F1 / V1"]
  O21["F1 / V2"]
  O22["F1 / V3"]
  O23["F1 / V4"]
  O24["F1 / V5"]
  O25["F1 / V6"]
  O26["F1 / V7"]
  O33["F2 / V1"]
  O34["F2 / V2"]
  O35["F2 / V3"]
  O36["F2 / V4"]
  O37["F2 / V5"]
  O38["F2 / V6"]
  O39["F2 / V7"]
  O45["F3 / V1"]
  O46["F3 / V2"]
  O47["F3 / V3"]
  O48["F3 / V4"]
  O49["F3 / V5"]
  O50["F3 / V6"]
  O6 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O20 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O21
  O37 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O33
  O48 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O42| O45
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O11 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O9
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O21
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O21
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O22
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O22
  O25 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O17| O23
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O33
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O33
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O34
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O34
  O34 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O30| O35
  O35 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O31| O36
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O45
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O45
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O42| O46
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O42| O46
  O46 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O43| O47
  O9 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O4| O48
  O9 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O4| O48
  O23 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O18| O37
  O23 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O18| O37
  O11 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O9
  O25 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O17| O23
  O9 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O4| O48
  O23 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O18| O37
  O6 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O20 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O21
  O37 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O33
  O48 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O42| O45
  O6 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O20 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O21
  O37 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O33
  O48 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O41| O45
  O6 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O20 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O21
  O37 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O33
  O48 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O41| O45
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 1 | `true` | must | 16 |
| address expression / delta +32 bytes | address calculation | O37 | unspecified | O33 | unspecified | 2 | `true` | must | 29 |
| address expression / delta +32 bytes | address calculation | O48 | unspecified | O45 | unspecified | 3 | `true` | must | 42 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O12 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O10 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O7 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O11 | [0,64) | O9 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O24 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O25 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O20 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O26 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O24 | unspecified | O22 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O21 | unspecified | O22 | unspecified | - | `true` | may | 16 |
| exact bits | exact identity | O25 | [0,64) | O23 | [0,64) | - | `true` | must | 17 |
| computed dependency | address calculation | O37 | unspecified | O33 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O38 | unspecified | O33 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O39 | unspecified | O34 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O33 | unspecified | O34 | unspecified | - | `true` | may | 29 |
| computed dependency | zero extension | O34 | unspecified | O35 | unspecified | - | `true` | may | 30 |
| exact bits | exact identity | O35 | [0,64) | O36 | [0,64) | - | `true` | must | 31 |
| computed dependency | address calculation | O48 | unspecified | O45 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O49 | unspecified | O45 | unspecified | - | `true` | may | 41 |
| computed dependency | memory load | O50 | unspecified | O46 | unspecified | - | `true` | may | 42 |
| computed dependency | memory load | O45 | unspecified | O46 | unspecified | - | `true` | may | 42 |
| exact bits | exact identity | O46 | [0,64) | O47 | [0,64) | - | `true` | must | 43 |
| call argument | call argument transfer | O9 | [0,64) | O48 | [0,64) | 4 | `true` | may | 4 |
| exact bits | call argument transfer | O9 | [0,64) | O48 | [0,64) | 4 | `true` | may | 4 |
| call argument | call argument transfer | O23 | [0,64) | O37 | [0,64) | 5 | `true` | may | 18 |
| exact bits | call argument transfer | O23 | [0,64) | O37 | [0,64) | 5 | `true` | may | 18 |
| same object | exact identity | O11 | [0,64) | O9 | [0,64) | - | `true` | must | 3 |
| same object | exact identity | O25 | [0,64) | O23 | [0,64) | - | `true` | must | 17 |
| same object | call argument transfer | O9 | [0,64) | O48 | [0,64) | 4 | `true` | may | 4 |
| same object | call argument transfer | O23 | [0,64) | O37 | [0,64) | 5 | `true` | may | 18 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 1 | `true` | must | 16 |
| subobject / delta +32 bytes | address calculation | O37 | unspecified | O33 | unspecified | 2 | `true` | must | 29 |
| subobject / delta +32 bytes | address calculation | O48 | unspecified | O45 | unspecified | 3 | `true` | must | 42 |
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +32 bytes | address calculation | O37 | unspecified | O33 | unspecified | 2 | `true` | must | 28 |
| address expression / delta +32 bytes | address calculation | O48 | unspecified | O45 | unspecified | 3 | `true` | must | 41 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 1 | `true` | must | 15 |
| subobject / delta +32 bytes | address calculation | O37 | unspecified | O33 | unspecified | 2 | `true` | must | 28 |
| subobject / delta +32 bytes | address calculation | O48 | unspecified | O45 | unspecified | 3 | `true` | must | 41 |

## Independent machine oracle

### MUST

- The independent byte oracle pins Entity's 0x20-byte base image and Vehicle/Ped payloads at +0x20.
- Each derived image has a read-only vptr relocation to its own exact three-slot canonical table.
- The table's +0x08 update relocation resolves Vehicle and Ped dispatch to two distinct generic method bodies.
- The semantic image-read facts retain both vptr and update-slot addresses, absolute relocation kinds, and content digests.

### MAY

- The three-slot image is a fixture-defined ABI record, not a universal compiler vtable rule.
- Resolved relocation candidates retain residual unknown because these image facts do not prove all runtime dispatch paths.

### MUST NOT

- The source-only names fx_VirtualEntity, fx_VirtualVehicle, and fx_VirtualPed do not appear in analyzer function identities.
- An exact vtable target candidate does not by itself prove a source class name or closed-world target set.

## Unresolved frontiers

- **call_target_residual_unknown** at `image_callsite_A/O5` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `image_callsite_B/O5` / context C5: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `image_callsite_A/O1` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `image_callsite_A/O3` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `image_callsite_B/O1` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `image_callsite_B/O3` / G3 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
