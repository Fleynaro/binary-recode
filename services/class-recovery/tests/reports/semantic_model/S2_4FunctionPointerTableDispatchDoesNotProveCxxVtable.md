# S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable

A read-only callback registry has a pointer-at-zero and a code-pointer slot, so it resembles a minimal virtual table. Global DFG and static dispatch analysis must recover the selected callback target and its image provenance while leaving its source-language role unresolved.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S2.4_callback_table_false_positive` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 14 / 22 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 33 / 5 / 25 / 3 |
| Source instructions / exact encodings / observed bytes | 14 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `callback_handler_one` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `callback_registry_consumer` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `callback_handler_zero` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-24ed16dbda419347...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-d92cb3a9c59f6494...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-07c36eddb87ddbb5...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 40 B / 2 / 3 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xd31000 (absolute fallback)` | 24 B | `gdf-machine-data-region-sha256-v1-4f7d96a134211266...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-b627c9c7cc25570e...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd31100 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xd31000 (absolute fallback)` | 8 B | absolute | `ram:0xd31100 (absolute fallback)` | 0 |
| `ram:0xd31100 (absolute fallback)` | 8 B | absolute | `ram:0xd32000 (absolute fallback)` | 0 |
| `ram:0xd31108 (absolute fallback)` | 8 B | absolute | `ram:0xd32100 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `callback_handler_one` at `ram:0xd32100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `callback_registry_consumer` at `ram:0xd30000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `callback_handler_zero` at `ram:0xd32000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F1/O5 | callback_handler_one | `ram:0xd32100` | 3 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F1/O1 | F1/O5 | `ram:0xd31000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:32ca2d0d3a73...` | absolute relocation |
| F1/O3 | F1/O5 | `ram:0xd31108` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:9fae86e5c8a3...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F1/O5"])
  STATIC_FLOW_0_11["callback_registry_consumer/O1 / LOAD"]
  STATIC_FLOW_0_12["callback_registry_consumer/O2 / INT_ADD"]
  STATIC_FLOW_0_11 -->|SSA dependency / must| STATIC_FLOW_0_12
  STATIC_FLOW_0_12["callback_registry_consumer/O2 / INT_ADD"]
  STATIC_FLOW_0_13["callback_registry_consumer/O3 / LOAD"]
  STATIC_FLOW_0_12 -->|SSA dependency / must| STATIC_FLOW_0_13
  STATIC_FLOW_0_13["callback_registry_consumer/O3 / LOAD"]
  STATIC_FLOW_0_15["callback_registry_consumer/O5 / CALLIND"]
  STATIC_FLOW_0_13 -->|indirect target / must| STATIC_FLOW_0_15
  STATIC_READ_0_0["ram:0xd31000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_11
  STATIC_READ_0_1["ram:0xd31108 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_13
  STATIC_TARGET_0_0(["ram:0xd32100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function callback_registry_consumer

Entry: `ram:0xd30000`; graph revision: 1; operations: 6; values: 8.

### Independent source-model oracle

```c
struct fx_FakeVptr {
    unsigned long long callback_table; // +0x00
    unsigned long long checksum;       // +0x08
    unsigned long long generation;     // +0x10
};
struct fx_CallbackTable {
    unsigned long long callback0; // +0x00
    unsigned long long callback1; // +0x08
};
typedef unsigned long long (*fx_Callback)(void *context);
static const fx_FakeVptr REGISTRY = {0xD31100, 0x1122334455667788, 0x8877665544332211};
static const fx_CallbackTable CALLBACKS = {0xD32000, 0xD32100};
unsigned long long fx_use_callback_table(fx_FakeVptr *p) {
    fx_CallbackTable *table = (fx_CallbackTable *)p->callback_table;
    fx_Callback callback = (fx_Callback)table->callback1;
    return callback(p); // opaque callback context, not a proven C++ this pointer
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd30000 | 0 | LOAD | unique:0xd30100:8 | const:0x1:8, const:0xd31000:8 |
| ram:0xd30001 | 0 | INT_ADD | unique:0xd30108:8 | unique:0xd30100:8, const:0x8:8 |
| ram:0xd30002 | 0 | LOAD | unique:0xd30110:8 | const:0x1:8, unique:0xd30108:8 |
| ram:0xd30003 | 0 | COPY | register:0x8:8 | const:0xd31000:8 |
| ram:0xd30004 | 0 | CALLIND | - | unique:0xd30110:8 |
| ram:0xd30005 | 0 | RETURN | - | const:0x0:8 |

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

## Function callback_handler_zero

Entry: `ram:0xd32000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_callback0(void *context) {
    return ((fx_FakeVptr *)context)->checksum;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd32000 | 0 | INT_ADD | unique:0xd32100:8 | register:0x8:8, const:0x8:8 |
| ram:0xd32001 | 0 | LOAD | unique:0xd32108:8 | const:0x1:8, unique:0xd32100:8 |
| ram:0xd32002 | 0 | COPY | register:0x0:8 | unique:0xd32108:8 |
| ram:0xd32003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 8 | no |

## Function callback_handler_one

Entry: `ram:0xd32100`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_callback1(void *context) {
    return ((fx_FakeVptr *)context)->generation;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd32100 | 0 | INT_ADD | unique:0xd32200:8 | register:0x8:8, const:0x10:8 |
| ram:0xd32101 | 0 | LOAD | unique:0xd32208:8 | const:0x1:8, unique:0xd32200:8 |
| ram:0xd32102 | 0 | COPY | register:0x0:8 | unique:0xd32208:8 |
| ram:0xd32103 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O20 (F1/V4), O22 (F1/V6) |
| 2 | O30 (F2/V2), O31 (F2/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O20, O22 | `copy.same-width.bits.v1` |
| 2 | O30, O31 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O4 / delta 0 |
| G2 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/8B / R | F0 |
| S1 | G1 | 2 | yes | +0x0/8B / R / data pointer<br>+0x10/8B / R | F1, F4 |
| S2 | G2 | 1 | yes | +0x8/8B / R / code pointer | F2 |
| S3 | G3 | 1 | yes | +0x8/8B / R | F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0xd31000 | - | must |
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
| `O7 (callback_handler_one / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (callback_handler_one / op2)` |
| `O7 (callback_handler_one / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (callback_handler_one / op2)` |
| `O4 (callback_handler_one / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (callback_handler_one / op2)` |
| `O4 (callback_handler_one / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (callback_handler_one / op2)` |
| `O17 (callback_registry_consumer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (callback_registry_consumer / op3)` |
| `O17 (callback_registry_consumer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (callback_registry_consumer / op3)` |
| `O18 (callback_registry_consumer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (callback_registry_consumer / op3)` |
| `O18 (callback_registry_consumer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (callback_registry_consumer / op3)` |
| `O32 (callback_handler_zero / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O26 (callback_handler_zero / op2)` |
| `O32 (callback_handler_zero / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O26 (callback_handler_zero / op2)` |
| `O29 (callback_handler_zero / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O26 (callback_handler_zero / op2)` |
| `O29 (callback_handler_zero / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O26 (callback_handler_zero / op2)` |
| `O4 (callback_handler_one / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (callback_handler_one / op2)` |
| `O18 (callback_registry_consumer / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (callback_registry_consumer / op3)` |
| `O19 (callback_registry_consumer / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O15 (callback_registry_consumer / op5)` |
| `O29 (callback_handler_zero / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O26 (callback_handler_zero / op2)` |
| `O20 (callback_registry_consumer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-860475e5762562e05cfaa296e198a9e329c5d7f1cc8ef3d436a24953256ca90b,op=5) && (true)` | `O15 (callback_registry_consumer / op5)` |
| `O7 (callback_handler_one / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (callback_handler_one / op2)` |
| `O17 (callback_registry_consumer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (callback_registry_consumer / op3)` |
| `O32 (callback_handler_zero / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O26 (callback_handler_zero / op2)` |
| `O22 (callback_registry_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-860475e5762562e05cfaa296e198a9e329c5d7f1cc8ef3d436a24953256ca90b,op=5) && (true)` | `O14 (callback_registry_consumer / op4)` |
| `O20 (callback_registry_consumer / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-860475e5762562e05cfaa296e198a9e329c5d7f1cc8ef3d436a24953256ca90b,op=5) && (true)` | `O15 (callback_registry_consumer / op5)` |
| `O22 (callback_registry_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-860475e5762562e05cfaa296e198a9e329c5d7f1cc8ef3d436a24953256ca90b,op=5) && (true)` | `O14 (callback_registry_consumer / op4)` |
| `O17 (callback_registry_consumer / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O11 (callback_registry_consumer / op1)` |
| `O17 (callback_registry_consumer / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O11 (callback_registry_consumer / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / callback_handler_one / G0 +0x10 / 8 bytes / operation callback_handler_one O2 / constant address / original guard C0 `true` | field #4 / callback_registry_consumer / G1 +0x10 / 8 bytes (delta +0x0, may; constant address; context C7: true) | callback_registry_consumer O4 -> callback_handler_one O4 | C3 / callback_registry_consumer / `callsite(psm-function-sha256-v1-860475e5762562e05cfaa296e198a9e329c5d7f1cc8ef3d436a24953256ca90b,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O7 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C7 | C0 | callback_handler_one / F0 | `true` |
| C7 | C3 | callback_registry_consumer / F1 | `callsite(psm-function-sha256-v1-860475e5762562e05cfaa296e198a9e329c5d7f1cc8ef3d436a24953256ca90b,op=5) && (true)` |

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
  O29["F2 / V1"]
  O30["F2 / V2"]
  O31["F2 / V3"]
  O32["F2 / V4"]
  O33["F2 / V5"]
  O34["F2 / V6"]
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O18
  O32 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O26| O29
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
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O29
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O29
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O30
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O30
  O30 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27| O31
  O20 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O15| O7
  O20 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O15| O7
  O22 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O14| O20
  O20 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O15| O7
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O18
  O32 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O26| O29
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O18
  O32 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O29
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O18
  O32 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O29
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 13 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O29 | unspecified | 2 | `true` | must | 26 |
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
| computed dependency | address calculation | O32 | unspecified | O29 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O33 | unspecified | O29 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O34 | unspecified | O30 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O29 | unspecified | O30 | unspecified | - | `true` | may | 26 |
| exact bits | exact identity | O30 | [0,64) | O31 | [0,64) | - | `true` | must | 27 |
| call argument | call argument transfer | O20 | [0,64) | O7 | [0,64) | 3 | `true` | may | 15 |
| exact bits | call argument transfer | O20 | [0,64) | O7 | [0,64) | 3 | `true` | may | 15 |
| same object | exact identity | O22 | [0,64) | O20 | [0,64) | - | `true` | must | 14 |
| same object | call argument transfer | O20 | [0,64) | O7 | [0,64) | 3 | `true` | may | 15 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 13 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O29 | unspecified | 2 | `true` | must | 26 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O29 | unspecified | 2 | `true` | must | 25 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O18 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O29 | unspecified | 2 | `true` | must | 25 |

## Independent machine oracle

### MUST

- The registry's +0x00 data relocation points to a two-entry callback table; the selected +0x08 slot relocation resolves to callback_handler_one.
- The CALLIND target has must code-pointer use evidence and an exact read-only image path.

### MAY

- callback_handler_one is an image-backed candidate, while residual unknown remains open for runtime changes.

### MUST NOT

- A compiler-generated C++ vtable, polymorphic inheritance, or a virtual destructor is inferred from the table shape alone.
- The unselected callback_table[0] entry is an alternative target for this +0x08 CALLIND.

## Unresolved frontiers

- **call_target_residual_unknown** at `callback_registry_consumer/O5` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `callback_registry_consumer/O1` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `callback_registry_consumer/O3` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
