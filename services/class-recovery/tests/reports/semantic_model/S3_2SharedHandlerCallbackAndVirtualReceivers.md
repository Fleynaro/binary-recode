# S3_2SharedHandlerCallbackAndVirtualReceivers

The same installed machine handler is a supported target of an ordinary Task callback field and a virtual table slot. Their receiver roots and target-load routes remain callsite-specific; a code-address match alone does not establish that the two source-level receiver types are equal.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.2_shared_callback_and_virtual_handler` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 15 / 21 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 40 / 6 / 38 / 5 |
| Source instructions / exact encodings / observed bytes | 15 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `shared_handler_machine` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `virtual_slot_dispatch_machine` | 0 / 7 | 0 B | partial | `unavailable` | 0 |
| `ordinary_callback_dispatch_machine` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-31814479212d04b6...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-3bd63268939fc0ed...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-bd0d777fda0f6d17...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 48 B / 3 / 3 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xe50000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xe50100 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xe51000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xe50000 (absolute fallback)` | 8 B | absolute | `ram:0xe43000 (absolute fallback)` | 0 |
| `ram:0xe50100 (absolute fallback)` | 8 B | absolute | `ram:0xe51000 (absolute fallback)` | 0 |
| `ram:0xe51008 (absolute fallback)` | 8 B | absolute | `ram:0xe43000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `shared_handler_machine` at `ram:0xe43000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `virtual_slot_dispatch_machine` at `ram:0xe42000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `ordinary_callback_dispatch_machine` at `ram:0xe41000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O6 | shared_handler_machine | `ram:0xe43000` | 5 | yes | yes |
| F2/O4 | shared_handler_machine | `ram:0xe43000` | 3 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O3 | F1/O6 | `ram:0xe50100` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:0e4b30e698b9...` | absolute relocation |
| F1/O5 | F1/O6 | `ram:0xe51008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:b5637ecd04b9...` | absolute relocation |
| F2/O3 | F2/O4 | `ram:0xe50000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:725ffc08cd07...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O6"])
  STATIC_FLOW_0_9["virtual_slot_dispatch_machine/O1 / COPY"]
  STATIC_FLOW_0_10["virtual_slot_dispatch_machine/O2 / INT_ADD"]
  STATIC_FLOW_0_9 -->|SSA dependency / must| STATIC_FLOW_0_10
  STATIC_FLOW_0_10["virtual_slot_dispatch_machine/O2 / INT_ADD"]
  STATIC_FLOW_0_11["virtual_slot_dispatch_machine/O3 / LOAD"]
  STATIC_FLOW_0_10 -->|SSA dependency / must| STATIC_FLOW_0_11
  STATIC_FLOW_0_11["virtual_slot_dispatch_machine/O3 / LOAD"]
  STATIC_FLOW_0_12["virtual_slot_dispatch_machine/O4 / INT_ADD"]
  STATIC_FLOW_0_11 -->|SSA dependency / must| STATIC_FLOW_0_12
  STATIC_FLOW_0_12["virtual_slot_dispatch_machine/O4 / INT_ADD"]
  STATIC_FLOW_0_13["virtual_slot_dispatch_machine/O5 / LOAD"]
  STATIC_FLOW_0_12 -->|SSA dependency / must| STATIC_FLOW_0_13
  STATIC_FLOW_0_13["virtual_slot_dispatch_machine/O5 / LOAD"]
  STATIC_FLOW_0_14["virtual_slot_dispatch_machine/O6 / CALLIND"]
  STATIC_FLOW_0_13 -->|indirect target / must| STATIC_FLOW_0_14
  STATIC_READ_0_0["ram:0xe50100 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_11
  STATIC_READ_0_1["ram:0xe51008 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_13
  STATIC_TARGET_0_0(["ram:0xe43000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F2/O4"])
  STATIC_FLOW_1_25["ordinary_callback_dispatch_machine/O1 / COPY"]
  STATIC_FLOW_1_26["ordinary_callback_dispatch_machine/O2 / INT_ADD"]
  STATIC_FLOW_1_25 -->|SSA dependency / must| STATIC_FLOW_1_26
  STATIC_FLOW_1_26["ordinary_callback_dispatch_machine/O2 / INT_ADD"]
  STATIC_FLOW_1_27["ordinary_callback_dispatch_machine/O3 / LOAD"]
  STATIC_FLOW_1_26 -->|SSA dependency / must| STATIC_FLOW_1_27
  STATIC_FLOW_1_27["ordinary_callback_dispatch_machine/O3 / LOAD"]
  STATIC_FLOW_1_28["ordinary_callback_dispatch_machine/O4 / CALLIND"]
  STATIC_FLOW_1_27 -->|indirect target / must| STATIC_FLOW_1_28
  STATIC_READ_1_0["ram:0xe50000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_27
  STATIC_TARGET_1_0(["ram:0xe43000"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function ordinary_callback_dispatch_machine

Entry: `ram:0xe41000`; graph revision: 1; operations: 5; values: 6.

### Independent source-model oracle

```c
struct fx_Task { void (*callback)(void *); unsigned long long value; };
void fx_call_as_callback(void) {
    // The fixture pins a receiver address so the callback slot has a concrete image relocation.
    fx_Task *p = (fx_Task *)0xe50000;
    p->callback(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe41000 | 0 | COPY | register:0x8:8 | const:0xe50000:8 |
| ram:0xe41001 | 0 | INT_ADD | unique:0xe41100:8 | register:0x8:8, const:0x0:8 |
| ram:0xe41002 | 0 | LOAD | unique:0xe41108:8 | const:0x1:8, unique:0xe41100:8 |
| ram:0xe41003 | 0 | CALLIND | - | unique:0xe41108:8 |
| ram:0xe41004 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | read | 0 | no |

## Function virtual_slot_dispatch_machine

Entry: `ram:0xe42000`; graph revision: 2; operations: 7; values: 9.

### Independent source-model oracle

```c
struct fx_VirtualEntityImage { void **vfptr; unsigned long long value; };
void fx_call_as_virtual(void) {
    // This fixed image object makes both vptr and function-slot relocations independently auditable.
    fx_VirtualEntityImage *p = (fx_VirtualEntityImage *)0xe50100;
    p->vfptr[1](p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe42000 | 0 | COPY | register:0x8:8 | const:0xe50100:8 |
| ram:0xe42001 | 0 | INT_ADD | unique:0xe42100:8 | register:0x8:8, const:0x0:8 |
| ram:0xe42002 | 0 | LOAD | unique:0xe42108:8 | const:0x1:8, unique:0xe42100:8 |
| ram:0xe42003 | 0 | INT_ADD | unique:0xe42110:8 | unique:0xe42108:8, const:0x8:8 |
| ram:0xe42004 | 0 | LOAD | unique:0xe42118:8 | const:0x1:8, unique:0xe42110:8 |
| ram:0xe42005 | 0 | CALLIND | - | unique:0xe42118:8 |
| ram:0xe42006 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | read | 0 | no |
| 2 | 5 | 8 bytes | read | 8 | no |

## Function shared_handler_machine

Entry: `ram:0xe43000`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void fx_universal_handler(void *p) { observe64(*(unsigned long long *)((char *)p + 8)); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe43000 | 0 | INT_ADD | unique:0xe43100:8 | register:0x8:8, const:0x8:8 |
| ram:0xe43001 | 0 | LOAD | unique:0xe43108:8 | const:0x1:8, unique:0xe43100:8 |
| ram:0xe43002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O16 (F1/V1), O21 (F1/V6) |
| 1 | O30 (F2/V1), O33 (F2/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O16, O21 | `copy.same-width.bits.v1` |
| 1 | O30, O33 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O6 / actual O1 / delta 0 |
| G2 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O4 / actual O1 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/8B / R | F0 |
| S1 | G1 | 2 | yes | +0x0/8B / R / data pointer<br>+0x8/8B / R | F1, F4 |
| S2 | G2 | 1 | yes | +0x8/8B / R / code pointer | F2 |
| S3 | G3 | 2 | yes | +0x0/8B / R / code pointer<br>+0x8/8B / R | F3, F5 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0xe50100 | - | must |
| G2 | unknown origin | - | - | unknown |
| G3 | absolute addressed storage | ram:0xe50000 | - | must |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O5 (shared_handler_machine / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (shared_handler_machine / op2)` |
| `O5 (shared_handler_machine / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (shared_handler_machine / op2)` |
| `O3 (shared_handler_machine / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (shared_handler_machine / op2)` |
| `O3 (shared_handler_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (shared_handler_machine / op2)` |
| `O17 (virtual_slot_dispatch_machine / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O11 (virtual_slot_dispatch_machine / op3)` |
| `O17 (virtual_slot_dispatch_machine / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O11 (virtual_slot_dispatch_machine / op3)` |
| `O18 (virtual_slot_dispatch_machine / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (virtual_slot_dispatch_machine / op5)` |
| `O18 (virtual_slot_dispatch_machine / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (virtual_slot_dispatch_machine / op5)` |
| `O19 (virtual_slot_dispatch_machine / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (virtual_slot_dispatch_machine / op5)` |
| `O19 (virtual_slot_dispatch_machine / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (virtual_slot_dispatch_machine / op5)` |
| `O31 (ordinary_callback_dispatch_machine / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O27 (ordinary_callback_dispatch_machine / op3)` |
| `O31 (ordinary_callback_dispatch_machine / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O27 (ordinary_callback_dispatch_machine / op3)` |
| `O3 (shared_handler_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (shared_handler_machine / op2)` |
| `O17 (virtual_slot_dispatch_machine / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O11 (virtual_slot_dispatch_machine / op3)` |
| `O19 (virtual_slot_dispatch_machine / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (virtual_slot_dispatch_machine / op5)` |
| `O20 (virtual_slot_dispatch_machine / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O14 (virtual_slot_dispatch_machine / op6)` |
| `O31 (ordinary_callback_dispatch_machine / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O27 (ordinary_callback_dispatch_machine / op3)` |
| `O32 (ordinary_callback_dispatch_machine / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O28 (ordinary_callback_dispatch_machine / op4)` |
| `O16 (virtual_slot_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-8af04566eb6637457723a95036a2b46be008e56104c61acfbd0670166ca3e8c8,op=6) && (true)` | `O14 (virtual_slot_dispatch_machine / op6)` |
| `O30 (ordinary_callback_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d430f3d40675d9c8fd1fbe66ac1e91d5864caea2b4ac0ab0a152c4e71376248c,op=4) && (true)` | `O28 (ordinary_callback_dispatch_machine / op4)` |
| `O16 (virtual_slot_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O11 (virtual_slot_dispatch_machine / op3)` |
| `O30 (ordinary_callback_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O27 (ordinary_callback_dispatch_machine / op3)` |
| `O5 (shared_handler_machine / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (shared_handler_machine / op2)` |
| `O16 (virtual_slot_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O11 (virtual_slot_dispatch_machine / op3)` |
| `O18 (virtual_slot_dispatch_machine / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (virtual_slot_dispatch_machine / op5)` |
| `O30 (ordinary_callback_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O27 (ordinary_callback_dispatch_machine / op3)` |
| `O21 (virtual_slot_dispatch_machine / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-8af04566eb6637457723a95036a2b46be008e56104c61acfbd0670166ca3e8c8,op=6) && (true)` | `O9 (virtual_slot_dispatch_machine / op1)` |
| `O33 (ordinary_callback_dispatch_machine / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d430f3d40675d9c8fd1fbe66ac1e91d5864caea2b4ac0ab0a152c4e71376248c,op=4) && (true)` | `O25 (ordinary_callback_dispatch_machine / op1)` |
| `O21 (virtual_slot_dispatch_machine / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O9 (virtual_slot_dispatch_machine / op1)` |
| `O33 (ordinary_callback_dispatch_machine / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O25 (ordinary_callback_dispatch_machine / op1)` |
| `O16 (virtual_slot_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-8af04566eb6637457723a95036a2b46be008e56104c61acfbd0670166ca3e8c8,op=6) && (true)` | `O14 (virtual_slot_dispatch_machine / op6)` |
| `O30 (ordinary_callback_dispatch_machine / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d430f3d40675d9c8fd1fbe66ac1e91d5864caea2b4ac0ab0a152c4e71376248c,op=4) && (true)` | `O28 (ordinary_callback_dispatch_machine / op4)` |
| `O21 (virtual_slot_dispatch_machine / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O9 (virtual_slot_dispatch_machine / op1)` |
| `O33 (ordinary_callback_dispatch_machine / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O25 (ordinary_callback_dispatch_machine / op1)` |
| `O21 (virtual_slot_dispatch_machine / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-8af04566eb6637457723a95036a2b46be008e56104c61acfbd0670166ca3e8c8,op=6) && (true)` | `O9 (virtual_slot_dispatch_machine / op1)` |
| `O33 (ordinary_callback_dispatch_machine / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d430f3d40675d9c8fd1fbe66ac1e91d5864caea2b4ac0ab0a152c4e71376248c,op=4) && (true)` | `O25 (ordinary_callback_dispatch_machine / op1)` |
| `O18 (virtual_slot_dispatch_machine / V3)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O11 (virtual_slot_dispatch_machine / op3)` |
| `O18 (virtual_slot_dispatch_machine / V3)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O11 (virtual_slot_dispatch_machine / op3)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / shared_handler_machine / G0 +0x8 / 8 bytes / operation shared_handler_machine O2 / constant address / original guard C0 `true` | field #4 / virtual_slot_dispatch_machine / G1 +0x8 / 8 bytes (delta +0x0, may; constant address; context C9: true) | virtual_slot_dispatch_machine O1 -> shared_handler_machine O3 | C3 / virtual_slot_dispatch_machine / `callsite(psm-function-sha256-v1-8af04566eb6637457723a95036a2b46be008e56104c61acfbd0670166ca3e8c8,op=6) && (true)` |
| field #0 / local observation / shared_handler_machine / G0 +0x8 / 8 bytes / operation shared_handler_machine O2 / constant address / original guard C0 `true` | field #5 / ordinary_callback_dispatch_machine / G3 +0x8 / 8 bytes (delta +0x0, may; constant address; context C10: true) | ordinary_callback_dispatch_machine O1 -> shared_handler_machine O3 | C4 / ordinary_callback_dispatch_machine / `callsite(psm-function-sha256-v1-d430f3d40675d9c8fd1fbe66ac1e91d5864caea2b4ac0ab0a152c4e71376248c,op=4) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O5 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O5 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C0 | shared_handler_machine / F0 | `true` |
| C9 | C3 | virtual_slot_dispatch_machine / F1 | `callsite(psm-function-sha256-v1-8af04566eb6637457723a95036a2b46be008e56104c61acfbd0670166ca3e8c8,op=6) && (true)` |
| C10 | C0 | shared_handler_machine / F0 | `true` |
| C10 | C4 | ordinary_callback_dispatch_machine / F2 | `callsite(psm-function-sha256-v1-d430f3d40675d9c8fd1fbe66ac1e91d5864caea2b4ac0ab0a152c4e71376248c,op=4) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O16["F1 / V1"]
  O17["F1 / V2"]
  O18["F1 / V3"]
  O19["F1 / V4"]
  O20["F1 / V5"]
  O21["F1 / V6"]
  O22["F1 / V7"]
  O23["F1 / V8"]
  O24["F1 / V9"]
  O30["F2 / V1"]
  O31["F2 / V2"]
  O32["F2 / V3"]
  O33["F2 / V4"]
  O34["F2 / V5"]
  O35["F2 / V6"]
  O5 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O16 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O17
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O19
  O30 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O31
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O21 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O16
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O17
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O17
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O18
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O18
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O19
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O19
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O20
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O20
  O33 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O25| O30
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O31
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O31
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O32
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O32
  O16 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O14| O5
  O16 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O14| O5
  O30 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O5
  O30 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O5
  O21 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O9| O16
  O33 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O25| O30
  O16 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O14| O5
  O30 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O5
  O5 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O19
  O5 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O16 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O17
  O16 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c3 / boundary O10| O17
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O19
  O30 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O26| O31
  O30 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O26| O31
  O5 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O19
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O16 | unspecified | O17 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 13 |
| address expression / delta +0 bytes | address calculation | O30 | unspecified | O31 | unspecified | 2 | `true` | must | 27 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O21 | [0,64) | O16 | [0,64) | - | `true` | must | 9 |
| computed dependency | address calculation | O16 | unspecified | O17 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O22 | unspecified | O17 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O23 | unspecified | O18 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O17 | unspecified | O18 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O18 | unspecified | O19 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O24 | unspecified | O19 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O23 | unspecified | O20 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O19 | unspecified | O20 | unspecified | - | `true` | may | 13 |
| exact bits | exact identity | O33 | [0,64) | O30 | [0,64) | - | `true` | must | 25 |
| computed dependency | address calculation | O30 | unspecified | O31 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O34 | unspecified | O31 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O35 | unspecified | O32 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 27 |
| call argument | call argument transfer | O16 | [0,64) | O5 | [0,64) | 3 | `true` | may | 14 |
| exact bits | call argument transfer | O16 | [0,64) | O5 | [0,64) | 3 | `true` | may | 14 |
| call argument | call argument transfer | O30 | [0,64) | O5 | [0,64) | 4 | `true` | may | 28 |
| exact bits | call argument transfer | O30 | [0,64) | O5 | [0,64) | 4 | `true` | may | 28 |
| same object | exact identity | O21 | [0,64) | O16 | [0,64) | - | `true` | must | 9 |
| same object | exact identity | O33 | [0,64) | O30 | [0,64) | - | `true` | must | 25 |
| same object | call argument transfer | O16 | [0,64) | O5 | [0,64) | 3 | `true` | may | 14 |
| same object | call argument transfer | O30 | [0,64) | O5 | [0,64) | 4 | `true` | may | 28 |
| subobject / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 13 |
| address expression / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O16 | unspecified | O17 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +0 bytes | address calculation | O16 | unspecified | O17 | unspecified | 3 | `callsite(psm-function-sha256-v1-8af04566eb6637457723a95036a2b46be008e56104c61acfbd0670166ca3e8c8,op=6) && (true)` | may | 10 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +0 bytes | address calculation | O30 | unspecified | O31 | unspecified | 2 | `true` | must | 26 |
| address expression / delta +0 bytes | address calculation | O30 | unspecified | O31 | unspecified | 4 | `callsite(psm-function-sha256-v1-d430f3d40675d9c8fd1fbe66ac1e91d5864caea2b4ac0ab0a152c4e71376248c,op=4) && (true)` | may | 26 |
| subobject / delta +8 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 12 |

## Independent machine oracle

### MUST

- Both CALLINDs resolve to the same installed shared handler entry.
- The callback callsite reads one code pointer directly from Task +0x00.
- The virtual callsite separately reads VirtualEntity +0x00 as a data pointer and then reads a code pointer from table +0x08.
- Both call-argument relations bind their own caller receiver occurrence to the same handler RCX entry.

### MAY

- Each immutable image relocation supplies one candidate, while residual runtime targets remain open.
- The shared handler's +0x08 payload observation is reusable through both receiver contexts.

### MUST NOT

- Task.callback is unconditionally classified as a vfptr or table address point.
- The shared handler address proves Task and VirtualEntity have the same nominal type or runtime object.
- The callback slot and virtual table slot are collapsed into one data-memory path.

## Unresolved frontiers

- **call_target_residual_unknown** at `virtual_slot_dispatch_machine/O6` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `ordinary_callback_dispatch_machine/O4` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `virtual_slot_dispatch_machine/O3` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `virtual_slot_dispatch_machine/O5` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `ordinary_callback_dispatch_machine/O3` / G3 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
