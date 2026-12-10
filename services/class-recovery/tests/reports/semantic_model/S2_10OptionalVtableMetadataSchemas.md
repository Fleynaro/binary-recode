# S2_10OptionalVtableMetadataSchemas

Three machine-only virtual-dispatch fixtures pin the real address point from an exact object-vptr relocation. One table has Itanium type_info, one has a structurally checked MSVC x64 Complete Object Locator, and one has mapped arbitrary bytes. The reports must distinguish the call's method slot from table[-1], preserve digest-only read provenance, and leave the decoy and all source-level hierarchy claims unresolved.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S2.10_optional_vtable_metadata_schemas` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 7 / 31 / 46 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 9 / 6 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 72 / 12 / 57 / 9 |
| Source instructions / exact encodings / observed bytes | 31 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Provider-supplied source image mapping

This section records only source metadata explicitly supplied to the build. Load bases describe the current image mapping; function anchors use module-relative entries when available. A whole image-set identity is withheld unless the provider also attests that this module list is exhaustive.

| Target architecture | Image-set content ID |
|---|---|
| `x86_64_optional_rtti_fixture_v1` | `sha256:optional-rtti-fixture-image-set` |

| Module inventory completeness | Provider attested complete |
|---|---|
| not attested |

| Module identity | Image content ID | Current load base | Mapped size |
|---|---|---:|---:|
| `optional-rtti-fixture-module` | `sha256:optional-rtti-fixture-module` | `ram:0xe00000` | 262144 B |

| Function entity | Module identity | Entry RVA |
|---|---|---:|
| `metadata_target_B` | `optional-rtti-fixture-module` | `0x20100` |
| `metadata_dispatch_B` | `optional-rtti-fixture-module` | `0x10100` |
| `metadata_slot_zero` | `optional-rtti-fixture-module` | `0x20300` |
| `metadata_target_A` | `optional-rtti-fixture-module` | `0x20000` |
| `metadata_dispatch_C` | `optional-rtti-fixture-module` | `0x10200` |
| `metadata_target_C` | `optional-rtti-fixture-module` | `0x20200` |
| `metadata_dispatch_A` | `optional-rtti-fixture-module` | `0x10000` |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `metadata_target_B` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `metadata_dispatch_B` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `metadata_slot_zero` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `metadata_target_A` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `metadata_dispatch_C` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `metadata_target_C` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `metadata_dispatch_A` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-91a696175fe0151b...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-afa6625908bb3acb...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-f23244ab1d2d0a9c...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 252 B / 15 / 14 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Module coverage and derived image identities

Coverage counts only exact mapped regions. Partial rows retain their known-byte inventory identity, but do not claim a whole-image digest.

