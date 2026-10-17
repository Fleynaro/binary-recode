# VptrTransitionsFollowConstructionAndDestructionPhases

The same object address receives base and derived vptr stores, dispatches the derived and base destructor slots in order, crosses a two-function wrapper around an unresolved external deallocator, and is then reused with a Ped vptr. The report shows each call's current reaching STORE and the new lifetime's separate field view.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `ordered-vptr-lifetimes-v1` |
| Model identity | `psm-model-sha256-v15-bdbcbae7397d49da11f49fc0e1bd2609cf94ec8007692f67c3b98f615e57308c` |
| Rule set | `program-semantic-model.rules.v15` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 8 / 57 / 72 |
| Memory accesses / transparent queries | 20 / 10 |
| Current memory-state facts | 0 |
| Call input / return queries | 6 / 0 |
| Relations / fields / type uses / frontiers | 155 / 20 / 111 / 17 |
| Source instructions / exact encodings / observed bytes | 57 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `vehicle_virtual_destructor` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `vehicle_virtual_query` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `release_object_wrapper` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `ped_virtual_query` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `release_object_adapter` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `entity_virtual_destructor` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `stale_image_virtual_method` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `construct_destroy_reuse_image` | 0 / 33 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v2-ca87c3b96e93fe49...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-da48edae5a36e2ea...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-22681a27fb517ebc...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 128 B / 5 / 8 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x840000 (absolute fallback)` | 64 B | `gdf-machine-data-region-sha256-v1-f5a5fd42d16a2030...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-724e1ef9e32f1116...` | writable, non-executable | little-endian | absolute fallback |
| `ram:0x880000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x880100 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x880200 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x880300 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x840000 (absolute fallback)` | 8 B | absolute | `ram:0x880000 (absolute fallback)` | 0 |
| `ram:0x880008 (absolute fallback)` | 8 B | absolute | `ram:0xd51000 (absolute fallback)` | 0 |
| `ram:0x880100 (absolute fallback)` | 8 B | absolute | `ram:0xd51100 (absolute fallback)` | 0 |
| `ram:0x880108 (absolute fallback)` | 8 B | absolute | `ram:0xd51000 (absolute fallback)` | 0 |
| `ram:0x880200 (absolute fallback)` | 8 B | absolute | `ram:0xd51200 (absolute fallback)` | 0 |
| `ram:0x880208 (absolute fallback)` | 8 B | absolute | `ram:0xd51300 (absolute fallback)` | 0 |
| `ram:0x880300 (absolute fallback)` | 8 B | absolute | `ram:0xd51100 (absolute fallback)` | 0 |
| `ram:0x880308 (absolute fallback)` | 8 B | absolute | `ram:0xd51400 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `vehicle_virtual_destructor` at `ram:0xd51200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `vehicle_virtual_query` at `ram:0xd51300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `release_object_wrapper` at `ram:0xd51600` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `ped_virtual_query` at `ram:0xd51400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `release_object_adapter` at `ram:0xd51500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `entity_virtual_destructor` at `ram:0xd51100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `stale_image_virtual_method` at `ram:0xd51000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `construct_destroy_reuse_image` at `ram:0xd50000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| construct_destroy_reuse_image | `ram:0x840000` | 64 | `00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | writable, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880100` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880200` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| construct_destroy_reuse_image | `ram:0x880300` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| construct_destroy_reuse_image | `ram:0x840000` | 8 bytes | absolute | `ram:0x880000` | 0 |
| construct_destroy_reuse_image | `ram:0x880008` | 8 bytes | absolute | `ram:0xd51000` | 0 |
| construct_destroy_reuse_image | `ram:0x880100` | 8 bytes | absolute | `ram:0xd51100` | 0 |
| construct_destroy_reuse_image | `ram:0x880108` | 8 bytes | absolute | `ram:0xd51000` | 0 |
| construct_destroy_reuse_image | `ram:0x880200` | 8 bytes | absolute | `ram:0xd51200` | 0 |
| construct_destroy_reuse_image | `ram:0x880208` | 8 bytes | absolute | `ram:0xd51300` | 0 |
| construct_destroy_reuse_image | `ram:0x880300` | 8 bytes | absolute | `ram:0xd51100` | 0 |
| construct_destroy_reuse_image | `ram:0x880308` | 8 bytes | absolute | `ram:0xd51400` | 0 |

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F7/O8 | vehicle_virtual_query | `ram:0xd51300` | 4 | yes | yes |
| F7/O14 | vehicle_virtual_destructor | `ram:0xd51200` | 4 | yes | no |
| F7/O20 | entity_virtual_destructor | `ram:0xd51100` | 4 | yes | no |
| F7/O32 | ped_virtual_query | `ram:0xd51400` | 4 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F7/O6 | F7/O8 | `ram:0x880208` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:9860684f0c44...` | absolute relocation |
| F7/O12 | F7/O14 | `ram:0x880200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:917af1e8fcda...` | absolute relocation |
| F7/O18 | F7/O20 | `ram:0x880100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:b78f553c3d89...` | absolute relocation |
| F7/O30 | F7/O32 | `ram:0x880308` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:5544bad8dbad...` | absolute relocation |

