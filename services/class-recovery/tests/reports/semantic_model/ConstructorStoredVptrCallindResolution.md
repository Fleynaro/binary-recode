# ConstructorStoredVptrCallindResolution

The caller installs a runtime vptr with a local STORE, reloads it, then dispatches through a read-only vtable slot. The initial object image points to a different method, but the PSM query view must follow the reaching STORE and select only the new method. The machine image is used only for the runtime vtable slot.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `constructor-local-vptr-fixture-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 13 / 21 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 5 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 37 / 6 / 42 / 4 |
| Source instructions / exact encodings / observed bytes | 9 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `constructor_dispatch_method` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `initial_image_virtual_method` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `constructor_dispatch_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-7a6ba6ffd4fb3126...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-36d3fa28b4ed7b2c...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-c1eba2c774a51d86...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 24 B / 3 / 3 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xa5f000 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xa5f108 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xa60008 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xa5f000 (absolute fallback)` | 8 B | absolute | `ram:0xa5f100 (absolute fallback)` | 0 |
| `ram:0xa5f108 (absolute fallback)` | 8 B | absolute | `ram:0xa50000 (absolute fallback)` | 0 |
| `ram:0xa60008 (absolute fallback)` | 8 B | absolute | `ram:0xa51000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `constructor_dispatch_method` at `ram:0xa51000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `initial_image_virtual_method` at `ram:0xa50000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `constructor_dispatch_caller` at `ram:0xa40000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O6 | constructor_dispatch_method | `ram:0xa51000` | 6 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F2/O5 | F2/O6 | `ram:0xa60008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:8223b036e492...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O6"])
  STATIC_FLOW_0_18["constructor_dispatch_caller/O1 / INT_ADD"]
  STATIC_FLOW_0_20["constructor_dispatch_caller/O3 / LOAD"]
  STATIC_FLOW_0_18 -->|SSA dependency / must| STATIC_FLOW_0_20
  STATIC_FLOW_0_19["constructor_dispatch_caller/O2 / STORE"]
  STATIC_FLOW_0_20["constructor_dispatch_caller/O3 / LOAD"]
  STATIC_FLOW_0_19 -->|reaching STORE to LOAD / must| STATIC_FLOW_0_20
  STATIC_FLOW_0_20["constructor_dispatch_caller/O3 / LOAD"]
  STATIC_FLOW_0_21["constructor_dispatch_caller/O4 / INT_ADD"]
  STATIC_FLOW_0_20 -->|SSA dependency / must| STATIC_FLOW_0_21
  STATIC_FLOW_0_19["constructor_dispatch_caller/O2 / STORE"]
  STATIC_FLOW_0_22["constructor_dispatch_caller/O5 / LOAD"]
  STATIC_FLOW_0_19 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_22
  STATIC_FLOW_0_21["constructor_dispatch_caller/O4 / INT_ADD"]
  STATIC_FLOW_0_22["constructor_dispatch_caller/O5 / LOAD"]
  STATIC_FLOW_0_21 -->|SSA dependency / must| STATIC_FLOW_0_22
  STATIC_FLOW_0_22["constructor_dispatch_caller/O5 / LOAD"]
  STATIC_FLOW_0_23["constructor_dispatch_caller/O6 / CALLIND"]
  STATIC_FLOW_0_22 -.->|indirect target / may| STATIC_FLOW_0_23
  STATIC_READ_0_0["ram:0xa60008 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_22
  STATIC_TARGET_0_0(["ram:0xa51000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function constructor_dispatch_caller

Entry: `ram:0xa40000`; graph revision: 1; operations: 7; values: 9.

### Independent source-model oracle

```c
void construct_and_invoke(Object *object) {
    object->vptr = runtime_vtable;
    object->vptr[1](object);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa40000 | 0 | INT_ADD | unique:0xa40100:8 | register:0x8:8, const:0x0:8 |
| ram:0xa40000 | 1 | STORE | - | const:0x1:8, unique:0xa40100:8, const:0xa60000:8 |
| ram:0xa40000 | 2 | LOAD | unique:0xa40108:8 | const:0x1:8, unique:0xa40100:8 |
| ram:0xa40000 | 3 | INT_ADD | unique:0xa40110:8 | unique:0xa40108:8, const:0x8:8 |
| ram:0xa40000 | 4 | LOAD | unique:0xa40118:8 | const:0x1:8, unique:0xa40110:8 |
| ram:0xa40001 | 0 | CALLIND | - | unique:0xa40118:8 |
| ram:0xa40002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | write | 0 | no |
| 2 | 3 | 8 bytes | read | 0 | no |
| 3 | 5 | 8 bytes | read | 8 | no |

## Function initial_image_virtual_method

Entry: `ram:0xa50000`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned initial_image_method(Object *object) { return object->old_payload; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa50000 | 0 | INT_ADD | unique:0xa50100:8 | register:0x8:8, const:0x18:8 |
| ram:0xa50001 | 0 | LOAD | unique:0xa50108:4 | const:0x1:8, unique:0xa50100:8 |
| ram:0xa50002 | 0 | RETURN | - | const:0x0:8 |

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

## Function constructor_dispatch_method

Entry: `ram:0xa51000`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned method(Object *object) { return object->payload; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51000 | 0 | INT_ADD | unique:0xa51100:8 | register:0x8:8, const:0x20:8 |
| ram:0xa51001 | 0 | LOAD | unique:0xa51108:4 | const:0x1:8, unique:0xa51100:8 |
| ram:0xa51002 | 0 | RETURN | - | const:0x0:8 |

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
| G1 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O6 / actual O5 / delta 0 |
| G3 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x20/4B / R | F0 |
| S1 | G1 | 1 | yes | +0x18/4B / R | F1 |
| S2 | G2 | 2 | yes | +0x0/8B / RW / data pointer<br>+0x20/4B / R | F2, F3, F5 |
| S3 | G3 | 1 | yes | +0x8/8B / R / code pointer | F4 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O5 (constructor_dispatch_method / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (constructor_dispatch_method / op2)` |
| `O5 (constructor_dispatch_method / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (constructor_dispatch_method / op2)` |
| `O3 (constructor_dispatch_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (constructor_dispatch_method / op2)` |
| `O3 (constructor_dispatch_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (constructor_dispatch_method / op2)` |
| `O14 (initial_image_virtual_method / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (initial_image_virtual_method / op2)` |
| `O14 (initial_image_virtual_method / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (initial_image_virtual_method / op2)` |
| `O12 (initial_image_virtual_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (initial_image_virtual_method / op2)` |
| `O12 (initial_image_virtual_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (initial_image_virtual_method / op2)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O19 (constructor_dispatch_caller / op2)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O19 (constructor_dispatch_caller / op2)` |
| `O25 (constructor_dispatch_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O19 (constructor_dispatch_caller / op2)` |
| `O25 (constructor_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O19 (constructor_dispatch_caller / op2)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O20 (constructor_dispatch_caller / op3)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O20 (constructor_dispatch_caller / op3)` |
| `O25 (constructor_dispatch_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O20 (constructor_dispatch_caller / op3)` |
| `O25 (constructor_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O20 (constructor_dispatch_caller / op3)` |
| `O26 (constructor_dispatch_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O22 (constructor_dispatch_caller / op5)` |
| `O26 (constructor_dispatch_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O22 (constructor_dispatch_caller / op5)` |
| `O27 (constructor_dispatch_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O22 (constructor_dispatch_caller / op5)` |
| `O27 (constructor_dispatch_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O22 (constructor_dispatch_caller / op5)` |
| `O3 (constructor_dispatch_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (constructor_dispatch_method / op2)` |
| `O12 (initial_image_virtual_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O10 (initial_image_virtual_method / op2)` |
| `O25 (constructor_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O19 (constructor_dispatch_caller / op2)` |
| `O25 (constructor_dispatch_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O20 (constructor_dispatch_caller / op3)` |
| `O27 (constructor_dispatch_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O22 (constructor_dispatch_caller / op5)` |
| `O28 (constructor_dispatch_caller / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23 (constructor_dispatch_caller / op6)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O23 (constructor_dispatch_caller / op6)` |
| `O5 (constructor_dispatch_method / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O23 (constructor_dispatch_caller / op6)` |
| `O5 (constructor_dispatch_method / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (constructor_dispatch_method / op2)` |
| `O14 (initial_image_virtual_method / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O10 (initial_image_virtual_method / op2)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O19 (constructor_dispatch_caller / op2)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O19 (constructor_dispatch_caller / op2)` |
| `O26 (constructor_dispatch_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O22 (constructor_dispatch_caller / op5)` |
| `O3 (constructor_dispatch_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (constructor_dispatch_method / op2)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O23 (constructor_dispatch_caller / op6)` |
| `O3 (constructor_dispatch_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O0 (constructor_dispatch_method / op1)` |
| `O5 (constructor_dispatch_method / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O0 (constructor_dispatch_method / op1)` |
| `O25 (constructor_dispatch_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O18 (constructor_dispatch_caller / op1)` |
| `O5 (constructor_dispatch_method / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O0 (constructor_dispatch_method / op1)` |
| `O29 (constructor_dispatch_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | `O18 (constructor_dispatch_caller / op1)` |
| `O26 (constructor_dispatch_caller / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O20 (constructor_dispatch_caller / op3)` |
| `O26 (constructor_dispatch_caller / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O20 (constructor_dispatch_caller / op3)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / constructor_dispatch_method / G0 +0x20 / 4 bytes / operation constructor_dispatch_method O2 / constant address / original guard C0 `true` | field #5 / constructor_dispatch_caller / G2 +0x20 / 4 bytes (delta +0x0, may; constant address; context C8: true) | constructor_dispatch_caller O5 -> constructor_dispatch_method O3 | C3 / constructor_dispatch_caller / `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | O5 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C8 | C0 | constructor_dispatch_method / F0 | `true` |
| C8 | C3 | constructor_dispatch_caller / F2 | `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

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
  O25["F2 / V1"]
  O26["F2 / V2"]
  O27["F2 / V3"]
  O28["F2 / V4"]
  O29["F2 / V5"]
  O30["F2 / V6"]
  O31["F2 / V7"]
  O33["F2 / V9"]
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O14 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O29 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O25
  O29 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O25
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O27
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O13
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O25
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O25
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O26
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O26
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O27
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O27
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O28
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O28
  O29 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O5
  O29 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O5
  O29 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O23| O5
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O14 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O27
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O5 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O14 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O29 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O18| O25
  O29 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O25
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O27
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O5 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O14 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O27
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +24 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +0 bytes | address calculation | O29 | unspecified | O25 | unspecified | 2 | `true` | must | 19 |
| address expression / delta +0 bytes | address calculation | O29 | unspecified | O25 | unspecified | 2 | `true` | must | 20 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 22 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O14 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O15 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O16 | unspecified | O13 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O29 | unspecified | O25 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O30 | unspecified | O25 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O31 | unspecified | O26 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O25 | unspecified | O26 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O26 | unspecified | O27 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O33 | unspecified | O27 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O31 | unspecified | O28 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O27 | unspecified | O28 | unspecified | - | `true` | may | 22 |
| call argument | call argument transfer | O29 | [0,64) | O5 | [0,64) | 3 | `true` | may | 23 |
| exact bits | call argument transfer | O29 | [0,64) | O5 | [0,64) | 3 | `true` | may | 23 |
| same object | call argument transfer | O29 | [0,64) | O5 | [0,64) | 3 | `true` | may | 23 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +24 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | may | 0 |
| address expression / delta +24 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +0 bytes | address calculation | O29 | unspecified | O25 | unspecified | 2 | `true` | must | 18 |
| address expression / delta +0 bytes | address calculation | O29 | unspecified | O25 | unspecified | 3 | `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | may | 18 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 21 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-fc9e2f74a5cad7008c863b76dcb6997e9603f0b362e3c14d2bed326c927aa790,op=6) && (true)` | may | 0 |
| subobject / delta +24 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 21 |

## Independent machine oracle

### MUST

- The candidate method is resolved through the vptr STORE, the subsequent LOAD, and the exact absolute slot relocation.
- The image report contains the vtable slot but does not claim the object vptr was loaded from its initial image bytes.

### MAY

- The pre-construction image method is not published as a known target; the model keeps unresolved alternatives explicit where reaching-store certainty is conservative.
- Residual unknown remains because later external writes and incomplete runtime memory effects are not proven absent.

### MUST NOT

- The pre-store image target is not introduced as a stale CALLIND candidate.

## Unresolved frontiers

- **static_dispatch_symbolic_input** at `constructor_dispatch_caller/O6` / context C3: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `constructor_dispatch_caller/O6` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **unknown_memory_endianness** at `constructor_dispatch_caller/O3` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `constructor_dispatch_caller/O5` / G3 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