| Module | Known bytes / image size | Regions | Relocations | Coverage | Derived normalized image ID | Identity stability |
|---|---:|---:|---:|---|---|---|
| `optional-rtti-fixture-module` | 252 / 262144 B | 15 | 14 | partial | `unavailable` | module-relative |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `optional-rtti-fixture-module+0x1000` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x1100` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x1200` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x3000` | 32 B | `gdf-machine-data-region-sha256-v1-66687aadf862bd77...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-7bd9f104be2c9146...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x3400` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x3500` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-af5570f5a1810b7a...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x3600` | 10 B | `gdf-machine-data-region-sha256-v1-09926c6ecbf76236...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-09926c6ecbf76236...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x4000` | 24 B | `gdf-machine-data-region-sha256-v1-9d908ecfb6b256de...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1a0c8572f1e47d43...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x5000` | 24 B | `gdf-machine-data-region-sha256-v1-6978c1b84f044574...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-6978c1b84f044574...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x5100` | 16 B | `gdf-machine-data-region-sha256-v1-78192776eb891cc9...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-78192776eb891cc9...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x5200` | 4 B | `gdf-machine-data-region-sha256-v1-77035b91195aea8c...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-77035b91195aea8c...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x5300` | 28 B | `gdf-machine-data-region-sha256-v1-103e192a3d473e87...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-103e192a3d473e87...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x5400` | 34 B | `gdf-machine-data-region-sha256-v1-40e69604ab5da509...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-c38bc8556c118fef...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x5500` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-af5570f5a1810b7a...` | read-only, non-executable | little-endian | module-relative |
| `optional-rtti-fixture-module+0x6000` | 24 B | `gdf-machine-data-region-sha256-v1-9eed260a5e442e39...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-43e01d1d208aa764...` | read-only, non-executable | little-endian | module-relative |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `optional-rtti-fixture-module+0x1000` | 8 B | absolute | `optional-rtti-fixture-module+0x3010` | 0 |
| `optional-rtti-fixture-module+0x1100` | 8 B | absolute | `optional-rtti-fixture-module+0x4008` | 0 |
| `optional-rtti-fixture-module+0x1200` | 8 B | absolute | `optional-rtti-fixture-module+0x6008` | 0 |
| `optional-rtti-fixture-module+0x3008` | 8 B | absolute | `optional-rtti-fixture-module+0x3400` | 0 |
| `optional-rtti-fixture-module+0x3010` | 8 B | absolute | `optional-rtti-fixture-module+0x20300` | 0 |
| `optional-rtti-fixture-module+0x3018` | 8 B | absolute | `optional-rtti-fixture-module+0x20000` | 0 |
| `optional-rtti-fixture-module+0x3400` | 8 B | absolute | `optional-rtti-fixture-module+0x3500` | 0 |
| `optional-rtti-fixture-module+0x3408` | 8 B | absolute | `optional-rtti-fixture-module+0x3600` | 0 |
| `optional-rtti-fixture-module+0x4000` | 8 B | absolute | `optional-rtti-fixture-module+0x5000` | 0 |
| `optional-rtti-fixture-module+0x4008` | 8 B | absolute | `optional-rtti-fixture-module+0x20300` | 0 |
| `optional-rtti-fixture-module+0x4010` | 8 B | absolute | `optional-rtti-fixture-module+0x20100` | 0 |
| `optional-rtti-fixture-module+0x5400` | 8 B | absolute | `optional-rtti-fixture-module+0x5500` | 0 |
| `optional-rtti-fixture-module+0x6008` | 8 B | absolute | `optional-rtti-fixture-module+0x20300` | 0 |
| `optional-rtti-fixture-module+0x6010` | 8 B | absolute | `optional-rtti-fixture-module+0x20200` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `metadata_target_B` at `ram:0xe20100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `metadata_dispatch_B` at `ram:0xe10100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `metadata_target_A` at `ram:0xe20000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `metadata_dispatch_C` at `ram:0xe10200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `metadata_target_C` at `ram:0xe20200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `metadata_dispatch_A` at `ram:0xe10000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O5 | metadata_target_B | `ram:0xe20100` | 3 | yes | yes |
| F4/O5 | metadata_target_C | `ram:0xe20200` | 3 | yes | yes |
| F6/O5 | metadata_target_A | `ram:0xe20000` | 3 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O1 | F1/O5 | `ram:0xe01100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:897365d3b986...` | absolute relocation |
| F1/O3 | F1/O5 | `ram:0xe04010` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:4a07007237bd...` | absolute relocation |
| F4/O1 | F4/O5 | `ram:0xe01200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:f8e9303a5250...` | absolute relocation |
| F4/O3 | F4/O5 | `ram:0xe06010` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:1e603f3c91b6...` | absolute relocation |
| F6/O1 | F6/O5 | `ram:0xe01000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:db0d1c975432...` | absolute relocation |
| F6/O3 | F6/O5 | `ram:0xe03018` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:9cfed9d37124...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O5"])
  STATIC_FLOW_0_11["metadata_dispatch_B/O1 / LOAD"]
  STATIC_FLOW_0_12["metadata_dispatch_B/O2 / INT_ADD"]
  STATIC_FLOW_0_11 -->|SSA dependency / must| STATIC_FLOW_0_12
  STATIC_FLOW_0_12["metadata_dispatch_B/O2 / INT_ADD"]
  STATIC_FLOW_0_13["metadata_dispatch_B/O3 / LOAD"]
  STATIC_FLOW_0_12 -->|SSA dependency / must| STATIC_FLOW_0_13
  STATIC_FLOW_0_13["metadata_dispatch_B/O3 / LOAD"]
  STATIC_FLOW_0_15["metadata_dispatch_B/O5 / CALLIND"]
  STATIC_FLOW_0_13 -->|indirect target / must| STATIC_FLOW_0_15
  STATIC_READ_0_0["ram:0xe01100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_11
  STATIC_READ_0_1["ram:0xe04010 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_13
  STATIC_TARGET_0_0(["ram:0xe20100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F4/O5"])
  STATIC_FLOW_1_38["metadata_dispatch_C/O1 / LOAD"]
  STATIC_FLOW_1_39["metadata_dispatch_C/O2 / INT_ADD"]
  STATIC_FLOW_1_38 -->|SSA dependency / must| STATIC_FLOW_1_39
  STATIC_FLOW_1_39["metadata_dispatch_C/O2 / INT_ADD"]
  STATIC_FLOW_1_40["metadata_dispatch_C/O3 / LOAD"]
  STATIC_FLOW_1_39 -->|SSA dependency / must| STATIC_FLOW_1_40
  STATIC_FLOW_1_40["metadata_dispatch_C/O3 / LOAD"]
  STATIC_FLOW_1_42["metadata_dispatch_C/O5 / CALLIND"]
  STATIC_FLOW_1_40 -->|indirect target / must| STATIC_FLOW_1_42
  STATIC_READ_1_0["ram:0xe01200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_38
  STATIC_READ_1_1["ram:0xe06010 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_40
  STATIC_TARGET_1_0(["ram:0xe20200"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
  STATIC_CALL_2(["CALLIND F6/O5"])
  STATIC_FLOW_2_63["metadata_dispatch_A/O1 / LOAD"]
  STATIC_FLOW_2_64["metadata_dispatch_A/O2 / INT_ADD"]
  STATIC_FLOW_2_63 -->|SSA dependency / must| STATIC_FLOW_2_64
  STATIC_FLOW_2_64["metadata_dispatch_A/O2 / INT_ADD"]
  STATIC_FLOW_2_65["metadata_dispatch_A/O3 / LOAD"]
  STATIC_FLOW_2_64 -->|SSA dependency / must| STATIC_FLOW_2_65
  STATIC_FLOW_2_65["metadata_dispatch_A/O3 / LOAD"]
  STATIC_FLOW_2_67["metadata_dispatch_A/O5 / CALLIND"]
  STATIC_FLOW_2_65 -->|indirect target / must| STATIC_FLOW_2_67
  STATIC_READ_2_0["ram:0xe01000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_2_0 -->|image bytes consumed by LOAD| STATIC_FLOW_2_63
  STATIC_READ_2_1["ram:0xe03018 / 8 byte(s) / absolute relocation"]
  STATIC_READ_2_1 -->|image bytes consumed by LOAD| STATIC_FLOW_2_65
  STATIC_TARGET_2_0(["ram:0xe20000"])
  STATIC_TARGET_2_0 --> STATIC_CALL_2
  STATIC_UNKNOWN_2(["residual unknown target"])
  STATIC_CALL_2 -.-> STATIC_UNKNOWN_2
```

## Virtual-table metadata evidence

The analyzer probes the pointer-sized slot immediately before an inferred address point. A supported record is reported only after its mapped bytes, relocations, schema fields, and bounded encoded name pass validation. A mapped unrecognized slot remains unresolved; no row means the preceding slot was unmapped, so RTTI presence or absence remains unknown. These facts do not prove source class identity, inheritance, or an exhaustive call-target set.

| CALLIND occurrence(s) | Address point | table[-1] slot | Metadata record | ABI schema | Resolution | Encoded type name | Object offset | MSVC hierarchy attributes | Base count | Unresolved reason |
|---|---|---|---|---|---|---|---:|---:|---:|---|
F1/O5 | `ram:0xe04008` | `ram:0xe04000` | `ram:0xe05000` | MSVC x64 Complete Object Locator | schema validated | `.?AVMachineOnly@@` | 0 | 0x40 | 1 | - |
F4/O5 | `ram:0xe06008` | `ram:0xe06000` | unresolved | unrecognized | unresolved; RTTI remains unknown | - (not inferred) | - | - | - | metadata_slot_did_not_match_a_supported_schema |
F6/O5 | `ram:0xe03010` | `ram:0xe03008` | `ram:0xe03400` | Itanium type_info | schema validated | `8GameHero` | 0 | - | - | - |

### Metadata byte and relocation provenance

Each digest identifies a bounded read and its permissions/relocations; raw bytes are not retained in the semantic model.

| Fact | Read address | Width | Mapped | Permissions | Relocation | Resolution | Content digest |
|---|---|---:|---:|---|---|---|---|
| metadata 0 | `ram:0xe04000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | resolved absolute relocation | `sha256:33add05c087c...` |
| metadata 0 | `ram:0xe05000` | 24 bytes | 24 / 24 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:3881f0004cd7...` |
| metadata 0 | `ram:0xe05100` | 16 bytes | 16 / 16 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:fdd095f15a56...` |
| metadata 0 | `ram:0xe05200` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:bfe54c39a675...` |
| metadata 0 | `ram:0xe05300` | 28 bytes | 28 / 28 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:032295f0b5e1...` |
| metadata 0 | `ram:0xe05400` | 16 bytes | 16 / 16 bytes | read-only, non-executable | absolute | unresolved | `sha256:bf4f13992722...` |
| metadata 0 | `ram:0xe05400` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | resolved absolute relocation | `sha256:234bc8ce47d8...` |
| metadata 0 | `ram:0xe05500` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:aafac9472a0e...` |
| metadata 0 | `ram:0xe05410` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:a4202d95796d...` |
| metadata 0 | `ram:0xe05411` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:dfecd18c8614...` |
| metadata 0 | `ram:0xe05412` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:e3261d924591...` |
| metadata 0 | `ram:0xe05413` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:d78d8dd4fd44...` |
| metadata 0 | `ram:0xe05414` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:dc6c6d5e16c9...` |
| metadata 0 | `ram:0xe05415` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:ef6e76ad1f1d...` |
| metadata 0 | `ram:0xe05416` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:5cae01fc1804...` |
| metadata 0 | `ram:0xe05417` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:21afcdee4bd2...` |
| metadata 0 | `ram:0xe05418` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:1a8c9b84668f...` |
| metadata 0 | `ram:0xe05419` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:bef653273905...` |
| metadata 0 | `ram:0xe0541a` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:10e67f33bbb8...` |
| metadata 0 | `ram:0xe0541b` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:3e396f4e64c0...` |
| metadata 0 | `ram:0xe0541c` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:7af7bf7f19bd...` |
| metadata 0 | `ram:0xe0541d` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:439e455da077...` |
| metadata 0 | `ram:0xe0541e` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:104ef31747c7...` |
| metadata 0 | `ram:0xe0541f` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:89ba8b319cb9...` |
| metadata 0 | `ram:0xe05420` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:c291ec5273a7...` |
| metadata 0 | `ram:0xe05421` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:aa8afbfbc7e3...` |
| metadata 1 | `ram:0xe06000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:e0d53877b3ab...` |
| metadata 2 | `ram:0xe03008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | resolved absolute relocation | `sha256:cc5bb18de7a4...` |
| metadata 2 | `ram:0xe03000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:e6c73a0acb51...` |
| metadata 2 | `ram:0xe03400` | 16 bytes | 16 / 16 bytes | read-only, non-executable | none | unresolved | `sha256:93efeef019f9...` |
| metadata 2 | `ram:0xe03400` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | resolved absolute relocation | `sha256:fa0d709e5c9c...` |
| metadata 2 | `ram:0xe03408` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | resolved absolute relocation | `sha256:da892aec7d44...` |
| metadata 2 | `ram:0xe03500` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:47cfb4f3a706...` |
| metadata 2 | `ram:0xe03600` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:16f0733404c9...` |
| metadata 2 | `ram:0xe03601` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:0aa6c52bce0b...` |
| metadata 2 | `ram:0xe03602` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:6d44a5ab5e16...` |
| metadata 2 | `ram:0xe03603` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:c50b6b0a3459...` |
| metadata 2 | `ram:0xe03604` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:402683d6cada...` |
| metadata 2 | `ram:0xe03605` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:37dbe9467226...` |
| metadata 2 | `ram:0xe03606` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:1670a56642d4...` |
| metadata 2 | `ram:0xe03607` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:05272b8efff1...` |
| metadata 2 | `ram:0xe03608` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:45f41b813b24...` |
| metadata 2 | `ram:0xe03609` | 1 bytes | 1 / 1 bytes | read-only, non-executable | none | exact read-only bytes | `sha256:b6344a5e48bc...` |

### Address-point metadata routes

```mermaid
flowchart LR
  META_CALL_0(["CALLIND evidence F1/O5 metadata_dispatch_B"])
  META_POINT_0(["address point ram:0xe04008"])
  META_SLOT_0["table[-1] ram:0xe04000"]
  META_CALL_0 -->|indirect target uses table entry| META_POINT_0
  META_POINT_0 -->|preceding metadata slot| META_SLOT_0
  META_RECORD_0["MSVC x64 Complete Object Locator at ram:0xe05000"]
  META_SLOT_0 -->|exact relocation| META_RECORD_0
  META_NAME_0(["encoded class name: ._AVMachineOnly__"])
  META_RECORD_0 -->|validated name pointer| META_NAME_0
  META_CALL_1(["CALLIND evidence F4/O5 metadata_dispatch_C"])
  META_POINT_1(["address point ram:0xe06008"])
  META_SLOT_1["table[-1] ram:0xe06000"]
  META_CALL_1 -->|indirect target uses table entry| META_POINT_1
  META_POINT_1 -->|preceding metadata slot| META_SLOT_1
  META_UNKNOWN_1(["RTTI remains unknown"])
  META_SLOT_1 -.->|no supported schema| META_UNKNOWN_1
  META_CALL_2(["CALLIND evidence F6/O5 metadata_dispatch_A"])
  META_POINT_2(["address point ram:0xe03010"])
  META_SLOT_2["table[-1] ram:0xe03008"]
  META_CALL_2 -->|indirect target uses table entry| META_POINT_2
  META_POINT_2 -->|preceding metadata slot| META_SLOT_2
  META_RECORD_2["Itanium type_info at ram:0xe03400"]
  META_SLOT_2 -->|exact relocation| META_RECORD_2
  META_NAME_2(["encoded class name: 8GameHero"])
  META_RECORD_2 -->|validated name pointer| META_NAME_2
```

## Function metadata_dispatch_A

Entry: `ram:0xe10000`; graph revision: 1; operations: 6; values: 8.

### Independent source-model oracle

```c
void metadata_dispatch_A(void *object) { call_update(object); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe10000 | 0 | LOAD | unique:0xe10100:8 | const:0x1:8, const:0xe01000:8 |
| ram:0xe10001 | 0 | INT_ADD | unique:0xe10108:8 | unique:0xe10100:8, const:0x8:8 |
| ram:0xe10002 | 0 | LOAD | unique:0xe10110:8 | const:0x1:8, unique:0xe10108:8 |
| ram:0xe10003 | 0 | COPY | register:0x8:8 | const:0xe01000:8 |
| ram:0xe10004 | 0 | CALLIND | - | unique:0xe10110:8 |
| ram:0xe10005 | 0 | RETURN | - | const:0x0:8 |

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

## Function metadata_dispatch_B

Entry: `ram:0xe10100`; graph revision: 2; operations: 6; values: 8.

### Independent source-model oracle

```c
void metadata_dispatch_B(void *object) { call_update(object); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe10100 | 0 | LOAD | unique:0xe10200:8 | const:0x1:8, const:0xe01100:8 |
| ram:0xe10101 | 0 | INT_ADD | unique:0xe10208:8 | unique:0xe10200:8, const:0x8:8 |
| ram:0xe10102 | 0 | LOAD | unique:0xe10210:8 | const:0x1:8, unique:0xe10208:8 |
| ram:0xe10103 | 0 | COPY | register:0x8:8 | const:0xe01100:8 |
| ram:0xe10104 | 0 | CALLIND | - | unique:0xe10210:8 |
| ram:0xe10105 | 0 | RETURN | - | const:0x0:8 |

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

## Function metadata_dispatch_C

Entry: `ram:0xe10200`; graph revision: 3; operations: 6; values: 8.

### Independent source-model oracle

```c
void metadata_dispatch_C(void *object) { call_update(object); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe10200 | 0 | LOAD | unique:0xe10300:8 | const:0x1:8, const:0xe01200:8 |
| ram:0xe10201 | 0 | INT_ADD | unique:0xe10308:8 | unique:0xe10300:8, const:0x8:8 |
| ram:0xe10202 | 0 | LOAD | unique:0xe10310:8 | const:0x1:8, unique:0xe10308:8 |
| ram:0xe10203 | 0 | COPY | register:0x8:8 | const:0xe01200:8 |
| ram:0xe10204 | 0 | CALLIND | - | unique:0xe10310:8 |
| ram:0xe10205 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |
| 2 | 3 | 8 bytes | read | 8 | no |

## Function metadata_target_A

Entry: `ram:0xe20000`; graph revision: 4; operations: 4; values: 7.

### Independent source-model oracle

```c
uint64_t metadata_target_A(void *self) { return read64(self + 0x20); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20000 | 0 | INT_ADD | unique:0xe20100:8 | register:0x8:8, const:0x20:8 |
| ram:0xe20001 | 0 | LOAD | unique:0xe20108:8 | const:0x1:8, unique:0xe20100:8 |
| ram:0xe20002 | 0 | COPY | register:0x0:8 | unique:0xe20108:8 |
| ram:0xe20003 | 0 | RETURN | - | const:0x0:8 |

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

## Function metadata_target_B

Entry: `ram:0xe20100`; graph revision: 5; operations: 4; values: 7.

### Independent source-model oracle

```c
uint64_t metadata_target_B(void *self) { return read64(self + 0x20); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20100 | 0 | INT_ADD | unique:0xe20200:8 | register:0x8:8, const:0x20:8 |
| ram:0xe20101 | 0 | LOAD | unique:0xe20208:8 | const:0x1:8, unique:0xe20200:8 |
| ram:0xe20102 | 0 | COPY | register:0x0:8 | unique:0xe20208:8 |
| ram:0xe20103 | 0 | RETURN | - | const:0x0:8 |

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

## Function metadata_target_C

Entry: `ram:0xe20200`; graph revision: 6; operations: 4; values: 7.

### Independent source-model oracle

```c
uint64_t metadata_target_C(void *self) { return read64(self + 0x20); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20200 | 0 | INT_ADD | unique:0xe20300:8 | register:0x8:8, const:0x20:8 |
| ram:0xe20201 | 0 | LOAD | unique:0xe20308:8 | const:0x1:8, unique:0xe20300:8 |
| ram:0xe20202 | 0 | COPY | register:0x0:8 | unique:0xe20308:8 |
| ram:0xe20203 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F5([function entry])
  B_F5_1["block 1"]
  ENTRY_F5 -->|entry e1| B_F5_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 32 | no |

## Function metadata_slot_zero

Entry: `ram:0xe20300`; graph revision: 7; operations: 1; values: 1.

### Independent source-model oracle

```c
void metadata_slot_zero(void) { return; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe20300 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F6([function entry])
  B_F6_1["block 1"]
  ENTRY_F6 -->|entry e1| B_F6_1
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
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O20 (F1/V4), O22 (F1/V6) |
| 2 | O32 (F3/V2), O33 (F3/V3) |
| 3 | O47 (F4/V4), O49 (F4/V6) |
| 4 | O57 (F5/V2), O58 (F5/V3) |
| 5 | O72 (F6/V4), O74 (F6/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O20, O22 | `copy.same-width.bits.v1` |
| 2 | O32, O33 | `copy.same-width.bits.v1` |
| 3 | O47, O49 | `copy.same-width.bits.v1` |
| 4 | O57, O58 | `copy.same-width.bits.v1` |
| 5 | O72, O74 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O4 / delta 0 |
| G2 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C3: true)<br/>data pointer (unspecified width, must, C3: true) | `true` | must | machine observation |
| G4 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6 / original machine field #6 / source guard context C4 `true` via call O5 / actual O4 / delta 0 |
| G5 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G6 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G7 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G7 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3 / original machine field #3 / source guard context C2 `true` via call O5 / actual O4 / delta 0 |
| G8 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G3, G6 | 1 | yes | +0x20/8B / R | F0, F3, F6 |
| S1 | G1, G4, G7 | 2 | yes | +0x0/8B / R / data pointer<br>+0x20/8B / R | F1, F4, F7, F9, F10, F11 |
| S2 | G2, G5, G8 | 1 | yes | +0x8/8B / R / code pointer | F2, F5, F8 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0xe01100 | - | must |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | absolute addressed storage | ram:0xe01200 | - | must |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | absolute addressed storage | ram:0xe01000 | - | must |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (metadata_target_B / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (metadata_target_B / op2)` |
| `O7 (metadata_target_B / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (metadata_target_B / op2)` |
| `O4 (metadata_target_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (metadata_target_B / op2)` |
| `O4 (metadata_target_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (metadata_target_B / op2)` |
| `O17 (metadata_dispatch_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (metadata_dispatch_B / op3)` |
| `O17 (metadata_dispatch_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (metadata_dispatch_B / op3)` |
| `O18 (metadata_dispatch_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (metadata_dispatch_B / op3)` |
| `O18 (metadata_dispatch_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (metadata_dispatch_B / op3)` |
| `O34 (metadata_target_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O28 (metadata_target_A / op2)` |
| `O34 (metadata_target_A / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O28 (metadata_target_A / op2)` |
| `O31 (metadata_target_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O28 (metadata_target_A / op2)` |
| `O31 (metadata_target_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O28 (metadata_target_A / op2)` |
| `O44 (metadata_dispatch_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O40 (metadata_dispatch_C / op3)` |
| `O44 (metadata_dispatch_C / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O40 (metadata_dispatch_C / op3)` |
| `O45 (metadata_dispatch_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O40 (metadata_dispatch_C / op3)` |
| `O45 (metadata_dispatch_C / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O40 (metadata_dispatch_C / op3)` |
| `O59 (metadata_target_C / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O53 (metadata_target_C / op2)` |
| `O59 (metadata_target_C / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O53 (metadata_target_C / op2)` |
| `O56 (metadata_target_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O53 (metadata_target_C / op2)` |
| `O56 (metadata_target_C / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O53 (metadata_target_C / op2)` |
| `O69 (metadata_dispatch_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O65 (metadata_dispatch_A / op3)` |
| `O69 (metadata_dispatch_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `true` | `O65 (metadata_dispatch_A / op3)` |
| `O70 (metadata_dispatch_A / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O65 (metadata_dispatch_A / op3)` |
| `O70 (metadata_dispatch_A / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `true` | `O65 (metadata_dispatch_A / op3)` |
| `O4 (metadata_target_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (metadata_target_B / op2)` |
| `O18 (metadata_dispatch_B / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (metadata_dispatch_B / op3)` |
| `O19 (metadata_dispatch_B / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O15 (metadata_dispatch_B / op5)` |
| `O31 (metadata_target_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O28 (metadata_target_A / op2)` |
| `O45 (metadata_dispatch_C / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O40 (metadata_dispatch_C / op3)` |
| `O46 (metadata_dispatch_C / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O42 (metadata_dispatch_C / op5)` |
| `O56 (metadata_target_C / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O53 (metadata_target_C / op2)` |
| `O70 (metadata_dispatch_A / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `true` | `O65 (metadata_dispatch_A / op3)` |
| `O71 (metadata_dispatch_A / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O67 (metadata_dispatch_A / op5)` |
| `O20 (metadata_dispatch_B / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v2-1ac3b660f4bfa366f0d92a8be37f0a76f7d45b3fc8fc9b0c6a144d7c64c353da,op=5) && (true)` | `O15 (metadata_dispatch_B / op5)` |
| `O72 (metadata_dispatch_A / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v2-fdc8d111155558b6f4e287494b0a68bb85c64a3badd8d33042b79dc3214d1827,op=5) && (true)` | `O67 (metadata_dispatch_A / op5)` |
| `O47 (metadata_dispatch_C / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v2-f2bed94a910fec652d5de0e39340f672654ef22c5dc942881da1e5e084448c81,op=5) && (true)` | `O42 (metadata_dispatch_C / op5)` |
| `O7 (metadata_target_B / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (metadata_target_B / op2)` |
| `O17 (metadata_dispatch_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (metadata_dispatch_B / op3)` |
| `O34 (metadata_target_A / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O28 (metadata_target_A / op2)` |
| `O44 (metadata_dispatch_C / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O40 (metadata_dispatch_C / op3)` |
| `O59 (metadata_target_C / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O53 (metadata_target_C / op2)` |
| `O69 (metadata_dispatch_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `true` | `O65 (metadata_dispatch_A / op3)` |
| `O22 (metadata_dispatch_B / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v2-1ac3b660f4bfa366f0d92a8be37f0a76f7d45b3fc8fc9b0c6a144d7c64c353da,op=5) && (true)` | `O14 (metadata_dispatch_B / op4)` |
| `O74 (metadata_dispatch_A / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v2-fdc8d111155558b6f4e287494b0a68bb85c64a3badd8d33042b79dc3214d1827,op=5) && (true)` | `O66 (metadata_dispatch_A / op4)` |
| `O49 (metadata_dispatch_C / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v2-f2bed94a910fec652d5de0e39340f672654ef22c5dc942881da1e5e084448c81,op=5) && (true)` | `O41 (metadata_dispatch_C / op4)` |
| `O20 (metadata_dispatch_B / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v2-1ac3b660f4bfa366f0d92a8be37f0a76f7d45b3fc8fc9b0c6a144d7c64c353da,op=5) && (true)` | `O15 (metadata_dispatch_B / op5)` |
| `O72 (metadata_dispatch_A / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v2-fdc8d111155558b6f4e287494b0a68bb85c64a3badd8d33042b79dc3214d1827,op=5) && (true)` | `O67 (metadata_dispatch_A / op5)` |
| `O47 (metadata_dispatch_C / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v2-f2bed94a910fec652d5de0e39340f672654ef22c5dc942881da1e5e084448c81,op=5) && (true)` | `O42 (metadata_dispatch_C / op5)` |
| `O22 (metadata_dispatch_B / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v2-1ac3b660f4bfa366f0d92a8be37f0a76f7d45b3fc8fc9b0c6a144d7c64c353da,op=5) && (true)` | `O14 (metadata_dispatch_B / op4)` |
| `O74 (metadata_dispatch_A / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v2-fdc8d111155558b6f4e287494b0a68bb85c64a3badd8d33042b79dc3214d1827,op=5) && (true)` | `O66 (metadata_dispatch_A / op4)` |
| `O49 (metadata_dispatch_C / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v2-f2bed94a910fec652d5de0e39340f672654ef22c5dc942881da1e5e084448c81,op=5) && (true)` | `O41 (metadata_dispatch_C / op4)` |
| `O17 (metadata_dispatch_B / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O11 (metadata_dispatch_B / op1)` |
| `O17 (metadata_dispatch_B / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O11 (metadata_dispatch_B / op1)` |
| `O44 (metadata_dispatch_C / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C3 / `true` | `O38 (metadata_dispatch_C / op1)` |
| `O44 (metadata_dispatch_C / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C3 / `true` | `O38 (metadata_dispatch_C / op1)` |
| `O69 (metadata_dispatch_A / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C5 / `true` | `O63 (metadata_dispatch_A / op1)` |
| `O69 (metadata_dispatch_A / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C5 / `true` | `O63 (metadata_dispatch_A / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / metadata_target_B / G0 +0x20 / 8 bytes / operation metadata_target_B O2 / constant address / original guard C0 `true` | field #9 / metadata_dispatch_B / G1 +0x20 / 8 bytes (delta +0x0, may; constant address; context C15: true) | metadata_dispatch_B O4 -> metadata_target_B O4 | C6 / metadata_dispatch_B / `callsite(psm-function-sha256-v2-1ac3b660f4bfa366f0d92a8be37f0a76f7d45b3fc8fc9b0c6a144d7c64c353da,op=5) && (true)` |
| field #3 / local observation / metadata_target_A / G3 +0x20 / 8 bytes / operation metadata_target_A O2 / constant address / original guard C2 `true` | field #10 / metadata_dispatch_A / G7 +0x20 / 8 bytes (delta +0x0, may; constant address; context C16: true) | metadata_dispatch_A O4 -> metadata_target_A O4 | C8 / metadata_dispatch_A / `callsite(psm-function-sha256-v2-fdc8d111155558b6f4e287494b0a68bb85c64a3badd8d33042b79dc3214d1827,op=5) && (true)` |
| field #6 / local observation / metadata_target_C / G6 +0x20 / 8 bytes / operation metadata_target_C O2 / constant address / original guard C4 `true` | field #11 / metadata_dispatch_C / G4 +0x20 / 8 bytes (delta +0x0, may; constant address; context C17: true) | metadata_dispatch_C O4 -> metadata_target_C O4 | C7 / metadata_dispatch_C / `callsite(psm-function-sha256-v2-f2bed94a910fec652d5de0e39340f672654ef22c5dc942881da1e5e084448c81,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C6 | 0 | yes | F1 | O7 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F4 | O59 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F6 | O34 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C15 | C0 | metadata_target_B / F0 | `true` |
| C15 | C6 | metadata_dispatch_B / F1 | `callsite(psm-function-sha256-v2-1ac3b660f4bfa366f0d92a8be37f0a76f7d45b3fc8fc9b0c6a144d7c64c353da,op=5) && (true)` |
| C16 | C2 | metadata_target_A / F3 | `true` |
| C16 | C8 | metadata_dispatch_A / F6 | `callsite(psm-function-sha256-v2-fdc8d111155558b6f4e287494b0a68bb85c64a3badd8d33042b79dc3214d1827,op=5) && (true)` |
| C17 | C4 | metadata_target_C / F5 | `true` |
| C17 | C7 | metadata_dispatch_C / F4 | `callsite(psm-function-sha256-v2-f2bed94a910fec652d5de0e39340f672654ef22c5dc942881da1e5e084448c81,op=5) && (true)` |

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
  O17["F1 / V1"]
  O18["F1 / V2"]
  O19["F1 / V3"]
  O20["F1 / V4"]
  O21["F1 / V5"]
  O22["F1 / V6"]
  O23["F1 / V7"]
  O31["F3 / V1"]
  O32["F3 / V2"]
  O33["F3 / V3"]
  O34["F3 / V4"]
  O35["F3 / V5"]
  O36["F3 / V6"]
  O44["F4 / V1"]
  O45["F4 / V2"]
  O46["F4 / V3"]
  O47["F4 / V4"]
  O48["F4 / V5"]
  O49["F4 / V6"]
  O50["F4 / V7"]
  O56["F5 / V1"]
  O57["F5 / V2"]
  O58["F5 / V3"]
  O59["F5 / V4"]
  O60["F5 / V5"]
  O61["F5 / V6"]
  O69["F6 / V1"]
  O70["F6 / V2"]
  O71["F6 / V3"]
  O72["F6 / V4"]
  O73["F6 / V5"]
  O74["F6 / V6"]
  O75["F6 / V7"]
  O7 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O18
  O34 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O31
  O44 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O40| O45
  O59 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O53| O56
  O69 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O65| O70
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O17
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O17
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O18
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O18
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O19
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O19
  O22 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O14| O20
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O31
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O31
  O36 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O32
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O32
  O32 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O29| O33
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O44
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O44
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O45
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O45
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O46
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O46
  O49 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O41| O47
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O52| O56
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O52| O56
  O61 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O53| O57
  O56 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O53| O57
  O57 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O54| O58
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O63| O69
  O74 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O63| O69
  O69 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O64| O70
  O75 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O64| O70
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O65| O71
  O70 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O65| O71
  O74 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O66| O72
  O20 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O15| O7
  O20 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O15| O7
  O47 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O42| O59
  O47 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O42| O59
  O72 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O67| O34
  O72 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O67| O34
  O22 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O14| O20
  O49 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O41| O47
  O74 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O66| O72
  O20 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O15| O7
  O47 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O42| O59
  O72 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O67| O34
  O7 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O18
  O34 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O31
  O44 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O40| O45
  O59 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O53| O56
  O69 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O65| O70
  O7 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O18
  O34 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O31
  O44 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O39| O45
  O59 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O52| O56
  O69 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O64| O70
  O7 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O18
  O34 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O31
  O44 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O39| O45
  O59 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O52| O56
  O69 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O64| O70
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 13 |
| address expression / delta +32 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 28 |
| address expression / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 3 | `true` | must | 40 |
| address expression / delta +32 bytes | address calculation | O59 | unspecified | O56 | unspecified | 4 | `true` | must | 53 |
| address expression / delta +8 bytes | address calculation | O69 | unspecified | O70 | unspecified | 5 | `true` | must | 65 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| computed dependency | address calculation | O21 | unspecified | O17 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O22 | unspecified | O17 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O17 | unspecified | O18 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O23 | unspecified | O18 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O21 | unspecified | O19 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O18 | unspecified | O19 | unspecified | - | `true` | may | 13 |
| exact bits | exact identity | O22 | [0,64) | O20 | [0,64) | - | `true` | must | 14 |
| computed dependency | address calculation | O34 | unspecified | O31 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O36 | unspecified | O32 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O31 | unspecified | O32 | unspecified | - | `true` | may | 28 |
| exact bits | exact identity | O32 | [0,64) | O33 | [0,64) | - | `true` | must | 29 |
| computed dependency | address calculation | O48 | unspecified | O44 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O49 | unspecified | O44 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O44 | unspecified | O45 | unspecified | - | `true` | may | 39 |
| computed dependency | address calculation | O50 | unspecified | O45 | unspecified | - | `true` | may | 39 |
| computed dependency | address calculation | O48 | unspecified | O46 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O45 | unspecified | O46 | unspecified | - | `true` | may | 40 |
| exact bits | exact identity | O49 | [0,64) | O47 | [0,64) | - | `true` | must | 41 |
| computed dependency | address calculation | O59 | unspecified | O56 | unspecified | - | `true` | may | 52 |
| computed dependency | address calculation | O60 | unspecified | O56 | unspecified | - | `true` | may | 52 |
| computed dependency | memory load | O61 | unspecified | O57 | unspecified | - | `true` | may | 53 |
| computed dependency | memory load | O56 | unspecified | O57 | unspecified | - | `true` | may | 53 |
| exact bits | exact identity | O57 | [0,64) | O58 | [0,64) | - | `true` | must | 54 |
| computed dependency | address calculation | O73 | unspecified | O69 | unspecified | - | `true` | may | 63 |
| computed dependency | address calculation | O74 | unspecified | O69 | unspecified | - | `true` | may | 63 |
| computed dependency | address calculation | O69 | unspecified | O70 | unspecified | - | `true` | may | 64 |
| computed dependency | address calculation | O75 | unspecified | O70 | unspecified | - | `true` | may | 64 |
| computed dependency | address calculation | O73 | unspecified | O71 | unspecified | - | `true` | may | 65 |
| computed dependency | address calculation | O70 | unspecified | O71 | unspecified | - | `true` | may | 65 |
| exact bits | exact identity | O74 | [0,64) | O72 | [0,64) | - | `true` | must | 66 |
| call argument | call argument transfer | O20 | [0,64) | O7 | [0,64) | 6 | `true` | may | 15 |
| exact bits | call argument transfer | O20 | [0,64) | O7 | [0,64) | 6 | `true` | may | 15 |
| call argument | call argument transfer | O47 | [0,64) | O59 | [0,64) | 7 | `true` | may | 42 |
| exact bits | call argument transfer | O47 | [0,64) | O59 | [0,64) | 7 | `true` | may | 42 |
| call argument | call argument transfer | O72 | [0,64) | O34 | [0,64) | 8 | `true` | may | 67 |
| exact bits | call argument transfer | O72 | [0,64) | O34 | [0,64) | 8 | `true` | may | 67 |
| same object | exact identity | O22 | [0,64) | O20 | [0,64) | - | `true` | must | 14 |
| same object | exact identity | O49 | [0,64) | O47 | [0,64) | - | `true` | must | 41 |
| same object | exact identity | O74 | [0,64) | O72 | [0,64) | - | `true` | must | 66 |
| same object | call argument transfer | O20 | [0,64) | O7 | [0,64) | 6 | `true` | may | 15 |
| same object | call argument transfer | O47 | [0,64) | O59 | [0,64) | 7 | `true` | may | 42 |
| same object | call argument transfer | O72 | [0,64) | O34 | [0,64) | 8 | `true` | may | 67 |
| subobject / delta +32 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 13 |
| subobject / delta +32 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 28 |
| subobject / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 3 | `true` | must | 40 |
| subobject / delta +32 bytes | address calculation | O59 | unspecified | O56 | unspecified | 4 | `true` | must | 53 |
| subobject / delta +8 bytes | address calculation | O69 | unspecified | O70 | unspecified | 5 | `true` | must | 65 |
| address expression / delta +32 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +32 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 27 |
| address expression / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 3 | `true` | must | 39 |
| address expression / delta +32 bytes | address calculation | O59 | unspecified | O56 | unspecified | 4 | `true` | must | 52 |
| address expression / delta +8 bytes | address calculation | O69 | unspecified | O70 | unspecified | 5 | `true` | must | 64 |
| subobject / delta +32 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +32 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 27 |
| subobject / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 3 | `true` | must | 39 |
| subobject / delta +32 bytes | address calculation | O59 | unspecified | O56 | unspecified | 4 | `true` | must | 52 |
| subobject / delta +8 bytes | address calculation | O69 | unspecified | O70 | unspecified | 5 | `true` | must | 64 |

## Independent machine oracle

### MUST

- The Itanium address point is exactly 0xE03010; its [-2] offset-to-top is zero and [-1] relocation resolves to a two-pointer type_info record with bounded mangled name 8GameHero.
- The MSVC address point is exactly 0xE04008; COL signature/self-RVA, CHD, base array, BCD and type descriptor relations validate the bounded name .?AVMachineOnly@@ and one base descriptor.
- Each CALLIND's selected method slot is address point +0x08, while the analyzer independently recovers table[-1] from the object's vptr relocation.
- The model and snapshot retain only address-qualified read digests, access properties and relocation facts.

### MAY

- Validated ABI metadata is optional evidence and does not by itself prove a complete source class layout or inheritance hierarchy.
- A mapped arbitrary table[-1] slot is represented as an unresolved candidate with no schema or name.

### MUST NOT

- The method-function pointer at address point +0x00 is reported as table[-1] metadata.
- The mapped decoy is reported as Itanium or MSVC RTTI, or used to infer an ABI name.
- One resolved immutable dispatch candidate proves the runtime target set is exhaustive.

## Unresolved frontiers

- **call_target_residual_unknown** at `metadata_dispatch_B/O5` / context C6: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `metadata_dispatch_C/O5` / context C7: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `metadata_dispatch_A/O5` / context C8: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `metadata_dispatch_B/O1` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `metadata_dispatch_B/O3` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `metadata_dispatch_C/O1` / G4 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `metadata_dispatch_C/O3` / G5 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `metadata_dispatch_A/O1` / G7 / context C5: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `metadata_dispatch_A/O3` / G8 / context C5: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