```mermaid
flowchart LR
  STATIC_CALL_0(["CALLIND F7/O8"])
  STATIC_FLOW_0_66["construct_destroy_reuse_image/O2 / STORE"]
  STATIC_FLOW_0_68["construct_destroy_reuse_image/O4 / LOAD"]
  STATIC_FLOW_0_66 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_68
  STATIC_FLOW_0_68["construct_destroy_reuse_image/O4 / LOAD"]
  STATIC_FLOW_0_69["construct_destroy_reuse_image/O5 / INT_ADD"]
  STATIC_FLOW_0_68 -->|SSA dependency / must| STATIC_FLOW_0_69
  STATIC_FLOW_0_69["construct_destroy_reuse_image/O5 / INT_ADD"]
  STATIC_FLOW_0_70["construct_destroy_reuse_image/O6 / LOAD"]
  STATIC_FLOW_0_69 -->|SSA dependency / must| STATIC_FLOW_0_70
  STATIC_FLOW_0_70["construct_destroy_reuse_image/O6 / LOAD"]
  STATIC_FLOW_0_72["construct_destroy_reuse_image/O8 / CALLIND"]
  STATIC_FLOW_0_70 -->|indirect target / must| STATIC_FLOW_0_72
  STATIC_READ_0_0["ram:0x880208 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_70
  STATIC_TARGET_0_0(["ram:0xd51300"])
  STATIC_READ_0_0 --> STATIC_TARGET_0_0
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F7/O14"])
  STATIC_FLOW_1_73["construct_destroy_reuse_image/O9 / STORE"]
  STATIC_FLOW_1_74["construct_destroy_reuse_image/O10 / LOAD"]
  STATIC_FLOW_1_73 -.->|reaching STORE to LOAD / may| STATIC_FLOW_1_74
  STATIC_FLOW_1_74["construct_destroy_reuse_image/O10 / LOAD"]
  STATIC_FLOW_1_75["construct_destroy_reuse_image/O11 / INT_ADD"]
  STATIC_FLOW_1_74 -->|SSA dependency / must| STATIC_FLOW_1_75
  STATIC_FLOW_1_75["construct_destroy_reuse_image/O11 / INT_ADD"]
  STATIC_FLOW_1_76["construct_destroy_reuse_image/O12 / LOAD"]
  STATIC_FLOW_1_75 -->|SSA dependency / must| STATIC_FLOW_1_76
  STATIC_FLOW_1_76["construct_destroy_reuse_image/O12 / LOAD"]
  STATIC_FLOW_1_78["construct_destroy_reuse_image/O14 / CALLIND"]
  STATIC_FLOW_1_76 -.->|indirect target / may| STATIC_FLOW_1_78
  STATIC_READ_1_0["ram:0x880200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_76
  STATIC_TARGET_1_0(["ram:0xd51200"])
  STATIC_READ_1_0 --> STATIC_TARGET_1_0
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
  STATIC_CALL_2(["CALLIND F7/O20"])
  STATIC_FLOW_2_79["construct_destroy_reuse_image/O15 / STORE"]
  STATIC_FLOW_2_80["construct_destroy_reuse_image/O16 / LOAD"]
  STATIC_FLOW_2_79 -.->|reaching STORE to LOAD / may| STATIC_FLOW_2_80
  STATIC_FLOW_2_80["construct_destroy_reuse_image/O16 / LOAD"]
  STATIC_FLOW_2_81["construct_destroy_reuse_image/O17 / INT_ADD"]
  STATIC_FLOW_2_80 -->|SSA dependency / must| STATIC_FLOW_2_81
  STATIC_FLOW_2_81["construct_destroy_reuse_image/O17 / INT_ADD"]
  STATIC_FLOW_2_82["construct_destroy_reuse_image/O18 / LOAD"]
  STATIC_FLOW_2_81 -->|SSA dependency / must| STATIC_FLOW_2_82
  STATIC_FLOW_2_82["construct_destroy_reuse_image/O18 / LOAD"]
  STATIC_FLOW_2_84["construct_destroy_reuse_image/O20 / CALLIND"]
  STATIC_FLOW_2_82 -.->|indirect target / may| STATIC_FLOW_2_84
  STATIC_READ_2_0["ram:0x880100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_2_0 -->|image bytes consumed by LOAD| STATIC_FLOW_2_82
  STATIC_TARGET_2_0(["ram:0xd51100"])
  STATIC_READ_2_0 --> STATIC_TARGET_2_0
  STATIC_TARGET_2_0 --> STATIC_CALL_2
  STATIC_UNKNOWN_2(["residual unknown target"])
  STATIC_CALL_2 -.-> STATIC_UNKNOWN_2
  STATIC_CALL_3(["CALLIND F7/O32"])
  STATIC_FLOW_3_89["construct_destroy_reuse_image/O25 / STORE"]
  STATIC_FLOW_3_92["construct_destroy_reuse_image/O28 / LOAD"]
  STATIC_FLOW_3_89 -.->|reaching STORE to LOAD / may| STATIC_FLOW_3_92
  STATIC_FLOW_3_92["construct_destroy_reuse_image/O28 / LOAD"]
  STATIC_FLOW_3_93["construct_destroy_reuse_image/O29 / INT_ADD"]
  STATIC_FLOW_3_92 -->|SSA dependency / must| STATIC_FLOW_3_93
  STATIC_FLOW_3_93["construct_destroy_reuse_image/O29 / INT_ADD"]
  STATIC_FLOW_3_94["construct_destroy_reuse_image/O30 / LOAD"]
  STATIC_FLOW_3_93 -->|SSA dependency / must| STATIC_FLOW_3_94
  STATIC_FLOW_3_94["construct_destroy_reuse_image/O30 / LOAD"]
  STATIC_FLOW_3_96["construct_destroy_reuse_image/O32 / CALLIND"]
  STATIC_FLOW_3_94 -.->|indirect target / may| STATIC_FLOW_3_96
  STATIC_READ_3_0["ram:0x880308 / 8 byte(s) / absolute relocation"]
  STATIC_READ_3_0 -->|image bytes consumed by LOAD| STATIC_FLOW_3_94
  STATIC_TARGET_3_0(["ram:0xd51400"])
  STATIC_READ_3_0 --> STATIC_TARGET_3_0
  STATIC_TARGET_3_0 --> STATIC_CALL_3
  STATIC_UNKNOWN_3(["residual unknown target"])
  STATIC_CALL_3 -.-> STATIC_UNKNOWN_3
```

## Function construct_destroy_reuse_image

Entry: `ram:0xd50000`; graph revision: 1; operations: 33; values: 31.

### Independent source-model oracle

