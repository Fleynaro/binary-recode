# S3_11KnownTableAndExternalVptrAlternativeRemainOpen

One CALLIND follows an active vptr slot that has two branch-local reaching STOREs. The exact branch points to a read-only table whose +0x08 relocation names the installed Vehicle method; the other branch writes an external/corrupt table address with no mapped slot bytes. Keep the exact candidate and its receiver-field evidence, while retaining an explicit unknown remainder instead of claiming a closed Vehicle target set.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s3-11-known-plus-external-vptr-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 2 / 14 / 19 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 5 / 6 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 26 / 7 / 25 / 6 |
| Source instructions / exact encodings / observed bytes | 12 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fx_known_vehicle_method` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `fx_known_or_external_vptr_dispatch` | 0 / 9 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-65e785c9cf667eb3...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-a880418ae41297ad...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-f2b146d791fea20f...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 16 B / 1 / 1 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x930000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x930008 (absolute fallback)` | 8 B | absolute | `ram:0xe32100 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fx_known_vehicle_method` at `ram:0xe32100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fx_known_or_external_vptr_dispatch` at `ram:0xe32000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O10 | fx_known_vehicle_method | `ram:0xe32100` | 5 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O9 | F1/O10 | `ram:0x930008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:b3c4546173eb...` | absolute relocation |
| F1/O9 | F1/O10 | `ram:0xfedc0008` | 8 bytes | 0 / 8 bytes | not read-only, non-executable | none | `sha256:8b83d3cb7bd4...` | unresolved |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O10"])
  STATIC_FLOW_0_11["fx_known_or_external_vptr_dispatch/O3 / STORE"]
  STATIC_FLOW_0_15["fx_known_or_external_vptr_dispatch/O7 / LOAD"]
  STATIC_FLOW_0_11 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_15
  STATIC_FLOW_0_13["fx_known_or_external_vptr_dispatch/O5 / STORE"]
  STATIC_FLOW_0_15["fx_known_or_external_vptr_dispatch/O7 / LOAD"]
  STATIC_FLOW_0_13 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_15
  STATIC_FLOW_0_15["fx_known_or_external_vptr_dispatch/O7 / LOAD"]
  STATIC_FLOW_0_16["fx_known_or_external_vptr_dispatch/O8 / INT_ADD"]
  STATIC_FLOW_0_15 -->|SSA dependency / must| STATIC_FLOW_0_16
  STATIC_FLOW_0_16["fx_known_or_external_vptr_dispatch/O8 / INT_ADD"]
  STATIC_FLOW_0_17["fx_known_or_external_vptr_dispatch/O9 / LOAD"]
  STATIC_FLOW_0_16 -->|SSA dependency / must| STATIC_FLOW_0_17
  STATIC_FLOW_0_17["fx_known_or_external_vptr_dispatch/O9 / LOAD"]
  STATIC_FLOW_0_18["fx_known_or_external_vptr_dispatch/O10 / CALLIND"]
  STATIC_FLOW_0_17 -.->|indirect target / may| STATIC_FLOW_0_18
  STATIC_READ_0_0["ram:0x930008 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_17
  STATIC_READ_0_1["ram:0xfedc0008 / 8 byte(s) / unresolved"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_17
  STATIC_TARGET_0_0(["ram:0xe32100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function fx_known_or_external_vptr_dispatch

Entry: `ram:0xe32000`; graph revision: 1; operations: 11; values: 13.

### Independent source-model oracle

```c
struct Vehicle { void **vptr; unsigned char reserved[0x18]; unsigned long long payload_0x20; };
extern void **runtime_active_vptr; // The fixture's single mutable vptr slot.
extern void **vehicle_table;
extern void **external_or_corrupt_table;
void dispatch(Vehicle *object, unsigned long long selector) {
    if (selector == 1) runtime_active_vptr = vehicle_table;
    else runtime_active_vptr = external_or_corrupt_table;
    ((void (*)(Vehicle *))runtime_active_vptr[1])(object);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe32000 | 0 | INT_EQUAL | unique:0xe32100:1 | register:0x10:8, const:0x1:8 |
| ram:0xe32001 | 0 | CBRANCH | - | const:0xe32004:8, unique:0xe32100:1 |
| ram:0xe32002 | 0 | STORE | - | const:0x1:8, const:0x920000:8, const:0xfedc0000:8 |
| ram:0xe32003 | 0 | BRANCH | - | const:0xe32006:8 |
| ram:0xe32004 | 0 | STORE | - | const:0x1:8, const:0x920000:8, const:0x930000:8 |
| ram:0xe32005 | 0 | BRANCH | - | const:0xe32006:8 |
| ram:0xe32006 | 0 | LOAD | unique:0xe32108:8 | const:0x1:8, const:0x920000:8 |
| ram:0xe32006 | 1 | INT_ADD | unique:0xe32110:8 | unique:0xe32108:8, const:0x8:8 |
| ram:0xe32006 | 2 | LOAD | unique:0xe32118:8 | const:0x1:8, unique:0xe32110:8 |
| ram:0xe32007 | 0 | CALLIND | - | unique:0xe32118:8 |
| ram:0xe32008 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_4
  B_F0_3 -->|e5 / unconditional| B_F0_4
  B_F0_4 -->|e6 / unconditional| B_F0_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:8 == const:1:8` | no |
| 3 | 1 | 2 | `register:16:8 != const:1:8` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |
| 6 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | write | 0 | no |
| 2 | 5 | 8 bytes | write | 0 | no |
| 3 | 7 | 8 bytes | read | 0 | no |
| 4 | 9 | 8 bytes | read | 8 | no |

## Function fx_known_vehicle_method

Entry: `ram:0xe32100`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void fx_known_vehicle_method(Vehicle *object) {
    observe64(object->payload_0x20);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe32100 | 0 | INT_ADD | unique:0xe32200:8 | register:0x8:8, const:0x20:8 |
| ram:0xe32101 | 0 | LOAD | unique:0xe32208:8 | const:0x1:8, unique:0xe32200:8 |
| ram:0xe32102 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 32 | no |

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
| G0 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C3: ((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)))<br/>data pointer (64 bits, must, C8: ((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)))<br/>data pointer (unspecified width, must, C3: ((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))) | `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 != const:1:8)` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:1:8)` | must | machine observation |
| G2 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | must | machine observation |
| G5 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `(((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8)` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O10 / actual O9223372036854775841 / delta 0 |
| G5 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `(((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8)` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O10 / actual O9223372036854775841 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G5 | 1 | yes | +0x20/8B / R | F0, F5, F6 |
| S1 | G1 | 1 | yes | +0x0/8B / RW / data pointer | F1, F2, F3 |
| S2 | G2 | 1 | yes | +0x8/8B / R / code pointer | F4 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0x920000 | - | must |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O5 (fx_known_vehicle_method / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_known_vehicle_method / op2)` |
| `O5 (fx_known_vehicle_method / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_known_vehicle_method / op2)` |
| `O3 (fx_known_vehicle_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_known_vehicle_method / op2)` |
| `O3 (fx_known_vehicle_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_known_vehicle_method / op2)` |
| `O21 (fx_known_or_external_vptr_dispatch / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O17 (fx_known_or_external_vptr_dispatch / op9)` |
| `O21 (fx_known_or_external_vptr_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O17 (fx_known_or_external_vptr_dispatch / op9)` |
| `O22 (fx_known_or_external_vptr_dispatch / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O17 (fx_known_or_external_vptr_dispatch / op9)` |
| `O22 (fx_known_or_external_vptr_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O17 (fx_known_or_external_vptr_dispatch / op9)` |
| `O20 (fx_known_or_external_vptr_dispatch / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O9 (fx_known_or_external_vptr_dispatch / op1)` |
| `O24 (fx_known_or_external_vptr_dispatch / V5)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O9 (fx_known_or_external_vptr_dispatch / op1)` |
| `O20 (fx_known_or_external_vptr_dispatch / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O10 (fx_known_or_external_vptr_dispatch / op2)` |
| `O3 (fx_known_vehicle_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_known_vehicle_method / op2)` |
| `O22 (fx_known_or_external_vptr_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O17 (fx_known_or_external_vptr_dispatch / op9)` |
| `O23 (fx_known_or_external_vptr_dispatch / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O18 (fx_known_or_external_vptr_dispatch / op10)` |
| `O33 (fx_known_or_external_vptr_dispatch / V9223372036854775841)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8))` | `O18 (fx_known_or_external_vptr_dispatch / op10)` |
| `O33 (fx_known_or_external_vptr_dispatch / V9223372036854775841)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8))` | `O18 (fx_known_or_external_vptr_dispatch / op10)` |
| `O5 (fx_known_vehicle_method / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_known_vehicle_method / op2)` |
| `O21 (fx_known_or_external_vptr_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O17 (fx_known_or_external_vptr_dispatch / op9)` |
| `O33 (fx_known_or_external_vptr_dispatch / V9223372036854775841)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8))` | `O18 (fx_known_or_external_vptr_dispatch / op10)` |
| `O33 (fx_known_or_external_vptr_dispatch / V9223372036854775841)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8))` | `O18 (fx_known_or_external_vptr_dispatch / op10)` |
| `O22 (fx_known_or_external_vptr_dispatch / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O16 (fx_known_or_external_vptr_dispatch / op8)` |
| `O21 (fx_known_or_external_vptr_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O16 (fx_known_or_external_vptr_dispatch / op8)` |
| `O21 (fx_known_or_external_vptr_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O16 (fx_known_or_external_vptr_dispatch / op8)` |
| `O21 (fx_known_or_external_vptr_dispatch / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O15 (fx_known_or_external_vptr_dispatch / op7)` |
| `O21 (fx_known_or_external_vptr_dispatch / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C3 / `((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8))` | `O15 (fx_known_or_external_vptr_dispatch / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / fx_known_vehicle_method / G0 +0x20 / 8 bytes / operation fx_known_vehicle_method O2 / constant address / original guard C0 `true` | field #5 / fx_known_or_external_vptr_dispatch / G5 +0x20 / 8 bytes (delta +0x0, may; constant address; context C9: (((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8)) | fx_known_or_external_vptr_dispatch O9223372036854775841 -> fx_known_vehicle_method O3 | C4 / fx_known_or_external_vptr_dispatch / `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8))` |
| field #0 / local observation / fx_known_vehicle_method / G0 +0x20 / 8 bytes / operation fx_known_vehicle_method O2 / constant address / original guard C0 `true` | field #6 / fx_known_or_external_vptr_dispatch / G5 +0x20 / 8 bytes (delta +0x0, may; constant address; context C10: (((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8)) | fx_known_or_external_vptr_dispatch O9223372036854775841 -> fx_known_vehicle_method O3 | C5 / fx_known_or_external_vptr_dispatch / `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | - | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C2 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |
| C3 | 0 | yes | F1 | - | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C3 | 1 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |
| C4 | 0 | yes | F1 | O24 | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C4 | 1 | yes | F1 | O24 | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |
| C5 | 0 | yes | F1 | O24 | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C5 | 1 | yes | F1 | O24 | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |
| C7 | 0 | yes | F1 | - | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C7 | 1 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |
| C8 | 0 | yes | F1 | - | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C8 | 1 | yes | F1 | - | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C8 | 1 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |
| C8 | 2 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |
| C8 | 2 | yes | F1 | - | B1 | e3 | `!=` | O24 (64) | O25 (64) | O9 | may |
| C8 | 3 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O9 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C0 | fx_known_vehicle_method / F0 | `true` |
| C9 | C4 | fx_known_or_external_vptr_dispatch / F1 | `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8))` |
| C10 | C0 | fx_known_vehicle_method / F0 | `true` |
| C10 | C5 | fx_known_or_external_vptr_dispatch / F1 | `callsite(psm-function-sha256-v1-e3c3c8cfc5f5d1c1c579c95e6ff81e6b5d9070ef93e1d30f3b5018160f5ba982,op=10) && ((((true && register:16:8 != const:1:8) &#124;&#124; (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8))` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O33 | F1 | `register:0x8:8` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O20["F1 / V1"]
  O21["F1 / V2"]
  O22["F1 / V3"]
  O23["F1 / V4"]
  O24["F1 / V5"]
  O25["F1 / V6"]
  O27["F1 / V8"]
  O31["F1 / V12"]
  O33["F1 / implicit input register:0x8:8"]
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O22
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O20
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O20
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O21
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O21
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O22
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O22
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O23
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O23
  O33 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O18| O5
  O33 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O18| O5
  O33 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O18| O5
  O33 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O18| O5
  O33 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O18| O5
  O33 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O18| O5
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O22
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O21 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O16| O22
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O21 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O16| O22
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O22 | unspecified | 3 | `((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8))` | must | 17 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O24 | unspecified | O20 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O25 | unspecified | O20 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O25 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O27 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O21 | unspecified | O22 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O31 | unspecified | O22 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O25 | unspecified | O23 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O22 | unspecified | O23 | unspecified | - | `true` | may | 17 |
| call argument | call argument transfer | O33 | [0,64) | O5 | [0,64) | 4 | `(((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8)` | may | 18 |
| exact bits | call argument transfer | O33 | [0,64) | O5 | [0,64) | 4 | `(((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8)` | may | 18 |
| call argument | call argument transfer | O33 | [0,64) | O5 | [0,64) | 5 | `(((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8)` | may | 18 |
| exact bits | call argument transfer | O33 | [0,64) | O5 | [0,64) | 5 | `(((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8)` | may | 18 |
| same object | call argument transfer | O33 | [0,64) | O5 | [0,64) | 4 | `(((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 == const:1:8)` | may | 18 |
| same object | call argument transfer | O33 | [0,64) | O5 | [0,64) | 5 | `(((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8)) && register:16:8 != const:1:8)` | may | 18 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O22 | unspecified | 3 | `((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8))` | must | 17 |
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O22 | unspecified | 8 | `((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8))` | must | 16 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O21 | unspecified | O22 | unspecified | 8 | `((true && register:16:8 != const:1:8) || (true && register:16:8 == const:1:8))` | must | 16 |

## Independent machine oracle

### MUST

- The caller CFG contains both vptr STORE paths and a join before the vptr/table-slot LOADs.
- The known table's exact +0x08 relocation resolves to the sole installed method candidate.
- The external alternative remains unresolved and is represented by `residual_unknown` and a call frontier.
- The known candidate body remains installed and retains its own receiver-relative +0x20/8 read.

### MAY

- A known candidate does not prove that all runtime vptr values or call targets are known.

### MUST NOT

- The external table address is reported as an installed function target.
- The CALLIND target set is exhaustive or its residual unknown flag is cleared.
- The unresolved branch erases the exact known table relocation or the known method field observation.

## Unresolved frontiers

- **residual_call_target** at `fx_known_or_external_vptr_dispatch/O3` / context C1: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **residual_call_target** at `fx_known_or_external_vptr_dispatch/O5` / context C2: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **static_dispatch_image_gap** at `fx_known_or_external_vptr_dispatch/O10`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `fx_known_or_external_vptr_dispatch/O10`: The call has an unresolved target alternative; known targets remain indexed separately.
- **unknown_memory_endianness** at `fx_known_or_external_vptr_dispatch/O7` / G1 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `fx_known_or_external_vptr_dispatch/O9` / G2 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