```c
struct EntityImage { void *vptr; unsigned long long id; unsigned int value; };
struct VehicleImage : EntityImage { unsigned int vehicle_value; };
struct PedImage : EntityImage { unsigned int ped_value; };
void release_object_adapter(void *p) { external_deallocate(p); }
void release_object_wrapper(void *p) { release_object_adapter(p); }
void construct_destroy_reuse(EntityImage *p) {
    p->vptr = VT_Entity;             // Base construction phase.
    p->vptr = VT_Vehicle;            // Derived construction completes.
    p->vptr[1](p);                   // Vehicle virtual query.
    p->vptr = VT_Vehicle;            // Derived destructor phase.
    p->vptr[0](p);                   // Possible virtual destructor slot.
    p->vptr = VT_Entity;             // Base destructor phase.
    p->vptr[0](p);
    release_object_wrapper(p);
    p->vptr = VT_Ped;                // The same address starts another lifetime.
    p->vptr[1](p);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd50000 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880100:8 |
| ram:0xd50001 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880200:8 |
| ram:0xd50002 | 0 | COPY | unique:0xd502f0:8 | const:0x840000:8 |
| ram:0xd50003 | 0 | LOAD | unique:0xd50100:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd50004 | 0 | INT_ADD | unique:0xd50108:8 | unique:0xd50100:8, const:0x8:8 |
| ram:0xd50005 | 0 | LOAD | unique:0xd50110:8 | const:0x1:8, unique:0xd50108:8 |
| ram:0xd50006 | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd50007 | 0 | CALLIND | - | unique:0xd50110:8 |
| ram:0xd50008 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880200:8 |
| ram:0xd50009 | 0 | LOAD | unique:0xd50120:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd5000a | 0 | INT_ADD | unique:0xd50128:8 | unique:0xd50120:8, const:0x0:8 |
| ram:0xd5000b | 0 | LOAD | unique:0xd50130:8 | const:0x1:8, unique:0xd50128:8 |
| ram:0xd5000c | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd5000d | 0 | CALLIND | - | unique:0xd50130:8 |
| ram:0xd5000e | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880100:8 |
| ram:0xd5000f | 0 | LOAD | unique:0xd50140:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd50010 | 0 | INT_ADD | unique:0xd50148:8 | unique:0xd50140:8, const:0x0:8 |
| ram:0xd50011 | 0 | LOAD | unique:0xd50150:8 | const:0x1:8, unique:0xd50148:8 |
| ram:0xd50012 | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd50013 | 0 | CALLIND | - | unique:0xd50150:8 |
| ram:0xd50014 | 0 | INT_ADD | unique:0xd50300:8 | unique:0xd502f0:8, const:0x20:8 |
| ram:0xd50015 | 0 | LOAD | unique:0xd50308:4 | const:0x1:8, unique:0xd50300:8 |
| ram:0xd50016 | 0 | COPY | register:0x8:8 | unique:0xd502f0:8 |
| ram:0xd50017 | 0 | CALL | - | const:0xd51600:8, const:0x840000:8 |
| ram:0xd50018 | 0 | STORE | - | const:0x1:8, const:0x840000:8, const:0x880300:8 |
| ram:0xd50019 | 0 | INT_ADD | unique:0xd50310:8 | unique:0xd502f0:8, const:0x20:8 |
| ram:0xd5001a | 0 | LOAD | unique:0xd50318:4 | const:0x1:8, unique:0xd50310:8 |
| ram:0xd5001b | 0 | LOAD | unique:0xd50160:8 | const:0x1:8, const:0x840000:8 |
| ram:0xd5001c | 0 | INT_ADD | unique:0xd50168:8 | unique:0xd50160:8, const:0x8:8 |
| ram:0xd5001d | 0 | LOAD | unique:0xd50170:8 | const:0x1:8, unique:0xd50168:8 |
| ram:0xd5001e | 0 | COPY | register:0x8:8 | const:0x840000:8 |
| ram:0xd5001f | 0 | CALLIND | - | unique:0xd50170:8 |
| ram:0xd50020 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  B_F0_6["block 6"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
  B_F0_3 -->|e4 / unconditional| B_F0_4
  B_F0_4 -->|e5 / unconditional| B_F0_5
  B_F0_5 -->|e6 / unconditional| B_F0_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |
| 4 | 3 | 4 | `true` | no |
| 5 | 4 | 5 | `true` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 1 | 8 bytes | write | 0 | no |
| 2 | 2 | 8 bytes | write | 0 | no |
| 3 | 4 | 8 bytes | read | 0 | no |
| 4 | 6 | 8 bytes | read | 8 | no |
| 5 | 9 | 8 bytes | write | 0 | yes |
| 6 | 10 | 8 bytes | read | 0 | yes |
| 7 | 12 | 8 bytes | read | 0 | yes |
| 8 | 15 | 8 bytes | write | 0 | yes |
| 9 | 16 | 8 bytes | read | 0 | yes |
| 10 | 18 | 8 bytes | read | 0 | yes |
| 11 | 22 | 4 bytes | read | 32 | yes |
| 12 | 25 | 8 bytes | write | 0 | yes |
| 13 | 27 | 4 bytes | read | 32 | yes |
| 14 | 28 | 8 bytes | read | 0 | yes |
| 15 | 30 | 8 bytes | read | 8 | yes |

## Function stale_image_virtual_method

Entry: `ram:0xd51000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned stale_image_virtual_method(EntityImage *p) { return p->value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51000 | 0 | INT_ADD | unique:0xd51100:8 | register:0x8:8, const:0x18:8 |
| ram:0xd51001 | 0 | LOAD | unique:0xd51108:4 | const:0x1:8, unique:0xd51100:8 |
| ram:0xd51002 | 0 | COPY | register:0x0:4 | unique:0xd51108:4 |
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
| 1 | 2 | 4 bytes | read | 24 | no |

## Function entity_virtual_destructor

Entry: `ram:0xd51100`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void entity_virtual_destructor(EntityImage *p) { (void)p->value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51100 | 0 | INT_ADD | unique:0xd51200:8 | register:0x8:8, const:0x10:8 |
| ram:0xd51101 | 0 | LOAD | unique:0xd51208:4 | const:0x1:8, unique:0xd51200:8 |
| ram:0xd51102 | 0 | COPY | register:0x0:4 | unique:0xd51208:4 |
| ram:0xd51103 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 16 | no |

## Function vehicle_virtual_destructor

Entry: `ram:0xd51200`; graph revision: 4; operations: 4; values: 7.

### Independent source-model oracle

```c
void vehicle_virtual_destructor(VehicleImage *p) { (void)p->vehicle_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51200 | 0 | INT_ADD | unique:0xd51300:8 | register:0x8:8, const:0x28:8 |
| ram:0xd51201 | 0 | LOAD | unique:0xd51308:4 | const:0x1:8, unique:0xd51300:8 |
| ram:0xd51202 | 0 | COPY | register:0x0:4 | unique:0xd51308:4 |
| ram:0xd51203 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 40 | no |

## Function vehicle_virtual_query

Entry: `ram:0xd51300`; graph revision: 5; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned vehicle_virtual_query(VehicleImage *p) { return p->vehicle_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51300 | 0 | INT_ADD | unique:0xd51400:8 | register:0x8:8, const:0x20:8 |
| ram:0xd51301 | 0 | LOAD | unique:0xd51408:4 | const:0x1:8, unique:0xd51400:8 |
| ram:0xd51302 | 0 | COPY | register:0x0:4 | unique:0xd51408:4 |
| ram:0xd51303 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function ped_virtual_query

Entry: `ram:0xd51400`; graph revision: 6; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned ped_virtual_query(PedImage *p) { return p->ped_value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51400 | 0 | INT_ADD | unique:0xd51500:8 | register:0x8:8, const:0x18:8 |
| ram:0xd51401 | 0 | LOAD | unique:0xd51508:4 | const:0x1:8, unique:0xd51500:8 |
| ram:0xd51402 | 0 | COPY | register:0x0:4 | unique:0xd51508:4 |
| ram:0xd51403 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 24 | no |

## Function release_object_adapter

Entry: `ram:0xd51500`; graph revision: 7; operations: 2; values: 3.

### Independent source-model oracle

```c
void release_object_adapter(void *p) { external_deallocate(p); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51500 | 0 | CALL | - | const:0xf00000:8, register:0x8:8 |
| ram:0xd51501 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F6([function entry])
  B_F6_1["block 1"]
  B_F6_2["block 2"]
  ENTRY_F6 -->|entry e1| B_F6_1
  B_F6_1 -->|e2 / unconditional| B_F6_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function release_object_wrapper

Entry: `ram:0xd51600`; graph revision: 8; operations: 2; values: 3.

### Independent source-model oracle

```c
void release_object_wrapper(void *p) { release_object_adapter(p); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd51600 | 0 | CALL | - | const:0xd51500:8, register:0x8:8 |
| ram:0xd51601 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F7([function entry])
  B_F7_1["block 1"]
  B_F7_2["block 2"]
  ENTRY_F7 -->|entry e1| B_F7_1
  B_F7_1 -->|e2 / unconditional| B_F7_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O16 (F1/V2), O17 (F1/V3) |
| 2 | O32 (F3/V2), O33 (F3/V3) |
| 3 | O48 (F5/V2), O49 (F5/V3) |
| 4 | O59 (F6/V2), O60 (F6/V3) |
| 5 | O98 (F7/V1), O102 (F7/V5), O106 (F7/V9), O110 (F7/V13), O113 (F7/V16), O119 (F7/V22), O121 (F7/V24) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O16, O17 | `copy.same-width.bits.v1` |
| 2 | O32, O33 | `copy.same-width.bits.v1` |
| 3 | O48, O49 | `copy.same-width.bits.v1` |
| 4 | O59, O60 | `copy.same-width.bits.v1` |
| 5 | O98, O102, O106, O110, O113, O119, O121 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Logical bits | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 40 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G5 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G6 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G7 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G7 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G8 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G9 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G9 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G10 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G11 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G12 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C5: true)<br/>data pointer (unspecified width, must, C5: true) | `true` | must | machine observation |
| G12 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G12 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G13 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x28/4B / R | F0 |
| S1 | G1, G11 | 1 | no | +0x20/4B / R | F1, F15 |
| S2 | G2, G4 | 1 | yes | +0x18/4B / R | F2, F4 |
| S3 | G3 | 1 | yes | +0x10/4B / R | F3 |
| S4 | G5, G7, G9 | 1 | no | +0x0/8B / RW / data pointer | F5, F6, F7, F9, F10, F12, F13 |
| S5 | G6, G13 | 1 | yes | +0x8/8B / R / code pointer | F8, F19 |
| S6 | G8, G10 | 1 | yes | +0x0/8B / R / code pointer | F11, F14 |
| S7 | G12 | 2 | no | +0x0/8B / RW / data pointer<br>+0x20/4B / R | F16, F17, F18 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | absolute addressed storage | ram:0x840000 | - | must |
| G6 | unknown origin | - | - | unknown |
| G7 | absolute addressed storage | ram:0x840000 | - | must |
| G8 | unknown origin | - | - | unknown |
| G9 | absolute addressed storage | ram:0x840000 | - | must |
| G10 | unknown origin | - | - | unknown |
| G11 | absolute addressed storage | ram:0x840000 | - | must |
| G12 | absolute addressed storage | ram:0x840000 | - | must |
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
| G24 | unknown origin | - | - | unknown |
| G25 | unknown origin | - | - | unknown |
| G26 | unknown origin | - | - | unknown |
| G27 | unknown origin | - | - | unknown |
| G28 | unknown origin | - | - | unknown |
| G29 | unknown origin | - | - | unknown |
| G30 | unknown origin | - | - | unknown |
| G31 | unknown origin | - | - | unknown |
| G32 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation use. Pointer rows constrain the address value; they do not claim a pointee type. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|
| `O7 (vehicle_virtual_destructor / V4)` | data pointer | 64 bits | must | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O4 (vehicle_virtual_destructor / V1)` | data pointer | 64 bits | must | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O18 (vehicle_virtual_query / V4)` | data pointer | 64 bits | must | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O15 (vehicle_virtual_query / V1)` | data pointer | 64 bits | must | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O34 (ped_virtual_query / V4)` | data pointer | 64 bits | must | C2 / `true` | `O28 (ped_virtual_query / op2)` |
| `O31 (ped_virtual_query / V1)` | data pointer | 64 bits | must | C2 / `true` | `O28 (ped_virtual_query / op2)` |
| `O50 (entity_virtual_destructor / V4)` | data pointer | 64 bits | must | C3 / `true` | `O44 (entity_virtual_destructor / op2)` |
| `O47 (entity_virtual_destructor / V1)` | data pointer | 64 bits | must | C3 / `true` | `O44 (entity_virtual_destructor / op2)` |
| `O61 (stale_image_virtual_method / V4)` | data pointer | 64 bits | must | C4 / `true` | `O55 (stale_image_virtual_method / op2)` |
| `O58 (stale_image_virtual_method / V1)` | data pointer | 64 bits | must | C4 / `true` | `O55 (stale_image_virtual_method / op2)` |
| `O99 (construct_destroy_reuse_image / V2)` | data pointer | 64 bits | must | C5 / `true` | `O70 (construct_destroy_reuse_image / op6)` |
| `O100 (construct_destroy_reuse_image / V3)` | data pointer | 64 bits | must | C5 / `true` | `O70 (construct_destroy_reuse_image / op6)` |
| `O103 (construct_destroy_reuse_image / V6)` | data pointer | 64 bits | must | C5 / `true` | `O76 (construct_destroy_reuse_image / op12)` |
| `O104 (construct_destroy_reuse_image / V7)` | data pointer | 64 bits | must | C5 / `true` | `O76 (construct_destroy_reuse_image / op12)` |
| `O107 (construct_destroy_reuse_image / V10)` | data pointer | 64 bits | must | C5 / `true` | `O82 (construct_destroy_reuse_image / op18)` |
| `O108 (construct_destroy_reuse_image / V11)` | data pointer | 64 bits | must | C5 / `true` | `O82 (construct_destroy_reuse_image / op18)` |
| `O111 (construct_destroy_reuse_image / V14)` | data pointer | 64 bits | must | C5 / `true` | `O86 (construct_destroy_reuse_image / op22)` |
| `O114 (construct_destroy_reuse_image / V17)` | data pointer | 64 bits | must | C5 / `true` | `O91 (construct_destroy_reuse_image / op27)` |
| `O116 (construct_destroy_reuse_image / V19)` | data pointer | 64 bits | must | C5 / `true` | `O94 (construct_destroy_reuse_image / op30)` |
| `O117 (construct_destroy_reuse_image / V20)` | data pointer | 64 bits | must | C5 / `true` | `O94 (construct_destroy_reuse_image / op30)` |
| `O24 (release_object_wrapper / V1)` | code pointer | unspecified | must | - | `O22 (release_object_wrapper / op1)` |
| `O40 (release_object_adapter / V1)` | code pointer | unspecified | must | - | `O38 (release_object_adapter / op1)` |
| `O101 (construct_destroy_reuse_image / V4)` | code pointer | unspecified | must | - | `O72 (construct_destroy_reuse_image / op8)` |
| `O105 (construct_destroy_reuse_image / V8)` | code pointer | unspecified | must | - | `O78 (construct_destroy_reuse_image / op14)` |
| `O109 (construct_destroy_reuse_image / V12)` | code pointer | unspecified | must | - | `O84 (construct_destroy_reuse_image / op20)` |
| `O127 (construct_destroy_reuse_image / V30)` | code pointer | unspecified | must | - | `O88 (construct_destroy_reuse_image / op24)` |
| `O118 (construct_destroy_reuse_image / V21)` | code pointer | unspecified | must | - | `O96 (construct_destroy_reuse_image / op32)` |
| `O106 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O78 (construct_destroy_reuse_image / op14)` |
| `O102 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O72 (construct_destroy_reuse_image / op8)` |
| `O119 (construct_destroy_reuse_image / V22)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O96 (construct_destroy_reuse_image / op32)` |
| `O110 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O84 (construct_destroy_reuse_image / op20)` |
| `O98 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | must | C5 / `true` | `O86 (construct_destroy_reuse_image / op22)` |
| `O121 (construct_destroy_reuse_image / V24)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O77 (construct_destroy_reuse_image / op13)` |
| `O7 (vehicle_virtual_destructor / V4)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O78 (construct_destroy_reuse_image / op14)` |
| `O121 (construct_destroy_reuse_image / V24)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O71 (construct_destroy_reuse_image / op7)` |
| `O18 (vehicle_virtual_query / V4)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O72 (construct_destroy_reuse_image / op8)` |
| `O121 (construct_destroy_reuse_image / V24)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O95 (construct_destroy_reuse_image / op31)` |
| `O34 (ped_virtual_query / V4)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O96 (construct_destroy_reuse_image / op32)` |
| `O121 (construct_destroy_reuse_image / V24)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O83 (construct_destroy_reuse_image / op19)` |
| `O50 (entity_virtual_destructor / V4)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O84 (construct_destroy_reuse_image / op20)` |
| `O121 (construct_destroy_reuse_image / V24)` | data pointer | 64 bits | must | C5 / `true` | `O67 (construct_destroy_reuse_image / op3)` |
| `O113 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | must | C5 / `true` | `O87 (construct_destroy_reuse_image / op23)` |
| `O98 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O67 (construct_destroy_reuse_image / op3)` |
| `O102 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O71 (construct_destroy_reuse_image / op7)` |
| `O110 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O83 (construct_destroy_reuse_image / op19)` |
| `O119 (construct_destroy_reuse_image / V22)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O95 (construct_destroy_reuse_image / op31)` |
| `O4 (vehicle_virtual_destructor / V1)` | data pointer | 64 bits | may | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O98 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O67 (construct_destroy_reuse_image / op3)` |
| `O106 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O77 (construct_destroy_reuse_image / op13)` |
| `O110 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O83 (construct_destroy_reuse_image / op19)` |
| `O119 (construct_destroy_reuse_image / V22)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O95 (construct_destroy_reuse_image / op31)` |
| `O15 (vehicle_virtual_query / V1)` | data pointer | 64 bits | may | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O98 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O67 (construct_destroy_reuse_image / op3)` |
| `O102 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O71 (construct_destroy_reuse_image / op7)` |
| `O106 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O77 (construct_destroy_reuse_image / op13)` |
| `O110 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O83 (construct_destroy_reuse_image / op19)` |
| `O31 (ped_virtual_query / V1)` | data pointer | 64 bits | may | C2 / `true` | `O28 (ped_virtual_query / op2)` |
| `O98 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O67 (construct_destroy_reuse_image / op3)` |
| `O102 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O71 (construct_destroy_reuse_image / op7)` |
| `O106 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O77 (construct_destroy_reuse_image / op13)` |
| `O119 (construct_destroy_reuse_image / V22)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O95 (construct_destroy_reuse_image / op31)` |
| `O47 (entity_virtual_destructor / V1)` | data pointer | 64 bits | may | C3 / `true` | `O44 (entity_virtual_destructor / op2)` |
| `O102 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | must | C5 / `true` | `O71 (construct_destroy_reuse_image / op7)` |
| `O106 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | must | C5 / `true` | `O77 (construct_destroy_reuse_image / op13)` |
| `O110 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | must | C5 / `true` | `O83 (construct_destroy_reuse_image / op19)` |
| `O119 (construct_destroy_reuse_image / V22)` | data pointer | 64 bits | must | C5 / `true` | `O95 (construct_destroy_reuse_image / op31)` |
| `O25 (release_object_wrapper / V2)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O88 (construct_destroy_reuse_image / op24)` |
| `O111 (construct_destroy_reuse_image / V14)` | data pointer | 64 bits | may | C5 / `true` | `O86 (construct_destroy_reuse_image / op22)` |
| `O114 (construct_destroy_reuse_image / V17)` | data pointer | 64 bits | may | C5 / `true` | `O91 (construct_destroy_reuse_image / op27)` |
| `O113 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O87 (construct_destroy_reuse_image / op23)` |
| `O7 (vehicle_virtual_destructor / V4)` | data pointer | 64 bits | may | C0 / `true` | `O1 (vehicle_virtual_destructor / op2)` |
| `O113 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O87 (construct_destroy_reuse_image / op23)` |
| `O18 (vehicle_virtual_query / V4)` | data pointer | 64 bits | may | C1 / `true` | `O12 (vehicle_virtual_query / op2)` |
| `O113 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O87 (construct_destroy_reuse_image / op23)` |
| `O34 (ped_virtual_query / V4)` | data pointer | 64 bits | may | C2 / `true` | `O28 (ped_virtual_query / op2)` |
| `O113 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O87 (construct_destroy_reuse_image / op23)` |
| `O50 (entity_virtual_destructor / V4)` | data pointer | 64 bits | may | C3 / `true` | `O44 (entity_virtual_destructor / op2)` |
| `O41 (release_object_adapter / V2)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-56fbf4dac2e343eac845355e72ca538170fcc31c927e70a738a8ae1050064efa,op=1) && (true)` | `O22 (release_object_wrapper / op1)` |
| `O113 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O88 (construct_destroy_reuse_image / op24)` |
| `O98 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C5 / `true` | `O86 (construct_destroy_reuse_image / op22)` |
| `O25 (release_object_wrapper / V2)` | data pointer | 64 bits | may | C6 / `callsite(psm-function-sha256-v1-56fbf4dac2e343eac845355e72ca538170fcc31c927e70a738a8ae1050064efa,op=1) && (true)` | `O22 (release_object_wrapper / op1)` |
| `O98 (construct_destroy_reuse_image / V1)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O87 (construct_destroy_reuse_image / op23)` |
| `O121 (construct_destroy_reuse_image / V24)` | data pointer | 64 bits | may | C5 / `true` | `O67 (construct_destroy_reuse_image / op3)` |
| `O113 (construct_destroy_reuse_image / V16)` | data pointer | 64 bits | may | C5 / `true` | `O87 (construct_destroy_reuse_image / op23)` |
| `O121 (construct_destroy_reuse_image / V24)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O67 (construct_destroy_reuse_image / op3)` |
| `O102 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | may | C5 / `true` | `O71 (construct_destroy_reuse_image / op7)` |
| `O106 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | may | C5 / `true` | `O77 (construct_destroy_reuse_image / op13)` |
| `O110 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | may | C5 / `true` | `O83 (construct_destroy_reuse_image / op19)` |
| `O119 (construct_destroy_reuse_image / V22)` | data pointer | 64 bits | may | C5 / `true` | `O95 (construct_destroy_reuse_image / op31)` |
| `O102 (construct_destroy_reuse_image / V5)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O71 (construct_destroy_reuse_image / op7)` |
| `O106 (construct_destroy_reuse_image / V9)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O77 (construct_destroy_reuse_image / op13)` |
| `O110 (construct_destroy_reuse_image / V13)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O83 (construct_destroy_reuse_image / op19)` |
| `O119 (construct_destroy_reuse_image / V22)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O95 (construct_destroy_reuse_image / op31)` |
| `O4 (vehicle_virtual_destructor / V1)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O0 (vehicle_virtual_destructor / op1)` |
| `O15 (vehicle_virtual_query / V1)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O11 (vehicle_virtual_query / op1)` |
| `O31 (ped_virtual_query / V1)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O27 (ped_virtual_query / op1)` |
| `O47 (entity_virtual_destructor / V1)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O43 (entity_virtual_destructor / op1)` |
| `O111 (construct_destroy_reuse_image / V14)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O85 (construct_destroy_reuse_image / op21)` |
| `O111 (construct_destroy_reuse_image / V14)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O85 (construct_destroy_reuse_image / op21)` |
| `O111 (construct_destroy_reuse_image / V14)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O85 (construct_destroy_reuse_image / op21)` |
| `O111 (construct_destroy_reuse_image / V14)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O85 (construct_destroy_reuse_image / op21)` |
| `O111 (construct_destroy_reuse_image / V14)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O85 (construct_destroy_reuse_image / op21)` |
| `O114 (construct_destroy_reuse_image / V17)` | data pointer | 64 bits | may | C7 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | `O90 (construct_destroy_reuse_image / op26)` |
| `O114 (construct_destroy_reuse_image / V17)` | data pointer | 64 bits | may | C8 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | `O90 (construct_destroy_reuse_image / op26)` |
| `O114 (construct_destroy_reuse_image / V17)` | data pointer | 64 bits | may | C9 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | `O90 (construct_destroy_reuse_image / op26)` |
| `O114 (construct_destroy_reuse_image / V17)` | data pointer | 64 bits | may | C10 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | `O90 (construct_destroy_reuse_image / op26)` |
| `O114 (construct_destroy_reuse_image / V17)` | data pointer | 64 bits | may | C11 / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | `O90 (construct_destroy_reuse_image / op26)` |
| `O99 (construct_destroy_reuse_image / V2)` | data pointer | unspecified | must | C5 / `true` | `O68 (construct_destroy_reuse_image / op4)` |
| `O103 (construct_destroy_reuse_image / V6)` | data pointer | unspecified | must | C5 / `true` | `O74 (construct_destroy_reuse_image / op10)` |
| `O107 (construct_destroy_reuse_image / V10)` | data pointer | unspecified | must | C5 / `true` | `O80 (construct_destroy_reuse_image / op16)` |
| `O116 (construct_destroy_reuse_image / V19)` | data pointer | unspecified | must | C5 / `true` | `O92 (construct_destroy_reuse_image / op28)` |

## Invocation-context field views

Each row keeps the callee's local observation and shows a caller-relative field row only when an exact, unguarded constant address adjustment can be composed through that callsite; certainty never exceeds the call binding. Guarded, computed, or ambiguous routes remain unprojected.

| Callee field observation | Caller field view | Call binding | Invocation context |
|---|---|---|---|
| vehicle_virtual_destructor O2 / G0 +0x28 / 4 bytes | — | construct_destroy_reuse_image O9 -> vehicle_virtual_destructor O4 | C8 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` |
| vehicle_virtual_query O2 / G1 +0x20 / 4 bytes | — | construct_destroy_reuse_image O5 -> vehicle_virtual_query O4 | C7 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` |
| ped_virtual_query O2 / G2 +0x18 / 4 bytes | — | construct_destroy_reuse_image O22 -> ped_virtual_query O4 | C11 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` |
| entity_virtual_destructor O2 / G3 +0x10 / 4 bytes | — | construct_destroy_reuse_image O13 -> entity_virtual_destructor O4 | C9 / construct_destroy_reuse_image / `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C6 | 0 | yes | F2 | O41 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F7 | O18 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F7 | O7 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F7 | O50 | - | - | No typed atoms | - | - | - | - |
| C10 | 0 | yes | F7 | O25 | - | - | No typed atoms | - | - | - | - |
| C11 | 0 | yes | F7 | O34 | - | - | No typed atoms | - | - | - | - |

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
  O19["F1 / V5"]
  O20["F1 / V6"]
  O25["F2 / V2"]
  O31["F3 / V1"]
  O32["F3 / V2"]
  O33["F3 / V3"]
  O34["F3 / V4"]
  O35["F3 / V5"]
  O36["F3 / V6"]
  O41["F4 / V2"]
  O47["F5 / V1"]
  O48["F5 / V2"]
  O49["F5 / V3"]
  O50["F5 / V4"]
  O51["F5 / V5"]
  O52["F5 / V6"]
  O58["F6 / V1"]
  O59["F6 / V2"]
  O60["F6 / V3"]
  O61["F6 / V4"]
  O62["F6 / V5"]
  O63["F6 / V6"]
  O98["F7 / V1"]
  O99["F7 / V2"]
  O100["F7 / V3"]
  O101["F7 / V4"]
  O102["F7 / V5"]
  O103["F7 / V6"]
  O104["F7 / V7"]
  O105["F7 / V8"]
  O106["F7 / V9"]
  O107["F7 / V10"]
  O108["F7 / V11"]
  O109["F7 / V12"]
  O110["F7 / V13"]
  O111["F7 / V14"]
  O112["F7 / V15"]
  O113["F7 / V16"]
  O114["F7 / V17"]
  O115["F7 / V18"]
  O116["F7 / V19"]
  O117["F7 / V20"]
  O118["F7 / V21"]
  O119["F7 / V22"]
  O120["F7 / V23"]
  O121["F7 / V24"]
  O124["F7 / V27"]
  O125["F7 / V28"]
  O126["F7 / V29"]
  O7 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O34 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O31
  O50 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O44| O47
  O61 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O55| O58
  O99 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O70| O100
  O103 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O76| O104
  O107 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O82| O108
  O98 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O86| O111
  O98 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O91| O114
  O116 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O94| O117
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O2| O6
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O16 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O13| O17
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O31
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O31
  O36 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O32
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O32
  O32 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O29| O33
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O47
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O47
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O44| O48
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O44| O48
  O48 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O45| O49
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O58
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O58
  O63 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O59
  O58 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O59
  O59 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O56| O60
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O67| O98
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O68| O99
  O121 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O68| O99
  O99 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O100
  O124 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O100
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O70| O101
  O100 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O70| O101
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O71| O102
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O103
  O121 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O103
  O103 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O75| O104
  O125 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O75| O104
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O105
  O104 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O105
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O77| O106
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O80| O107
  O121 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O80| O107
  O107 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O81| O108
  O125 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O81| O108
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O82| O109
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O82| O109
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O83| O110
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O85| O111
  O126 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O85| O111
  O120 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O86| O112
  O111 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O86| O112
  O98 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O87| O113
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O90| O114
  O126 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O90| O114
  O120 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O91| O115
  O114 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O91| O115
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O92| O116
  O121 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O92| O116
  O116 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O93| O117
  O124 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O93| O117
  O120 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O94| O118
  O117 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O94| O118
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O95| O119
  O25 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O22| O41
  O25 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O22| O41
  O102 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O72| O18
  O102 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O72| O18
  O106 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O78| O7
  O106 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O78| O7
  O110 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9 / boundary O84| O50
  O110 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9 / boundary O84| O50
  O113 -.->|call argument / call argument transfer / 0..64 to 0..64 / c10 / boundary O88| O25
  O113 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c10 / boundary O88| O25
  O119 -.->|call argument / call argument transfer / 0..64 to 0..64 / c11 / boundary O96| O34
  O119 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c11 / boundary O96| O34
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O67| O98
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O71| O102
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O77| O106
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O83| O110
  O98 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O87| O113
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O95| O119
  O25 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O22| O41
  O102 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O72| O18
  O106 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O78| O7
  O110 -.->|same object / call argument transfer / 0..64 to 0..64 / c9 / boundary O84| O50
  O113 -.->|same object / call argument transfer / 0..64 to 0..64 / c10 / boundary O88| O25
  O119 -.->|same object / call argument transfer / 0..64 to 0..64 / c11 / boundary O96| O34
  O7 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O34 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O31
  O50 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O44| O47
  O61 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O55| O58
  O99 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O70| O100
  O98 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O86| O111
  O98 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O91| O114
  O116 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O94| O117
  O7 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O4
  O18 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O18 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O11| O15
  O34 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O31
  O34 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O31
  O50 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O43| O47
  O50 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O43| O47
  O61 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O54| O58
  O99 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O69| O100
  O103 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O75| O104
  O107 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O81| O108
  O98 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O85| O111
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O85| O111
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O85| O111
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O85| O111
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O85| O111
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c11 / boundary O85| O111
  O98 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O90| O114
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O90| O114
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O90| O114
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O90| O114
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O90| O114
  O98 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c11 / boundary O90| O114
  O116 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O93| O117
  O7 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O4
  O18 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O18 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O11| O15
  O34 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O31
  O34 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O31
  O50 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O43| O47
  O50 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O43| O47
  O61 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O54| O58
  O99 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O69| O100
  O98 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O85| O111
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O85| O111
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O85| O111
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O85| O111
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O85| O111
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c11 / boundary O85| O111
  O98 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O90| O114
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O90| O114
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c8 / boundary O90| O114
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O90| O114
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c10 / boundary O90| O114
  O98 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c11 / boundary O90| O114
  O116 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O93| O117
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 28 |
| address expression / delta +16 bytes | address calculation | O50 | unspecified | O47 | unspecified | 3 | `true` | must | 44 |
| address expression / delta +24 bytes | address calculation | O61 | unspecified | O58 | unspecified | 4 | `true` | must | 55 |
| address expression / delta +8 bytes | address calculation | O99 | unspecified | O100 | unspecified | 5 | `true` | must | 70 |
| address expression / delta +0 bytes | address calculation | O103 | unspecified | O104 | unspecified | 5 | `true` | must | 76 |
| address expression / delta +0 bytes | address calculation | O107 | unspecified | O108 | unspecified | 5 | `true` | must | 82 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 5 | `true` | must | 86 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 5 | `true` | must | 91 |
| address expression / delta +8 bytes | address calculation | O116 | unspecified | O117 | unspecified | 5 | `true` | must | 94 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,32) | O6 | [0,32) | - | `true` | must | 2 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O19 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O20 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O16 | [0,32) | O17 | [0,32) | - | `true` | must | 13 |
| computed dependency | address calculation | O34 | unspecified | O31 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O36 | unspecified | O32 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O31 | unspecified | O32 | unspecified | - | `true` | may | 28 |
| exact bits | exact identity | O32 | [0,32) | O33 | [0,32) | - | `true` | must | 29 |
| computed dependency | address calculation | O50 | unspecified | O47 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O51 | unspecified | O47 | unspecified | - | `true` | may | 43 |
| computed dependency | memory load | O52 | unspecified | O48 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O47 | unspecified | O48 | unspecified | - | `true` | may | 44 |
| exact bits | exact identity | O48 | [0,32) | O49 | [0,32) | - | `true` | must | 45 |
| computed dependency | address calculation | O61 | unspecified | O58 | unspecified | - | `true` | may | 54 |
| computed dependency | address calculation | O62 | unspecified | O58 | unspecified | - | `true` | may | 54 |
| computed dependency | memory load | O63 | unspecified | O59 | unspecified | - | `true` | may | 55 |
| computed dependency | memory load | O58 | unspecified | O59 | unspecified | - | `true` | may | 55 |
| exact bits | exact identity | O59 | [0,32) | O60 | [0,32) | - | `true` | must | 56 |
| exact bits | exact identity | O121 | [0,64) | O98 | [0,64) | - | `true` | must | 67 |
| computed dependency | address calculation | O120 | unspecified | O99 | unspecified | - | `true` | may | 68 |
| computed dependency | address calculation | O121 | unspecified | O99 | unspecified | - | `true` | may | 68 |
| computed dependency | address calculation | O99 | unspecified | O100 | unspecified | - | `true` | may | 69 |
| computed dependency | address calculation | O124 | unspecified | O100 | unspecified | - | `true` | may | 69 |
| computed dependency | address calculation | O120 | unspecified | O101 | unspecified | - | `true` | may | 70 |
| computed dependency | address calculation | O100 | unspecified | O101 | unspecified | - | `true` | may | 70 |
| exact bits | exact identity | O121 | [0,64) | O102 | [0,64) | - | `true` | must | 71 |
| computed dependency | address calculation | O120 | unspecified | O103 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O121 | unspecified | O103 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O103 | unspecified | O104 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O125 | unspecified | O104 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O120 | unspecified | O105 | unspecified | - | `true` | may | 76 |
| computed dependency | address calculation | O104 | unspecified | O105 | unspecified | - | `true` | may | 76 |
| exact bits | exact identity | O121 | [0,64) | O106 | [0,64) | - | `true` | must | 77 |
| computed dependency | address calculation | O120 | unspecified | O107 | unspecified | - | `true` | may | 80 |
| computed dependency | address calculation | O121 | unspecified | O107 | unspecified | - | `true` | may | 80 |
| computed dependency | address calculation | O107 | unspecified | O108 | unspecified | - | `true` | may | 81 |
| computed dependency | address calculation | O125 | unspecified | O108 | unspecified | - | `true` | may | 81 |
| computed dependency | address calculation | O120 | unspecified | O109 | unspecified | - | `true` | may | 82 |
| computed dependency | address calculation | O108 | unspecified | O109 | unspecified | - | `true` | may | 82 |
| exact bits | exact identity | O121 | [0,64) | O110 | [0,64) | - | `true` | must | 83 |
| computed dependency | address calculation | O98 | unspecified | O111 | unspecified | - | `true` | may | 85 |
| computed dependency | address calculation | O126 | unspecified | O111 | unspecified | - | `true` | may | 85 |
| computed dependency | memory load | O120 | unspecified | O112 | unspecified | - | `true` | may | 86 |
| computed dependency | memory load | O111 | unspecified | O112 | unspecified | - | `true` | may | 86 |
| exact bits | exact identity | O98 | [0,64) | O113 | [0,64) | - | `true` | must | 87 |
| computed dependency | address calculation | O98 | unspecified | O114 | unspecified | - | `true` | may | 90 |
| computed dependency | address calculation | O126 | unspecified | O114 | unspecified | - | `true` | may | 90 |
| computed dependency | memory load | O120 | unspecified | O115 | unspecified | - | `true` | may | 91 |
| computed dependency | memory load | O114 | unspecified | O115 | unspecified | - | `true` | may | 91 |
| computed dependency | address calculation | O120 | unspecified | O116 | unspecified | - | `true` | may | 92 |
| computed dependency | address calculation | O121 | unspecified | O116 | unspecified | - | `true` | may | 92 |
| computed dependency | address calculation | O116 | unspecified | O117 | unspecified | - | `true` | may | 93 |
| computed dependency | address calculation | O124 | unspecified | O117 | unspecified | - | `true` | may | 93 |
| computed dependency | address calculation | O120 | unspecified | O118 | unspecified | - | `true` | may | 94 |
| computed dependency | address calculation | O117 | unspecified | O118 | unspecified | - | `true` | may | 94 |
| exact bits | exact identity | O121 | [0,64) | O119 | [0,64) | - | `true` | must | 95 |
| call argument | call argument transfer | O25 | [0,64) | O41 | [0,64) | 6 | `true` | may | 22 |
| exact bits | call argument transfer | O25 | [0,64) | O41 | [0,64) | 6 | `true` | may | 22 |
| call argument | call argument transfer | O102 | [0,64) | O18 | [0,64) | 7 | `true` | may | 72 |
| exact bits | call argument transfer | O102 | [0,64) | O18 | [0,64) | 7 | `true` | may | 72 |
| call argument | call argument transfer | O106 | [0,64) | O7 | [0,64) | 8 | `true` | may | 78 |
| exact bits | call argument transfer | O106 | [0,64) | O7 | [0,64) | 8 | `true` | may | 78 |
| call argument | call argument transfer | O110 | [0,64) | O50 | [0,64) | 9 | `true` | may | 84 |
| exact bits | call argument transfer | O110 | [0,64) | O50 | [0,64) | 9 | `true` | may | 84 |
| call argument | call argument transfer | O113 | [0,64) | O25 | [0,64) | 10 | `true` | may | 88 |
| exact bits | call argument transfer | O113 | [0,64) | O25 | [0,64) | 10 | `true` | may | 88 |
| call argument | call argument transfer | O119 | [0,64) | O34 | [0,64) | 11 | `true` | may | 96 |
| exact bits | call argument transfer | O119 | [0,64) | O34 | [0,64) | 11 | `true` | may | 96 |
| same object | exact identity | O121 | [0,64) | O98 | [0,64) | - | `true` | must | 67 |
| same object | exact identity | O121 | [0,64) | O102 | [0,64) | - | `true` | must | 71 |
| same object | exact identity | O121 | [0,64) | O106 | [0,64) | - | `true` | must | 77 |
| same object | exact identity | O121 | [0,64) | O110 | [0,64) | - | `true` | must | 83 |
| same object | exact identity | O98 | [0,64) | O113 | [0,64) | - | `true` | must | 87 |
| same object | exact identity | O121 | [0,64) | O119 | [0,64) | - | `true` | must | 95 |
| same object | call argument transfer | O25 | [0,64) | O41 | [0,64) | 6 | `true` | may | 22 |
| same object | call argument transfer | O102 | [0,64) | O18 | [0,64) | 7 | `true` | may | 72 |
| same object | call argument transfer | O106 | [0,64) | O7 | [0,64) | 8 | `true` | may | 78 |
| same object | call argument transfer | O110 | [0,64) | O50 | [0,64) | 9 | `true` | may | 84 |
| same object | call argument transfer | O113 | [0,64) | O25 | [0,64) | 10 | `true` | may | 88 |
| same object | call argument transfer | O119 | [0,64) | O34 | [0,64) | 11 | `true` | may | 96 |
| subobject / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 28 |
| subobject / delta +16 bytes | address calculation | O50 | unspecified | O47 | unspecified | 3 | `true` | must | 44 |
| subobject / delta +24 bytes | address calculation | O61 | unspecified | O58 | unspecified | 4 | `true` | must | 55 |
| subobject / delta +8 bytes | address calculation | O99 | unspecified | O100 | unspecified | 5 | `true` | must | 70 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 5 | `true` | must | 86 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 5 | `true` | must | 91 |
| subobject / delta +8 bytes | address calculation | O116 | unspecified | O117 | unspecified | 5 | `true` | must | 94 |
| address expression / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | may | 11 |
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 27 |
| address expression / delta +24 bytes | address calculation | O34 | unspecified | O31 | unspecified | 11 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | may | 27 |
| address expression / delta +16 bytes | address calculation | O50 | unspecified | O47 | unspecified | 3 | `true` | must | 43 |
| address expression / delta +16 bytes | address calculation | O50 | unspecified | O47 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | may | 43 |
| address expression / delta +24 bytes | address calculation | O61 | unspecified | O58 | unspecified | 4 | `true` | must | 54 |
| address expression / delta +8 bytes | address calculation | O99 | unspecified | O100 | unspecified | 5 | `true` | must | 69 |
| address expression / delta +0 bytes | address calculation | O103 | unspecified | O104 | unspecified | 5 | `true` | must | 75 |
| address expression / delta +0 bytes | address calculation | O107 | unspecified | O108 | unspecified | 5 | `true` | must | 81 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 5 | `true` | must | 85 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | may | 85 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | may | 85 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | may | 85 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 10 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | may | 85 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 11 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | may | 85 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 5 | `true` | must | 90 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | may | 90 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | may | 90 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | may | 90 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 10 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | may | 90 |
| address expression / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 11 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | may | 90 |
| address expression / delta +8 bytes | address calculation | O116 | unspecified | O117 | unspecified | 5 | `true` | must | 93 |
| subobject / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +40 bytes | address calculation | O7 | unspecified | O4 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O15 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | may | 11 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O31 | unspecified | 2 | `true` | must | 27 |
| subobject / delta +24 bytes | address calculation | O34 | unspecified | O31 | unspecified | 11 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | may | 27 |
| subobject / delta +16 bytes | address calculation | O50 | unspecified | O47 | unspecified | 3 | `true` | must | 43 |
| subobject / delta +16 bytes | address calculation | O50 | unspecified | O47 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | may | 43 |
| subobject / delta +24 bytes | address calculation | O61 | unspecified | O58 | unspecified | 4 | `true` | must | 54 |
| subobject / delta +8 bytes | address calculation | O99 | unspecified | O100 | unspecified | 5 | `true` | must | 69 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 5 | `true` | must | 85 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | may | 85 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | may | 85 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | may | 85 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 10 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | may | 85 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O111 | unspecified | 11 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | may | 85 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 5 | `true` | must | 90 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 7 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=8) && (true)` | may | 90 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 8 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=14) && (true)` | may | 90 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 9 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=20) && (true)` | may | 90 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 10 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=24) && (true)` | may | 90 |
| subobject / delta +32 bytes | address calculation | O98 | unspecified | O114 | unspecified | 11 | `callsite(psm-function-sha256-v1-d48ea80c248c3a879af58c3718c3e84f7e994c193d79d320c624fe2aac09ca95,op=32) && (true)` | may | 90 |
| subobject / delta +8 bytes | address calculation | O116 | unspecified | O117 | unspecified | 5 | `true` | must | 93 |

## Independent machine oracle

### MUST

- The four CALLIND sites resolve respectively to Vehicle query, Vehicle destructor, Entity destructor, and Ped query using the current vptr STORE and its table relocation.
- The Vehicle and Ped field reads at the same numeric address remain in distinct object groups after the unresolved deallocation boundary.
- Each target fact retains the exact reaching vptr STORE, vptr LOAD, and immutable function-slot relocation.

### MAY

- The deallocator is external and unresolved behind two known direct-call wrappers, so the model propagates a possible lifetime boundary to the caller while retaining residual unknown dispatch alternatives.
- Slot zero is a destructor candidate because it resolves to the supplied destructor bodies; the model does not prove a universal ABI rule or a closed-world target set.

### MUST NOT

- The initial mutable-image vptr target is never retained after the first explicit STORE.
- The pre-deallocation and reused-object field observations are not asserted to describe one live object.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `construct_destroy_reuse_image/O9` / G7 / context C5: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `construct_destroy_reuse_image/O15` / G9 / context C5: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `construct_destroy_reuse_image/O22` / G11 / context C5: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **object_lifetime_may_have_changed** at `construct_destroy_reuse_image/O25` / G12 / context C5: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O1` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O2` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O9` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O15` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_store_aliases** at `construct_destroy_reuse_image/O25` / context C5: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **static_dispatch_runtime_memory_incomplete** at `construct_destroy_reuse_image/O14` / context C8: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_runtime_memory_incomplete** at `construct_destroy_reuse_image/O20` / context C9: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_runtime_memory_incomplete** at `construct_destroy_reuse_image/O32` / context C11: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_unresolved** at `release_object_adapter/O1`: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O8` / context C7: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O14` / context C8: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O20` / context C9: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `construct_destroy_reuse_image/O32` / context C11: The call has an unresolved target alternative; known targets remain indexed separately.
