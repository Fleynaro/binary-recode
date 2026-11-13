# GuardedSharedCalleeCallsiteMemoryRoutesRemainDistinct

Mutually exclusive caller branches invoke the same relay and writer, which stores the same discriminator value on both routes. After the join, one load and FLOAT_ADD use must retain two separate guarded routes back to the writer value.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-shared-callee-memory-routes-v1` |
| Global DFG target epoch | 6 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 24 / 35 |
| Symbolic implicit-entry ports | 3 |
| Memory accesses / transparent queries | 5 / 5 |
| Current memory-state facts | 3 |
| Call input / return queries | 6 / 2 |
| Relations / fields / type uses / frontiers | 72 / 11 / 69 / 3 |
| Source instructions / exact encodings / observed bytes | 9 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_shared_writer_leaf` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `guarded_shared_writer_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `guarded_shared_writer_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_shared_writer_leaf` at `ram:0x81f000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_shared_writer_relay` at `ram:0x81e800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_shared_writer_caller` at `ram:0x81e000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guarded_shared_writer_caller

Entry: `ram:0x81e000`; graph revision: 3; operations: 17; values: 24.

### Independent source-model oracle

```c
struct GuardedRecord { unsigned int type; unsigned int padding; unsigned int payload; unsigned int auxiliary; };
float read_after_either(GuardedRecord *p, unsigned int salt) {
    if (p->type == 1) relay_update(p, salt); else relay_update(p, salt);
    // The fixture retains a payload LOAD to inspect a separate memory range.
    (void)p->payload;
    union { unsigned int bits; float value; } type_as_float;
    type_as_float.bits = p->type;
    return type_as_float.value + 1.0f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81e000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x81e000 | 1 | INT_ADD | unique:0x81e100:8 | register:0x38:8, const:0x4:8 |
| ram:0x81e000 | 2 | LOAD | unique:0x81e108:4 | const:0x1:8, unique:0x81e100:8 |
| ram:0x81e000 | 3 | INT_EQUAL | unique:0x81e10c:1 | unique:0x81e108:4, const:0x1:4 |
| ram:0x81e000 | 4 | CBRANCH | - | const:0x81e004:8, unique:0x81e10c:1 |
| ram:0x81e001 | 0 | CALL | - | const:0x81e800:8 |
| ram:0x81e002 | 0 | BRANCH | - | const:0x81e008:8 |
| ram:0x81e004 | 0 | CALL | - | const:0x81e800:8 |
| ram:0x81e005 | 0 | BRANCH | - | const:0x81e008:8 |
| ram:0x81e008 | 0 | INT_ADD | unique:0x81e110:8 | register:0x38:8, const:0x10:8 |
| ram:0x81e008 | 1 | LOAD | unique:0x81e118:4 | const:0x1:8, unique:0x81e110:8 |
| ram:0x81e008 | 2 | COPY | register:0x0:4 | unique:0x81e118:4 |
| ram:0x81e008 | 3 | INT_ADD | unique:0x81e120:8 | register:0x38:8, const:0x4:8 |
| ram:0x81e008 | 4 | LOAD | unique:0x81e128:4 | const:0x1:8, unique:0x81e120:8 |
| ram:0x81e008 | 5 | FLOAT_ADD | unique:0x81e12c:4 | unique:0x81e128:4, const:0x3f800000:4 |
| ram:0x81e008 | 6 | COPY | register:0x0:4 | unique:0x81e12c:4 |
| ram:0x81e008 | 7 | RETURN | - | const:0x0:8 |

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
  B_F0_1 -->|e2 / guarded| B_F0_4
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_3
  B_F0_3 -->|e5 / unconditional| B_F0_6
  B_F0_4 -->|e6 / unconditional| B_F0_5
  B_F0_5 -->|e7 / unconditional| B_F0_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `value:v5[unique:8511752:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v5[unique:8511752:4] != const:1:4` | no |
| 4 | 2 | 3 | `true` | no |
| 5 | 3 | 6 | `true` | no |
| 6 | 4 | 5 | `true` | no |
| 7 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 4 | no |
| 2 | 11 | 4 bytes | read | 16 | yes |
| 3 | 14 | 4 bytes | read | 4 | yes |

## Function guarded_shared_writer_relay

Entry: `ram:0x81e800`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
void relay_update(GuardedRecord *p, unsigned int salt) { update_type(p, salt); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81e800 | 0 | CALL | - | const:0x81f000:8 |
| ram:0x81e801 | 0 | RETURN | - | const:0x0:8 |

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

## Function guarded_shared_writer_leaf

Entry: `ram:0x81f000`; graph revision: 1; operations: 5; values: 9.

### Independent source-model oracle

```c
void update_type(GuardedRecord *p, unsigned int salt) { p->type = 2; p->auxiliary = salt; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81f000 | 0 | INT_ADD | unique:0x81f100:8 | register:0x8:8, const:0x4:8 |
| ram:0x81f000 | 1 | STORE | - | const:0x1:8, unique:0x81f100:8, const:0x2:4 |
| ram:0x81f000 | 2 | INT_ADD | unique:0x81f108:8 | register:0x8:8, const:0x18:8 |
| ram:0x81f000 | 3 | STORE | - | const:0x1:8, unique:0x81f108:8, register:0x10:4 |
| ram:0x81f000 | 4 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 4 | no |
| 2 | 4 | 4 bytes | write | 24 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O37 (F2/V3), O48 (F2/V14) |
| 1 | O42 (F2/V8), O43 (F2/V9) |
| 2 | O46 (F2/V12), O47 (F2/V13) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O37, O48 | `copy.same-width.bits.v1` |
| 1 | O42, O43 | `copy.same-width.bits.v1` |
| 2 | O45, O46, O47 | `copy.same-width.bits.v1`, `float.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 4 | 4 bytes | whole access |  | write | floating point (32 bits, may, C6: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4))<br/>floating point (32 bits, may, C7: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)) | `true` | must | machine observation |
| G0 | 24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | write | floating point (32 bits, may, C6: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4))<br/>floating point (32 bits, may, C7: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)) | `value:v5[unique:8511752:4] != const:1:4` | may | prior row #5 / original machine field #0 / source guard context C0 `true` via call O6 / actual O3 / delta 0 |
| G1 | 4 | 4 bytes | whole access |  | write | floating point (32 bits, may, C6: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4))<br/>floating point (32 bits, may, C7: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)) | `value:v5[unique:8511752:4] == const:1:4` | may | prior row #5 / original machine field #0 / source guard context C0 `true` via call O8 / actual O3 / delta 0 |
| G1 | 24 | 4 bytes | whole access |  | write | unknown (no typed use) | `value:v5[unique:8511752:4] != const:1:4` | may | prior row #6 / original machine field #1 / source guard context C0 `true` via call O6 / actual O3 / delta 0 |
| G1 | 24 | 4 bytes | whole access |  | write | unknown (no typed use) | `value:v5[unique:8511752:4] == const:1:4` | may | prior row #6 / original machine field #1 / source guard context C0 `true` via call O8 / actual O3 / delta 0 |
| G2 | 4 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | must | machine observation |
| G9 | 4 | 4 bytes | whole access |  | write | floating point (32 bits, may, C6: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4))<br/>floating point (32 bits, may, C7: callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O1 / actual O9223372036854775867 / delta 0 |
| G9 | 24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C0 `true` via call O1 / actual O9223372036854775867 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G9 | 2 | yes | +0x4/4B / W / floating point<br>+0x18/4B / W | F0, F1, F5, F6 |
| S1 | G1 | 2 | yes | +0x4/4B / RW / integer, floating point<br>+0x18/4B / W | F2, F7, F8, F9, F10 |
| S2 | G2 | 2 | yes | +0x4/4B / R / floating point<br>+0x10/4B / R | F3, F4 |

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
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G2 | +0x4 / 4 bytes | `O31 (guarded_shared_writer_caller / op14)` | must value `0x2` | `O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] == const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] == const:1:4))`<br>`O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] != const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] != const:1:4))` | C15 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | yes |
| G2 | +0x4 / 4 bytes | `O28 (guarded_shared_writer_caller / op11)` | must value `0x2` | `O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] == const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] == const:1:4))`<br>`O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] != const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] != const:1:4))` | C16 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | yes |
| G2 | +0x4 / 4 bytes | `O31 (guarded_shared_writer_caller / op14)` | must value `0x2` | `O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] == const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] == const:1:4))`<br>`O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] != const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] != const:1:4))`<br>`O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] == const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] == const:1:4))`<br>`O1 (guarded_shared_writer_leaf / op2)` = `O10 (guarded_shared_writer_leaf / V6)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x2`) / must / guard `((true && value:v5[unique:slot1:4] != const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] != const:1:4))` | C16 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O25 (guarded_shared_writer_caller / op8)` | `(true && value:v5[unique:slot1:4] == const:1:4)` | C20 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R39: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O23 (guarded_shared_writer_caller / op6)` | `(true && value:v5[unique:slot1:4] != const:1:4)` | C22 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R35: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |
| `O28 (guarded_shared_writer_caller / op11)` | `O1 (guarded_shared_writer_leaf / op2)` | `O25 (guarded_shared_writer_caller / op8)` | `(true && value:v5[unique:slot1:4] == const:1:4)` | C20 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R39: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O28 (guarded_shared_writer_caller / op11)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |
| `O28 (guarded_shared_writer_caller / op11)` | `O1 (guarded_shared_writer_leaf / op2)` | `O23 (guarded_shared_writer_caller / op6)` | `(true && value:v5[unique:slot1:4] != const:1:4)` | C22 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R35: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O28 (guarded_shared_writer_caller / op11)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O25 (guarded_shared_writer_caller / op8)` | `(true && value:v5[unique:slot1:4] == const:1:4)` | C20 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R39: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O23 (guarded_shared_writer_caller / op6)` | `(true && value:v5[unique:slot1:4] != const:1:4)` | C22 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R35: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O25 (guarded_shared_writer_caller / op8)` | `(true && value:v5[unique:slot1:4] == const:1:4)` | C20 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R39: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O23 (guarded_shared_writer_caller / op6)` | `(true && value:v5[unique:slot1:4] != const:1:4)` | C22 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (true)` | A0.P0 left: G1 +0x4/4B via object root O48 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R35: `O37 (guarded_shared_writer_caller / V3)` &rarr; `O59 (guarded_shared_writer_relay / V9223372036854775867)` / may | yes | yes |
| `O31 (guarded_shared_writer_caller / op14)` | `O1 (guarded_shared_writer_leaf / op2)` | `O14 (guarded_shared_writer_relay / op1)` | `true` | C21 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R31: `O59 (guarded_shared_writer_relay / V9223372036854775867)` &rarr; `O7 (guarded_shared_writer_leaf / V3)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_shared_writer_leaf / op2)` |
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_shared_writer_leaf / op2)` |
| `O5 (guarded_shared_writer_leaf / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_shared_writer_leaf / op2)` |
| `O5 (guarded_shared_writer_leaf / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_shared_writer_leaf / op2)` |
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (guarded_shared_writer_leaf / op4)` |
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (guarded_shared_writer_leaf / op4)` |
| `O6 (guarded_shared_writer_leaf / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (guarded_shared_writer_leaf / op4)` |
| `O6 (guarded_shared_writer_leaf / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (guarded_shared_writer_leaf / op4)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O20 (guarded_shared_writer_caller / op3)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O20 (guarded_shared_writer_caller / op3)` |
| `O38 (guarded_shared_writer_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O20 (guarded_shared_writer_caller / op3)` |
| `O38 (guarded_shared_writer_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O20 (guarded_shared_writer_caller / op3)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O28 (guarded_shared_writer_caller / op11)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O28 (guarded_shared_writer_caller / op11)` |
| `O41 (guarded_shared_writer_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O28 (guarded_shared_writer_caller / op11)` |
| `O41 (guarded_shared_writer_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O28 (guarded_shared_writer_caller / op11)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O31 (guarded_shared_writer_caller / op14)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O31 (guarded_shared_writer_caller / op14)` |
| `O44 (guarded_shared_writer_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O31 (guarded_shared_writer_caller / op14)` |
| `O44 (guarded_shared_writer_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O31 (guarded_shared_writer_caller / op14)` |
| `O40 (guarded_shared_writer_caller / V6)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O21 (guarded_shared_writer_caller / op4)` |
| `O39 (guarded_shared_writer_caller / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O21 (guarded_shared_writer_caller / op4)` |
| `O40 (guarded_shared_writer_caller / V6)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O22 (guarded_shared_writer_caller / op5)` |
| `O46 (guarded_shared_writer_caller / V12)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O32 (guarded_shared_writer_caller / op15)` |
| `O45 (guarded_shared_writer_caller / V11)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O32 (guarded_shared_writer_caller / op15)` |
| `O5 (guarded_shared_writer_leaf / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (guarded_shared_writer_leaf / op2)` |
| `O6 (guarded_shared_writer_leaf / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O3 (guarded_shared_writer_leaf / op4)` |
| `O16 (guarded_shared_writer_relay / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O14 (guarded_shared_writer_relay / op1)` |
| `O38 (guarded_shared_writer_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O20 (guarded_shared_writer_caller / op3)` |
| `O41 (guarded_shared_writer_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O28 (guarded_shared_writer_caller / op11)` |
| `O44 (guarded_shared_writer_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O31 (guarded_shared_writer_caller / op14)` |
| `O53 (guarded_shared_writer_caller / V19)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23 (guarded_shared_writer_caller / op6)` |
| `O53 (guarded_shared_writer_caller / V19)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25 (guarded_shared_writer_caller / op8)` |
| `O59 (guarded_shared_writer_relay / V9223372036854775867)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | `O14 (guarded_shared_writer_relay / op1)` |
| `O37 (guarded_shared_writer_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (guarded_shared_writer_caller / op1)` |
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (guarded_shared_writer_leaf / op2)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O20 (guarded_shared_writer_caller / op3)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O28 (guarded_shared_writer_caller / op11)` |
| `O37 (guarded_shared_writer_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O23 (guarded_shared_writer_caller / op6)` |
| `O37 (guarded_shared_writer_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O25 (guarded_shared_writer_caller / op8)` |
| `O59 (guarded_shared_writer_relay / V9223372036854775867)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O23 (guarded_shared_writer_caller / op6)` |
| `O59 (guarded_shared_writer_relay / V9223372036854775867)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O25 (guarded_shared_writer_caller / op8)` |
| `O59 (guarded_shared_writer_relay / V9223372036854775867)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | `O14 (guarded_shared_writer_relay / op1)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O18 (guarded_shared_writer_caller / op1)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O18 (guarded_shared_writer_caller / op1)` |
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | `O14 (guarded_shared_writer_relay / op1)` |
| `O37 (guarded_shared_writer_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O23 (guarded_shared_writer_caller / op6)` |
| `O37 (guarded_shared_writer_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O25 (guarded_shared_writer_caller / op8)` |
| `O5 (guarded_shared_writer_leaf / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (guarded_shared_writer_leaf / op2)` |
| `O6 (guarded_shared_writer_leaf / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O3 (guarded_shared_writer_leaf / op4)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O18 (guarded_shared_writer_caller / op1)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O18 (guarded_shared_writer_caller / op1)` |
| `O47 (guarded_shared_writer_caller / V13)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O33 (guarded_shared_writer_caller / op16)` |
| `O5 (guarded_shared_writer_leaf / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | `O0 (guarded_shared_writer_leaf / op1)` |
| `O6 (guarded_shared_writer_leaf / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | `O2 (guarded_shared_writer_leaf / op3)` |
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | `O0 (guarded_shared_writer_leaf / op1)` |
| `O38 (guarded_shared_writer_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O19 (guarded_shared_writer_caller / op2)` |
| `O38 (guarded_shared_writer_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O19 (guarded_shared_writer_caller / op2)` |
| `O41 (guarded_shared_writer_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O27 (guarded_shared_writer_caller / op10)` |
| `O44 (guarded_shared_writer_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O30 (guarded_shared_writer_caller / op13)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O27 (guarded_shared_writer_caller / op10)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O30 (guarded_shared_writer_caller / op13)` |
| `O7 (guarded_shared_writer_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | `O0 (guarded_shared_writer_leaf / op1)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O19 (guarded_shared_writer_caller / op2)` |
| `O48 (guarded_shared_writer_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O19 (guarded_shared_writer_caller / op2)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O27 (guarded_shared_writer_caller / op10)` |
| `O55 (guarded_shared_writer_caller / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `((true && value:v5[unique:slot1:4] != const:1:4) &#124;&#124; (true && value:v5[unique:slot1:4] == const:1:4))` | `O30 (guarded_shared_writer_caller / op13)` |
| `O10 (guarded_shared_writer_leaf / V6)` | floating point | 32 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | `O31 (guarded_shared_writer_caller / op14)` |
| `O10 (guarded_shared_writer_leaf / V6)` | floating point | 32 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | `O31 (guarded_shared_writer_caller / op14)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / guarded_shared_writer_leaf / G0 +0x4 / 4 bytes / operation guarded_shared_writer_leaf O2 / constant address / original guard C0 `true` | field #5 / guarded_shared_writer_relay / G9 +0x4 / 4 bytes (delta +0x0, may; constant address; context C17: true) | guarded_shared_writer_relay O9223372036854775867 -> guarded_shared_writer_leaf O3 | C5 / guarded_shared_writer_relay / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` |
| field #1 / local observation / guarded_shared_writer_leaf / G0 +0x18 / 4 bytes / operation guarded_shared_writer_leaf O4 / constant address / original guard C0 `true` | field #6 / guarded_shared_writer_relay / G9 +0x18 / 4 bytes (delta +0x0, may; constant address; context C17: true) | guarded_shared_writer_relay O9223372036854775867 -> guarded_shared_writer_leaf O3 | C5 / guarded_shared_writer_relay / `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` |
| field #5 / immediate parent #0 / guarded_shared_writer_relay / G9 +0x4 / 4 bytes / operation guarded_shared_writer_leaf O2 / constant address / original guard C0 `true` | field #7 / guarded_shared_writer_caller / G1 +0x4 / 4 bytes (delta +0x0, may; constant address; context C18: value:v5[unique:8511752:4] != const:1:4) | guarded_shared_writer_caller O3 -> guarded_shared_writer_relay O9223372036854775867 | C6 / guarded_shared_writer_caller / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` |
| field #5 / immediate parent #0 / guarded_shared_writer_relay / G9 +0x4 / 4 bytes / operation guarded_shared_writer_leaf O2 / constant address / original guard C0 `true` | field #8 / guarded_shared_writer_caller / G1 +0x4 / 4 bytes (delta +0x0, may; constant address; context C19: value:v5[unique:8511752:4] == const:1:4) | guarded_shared_writer_caller O3 -> guarded_shared_writer_relay O9223372036854775867 | C7 / guarded_shared_writer_caller / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` |
| field #6 / immediate parent #1 / guarded_shared_writer_relay / G9 +0x18 / 4 bytes / operation guarded_shared_writer_leaf O4 / constant address / original guard C0 `true` | field #9 / guarded_shared_writer_caller / G1 +0x18 / 4 bytes (delta +0x0, may; constant address; context C18: value:v5[unique:8511752:4] != const:1:4) | guarded_shared_writer_caller O3 -> guarded_shared_writer_relay O9223372036854775867 | C6 / guarded_shared_writer_caller / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` |
| field #6 / immediate parent #1 / guarded_shared_writer_relay / G9 +0x18 / 4 bytes / operation guarded_shared_writer_leaf O4 / constant address / original guard C0 `true` | field #10 / guarded_shared_writer_caller / G1 +0x18 / 4 bytes (delta +0x0, may; constant address; context C19: value:v5[unique:8511752:4] == const:1:4) | guarded_shared_writer_caller O3 -> guarded_shared_writer_relay O9223372036854775867 | C7 / guarded_shared_writer_caller / `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C2 | 1 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C5 | 0 | yes | F1 | O7 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F2 | O39 | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C7 | 0 | yes | F2 | O39 | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C11 | 0 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C11 | 1 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C12 | 0 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C12 | 1 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C12 | 1 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C12 | 2 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C12 | 2 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C12 | 3 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C13 | 0 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C13 | 1 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C14 | 0 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C14 | 1 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C14 | 1 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C14 | 2 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C14 | 2 | yes | F2 | - | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C14 | 3 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C15 | 0 | yes | F2 | O48 | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C15 | 1 | yes | F2 | O48 | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C16 | 0 | yes | F2 | O55 | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |
| C16 | 1 | yes | F2 | O55 | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C20 | 0 | yes | F2 | O39 | B1 | e2 | `==` | O39 (32) | O51 (32) | O21 | may |
| C21 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |
| C22 | 0 | yes | F2 | O39 | B1 | e3 | `!=` | O39 (32) | O51 (32) | O21 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C17 | C0 | guarded_shared_writer_leaf / F0 | `true` |
| C17 | C5 | guarded_shared_writer_relay / F1 | `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` |
| C18 | C6 | guarded_shared_writer_caller / F2 | `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` |
| C18 | C17 | function-neutral | `projected F1 AND(context#5, context#0)` |
| C19 | C7 | guarded_shared_writer_caller / F2 | `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` |
| C19 | C17 | function-neutral | `projected F1 AND(context#5, context#0)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O59 | F1 | `register:0x8:8` |
| O60 | F1 | `register:0x10:4` |
| O61 | F2 | `register:0x10:4` |
```mermaid
flowchart LR
  O5["F0 / V1"]
  O6["F0 / V2"]
  O7["F0 / V3"]
  O8["F0 / V4"]
  O10["F0 / V6"]
  O11["F0 / V7"]
  O12["F0 / V8"]
  O35["F2 / V1"]
  O36["F2 / V2"]
  O37["F2 / V3"]
  O38["F2 / V4"]
  O39["F2 / V5"]
  O40["F2 / V6"]
  O41["F2 / V7"]
  O42["F2 / V8"]
  O43["F2 / V9"]
  O44["F2 / V10"]
  O45["F2 / V11"]
  O46["F2 / V12"]
  O47["F2 / V13"]
  O48["F2 / V14"]
  O49["F2 / V15"]
  O50["F2 / V16"]
  O51["F2 / V17"]
  O55["F2 / V21"]
  O56["F2 / V22"]
  O57["F2 / V23"]
  O59["F1 / implicit input register:0x8:8"]
  O60["F1 / implicit input register:0x10:4"]
  O61["F2 / implicit input register:0x10:4"]
  O7 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O7 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O6
  O48 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O38
  O55 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O41
  O55 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O44
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O6
  O48 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O18| O37
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O38
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O38
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O39
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O39
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O21| O40
  O51 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O21| O40
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O41
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O41
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O42
  O41 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O42
  O42 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O29| O43
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O44
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O44
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O45
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O45
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O46
  O45 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O32| O46
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O46
  O46 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O33| O47
  O35 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O55| O55
  O36 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O55| O55
  O59 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O14| O7
  O59 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O14| O7
  O60 -.->|call argument / call argument transfer / 0..32 to 0..32 / c5 / boundary O14| O12
  O60 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c5 / boundary O14| O12
  O37 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O23| O59
  O37 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O23| O59
  O61 -.->|call argument / call argument transfer / 0..32 to 0..32 / c6 / boundary O23| O60
  O61 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c6 / boundary O23| O60
  O37 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O25| O59
  O37 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O25| O59
  O61 -.->|call argument / call argument transfer / 0..32 to 0..32 / c7 / boundary O25| O60
  O61 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c7 / boundary O25| O60
  O48 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O18| O37
  O59 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O14| O7
  O37 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O23| O59
  O37 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O25| O59
  O7 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O7 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O6
  O48 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O38
  O55 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O41
  O55 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O44
  O7 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O7 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O5
  O7 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O6
  O7 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O2| O6
  O48 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O38
  O48 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O19| O38
  O48 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O19| O38
  O55 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c12 / boundary O27| O41
  O55 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c14 / boundary O30| O44
  O7 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O7 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O5
  O7 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O6
  O7 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O2| O6
  O48 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O38
  O48 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O19| O38
  O48 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O19| O38
  O55 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c12 / boundary O27| O41
  O55 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c14 / boundary O30| O44
  O10 -.->|exact bits / memory load / 0..32 to 0..32 / c7 / boundary O31| O45
  O10 -.->|exact bits / memory load / 0..32 to 0..32 / c6 / boundary O31| O45
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +4 bytes | address calculation | O7 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +24 bytes | address calculation | O7 | unspecified | O6 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 1 | `true` | must | 20 |
| address expression / delta +16 bytes | address calculation | O55 | unspecified | O41 | unspecified | 2 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 28 |
| address expression / delta +4 bytes | address calculation | O55 | unspecified | O44 | unspecified | 2 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 31 |
| computed dependency | address calculation | O7 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O48 | [0,64) | O37 | [0,64) | - | `true` | must | 18 |
| computed dependency | address calculation | O48 | unspecified | O38 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O49 | unspecified | O38 | unspecified | - | `true` | may | 19 |
| computed dependency | memory load | O50 | unspecified | O39 | unspecified | - | `true` | may | 20 |
| computed dependency | memory load | O38 | unspecified | O39 | unspecified | - | `true` | may | 20 |
| computed dependency | computed | O39 | unspecified | O40 | unspecified | - | `true` | may | 21 |
| computed dependency | computed | O51 | unspecified | O40 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O55 | unspecified | O41 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O56 | unspecified | O41 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O50 | unspecified | O42 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O41 | unspecified | O42 | unspecified | - | `true` | may | 28 |
| exact bits | exact identity | O42 | [0,32) | O43 | [0,32) | - | `true` | must | 29 |
| computed dependency | address calculation | O55 | unspecified | O44 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O49 | unspecified | O44 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O50 | unspecified | O45 | unspecified | - | `true` | may | 31 |
| computed dependency | memory load | O44 | unspecified | O45 | unspecified | - | `true` | may | 31 |
| computed dependency | computed | O45 | unspecified | O46 | unspecified | - | `true` | may | 32 |
| semantic quantity | computed | O45 | unspecified | O46 | unspecified | - | `true` | hypothesis | 32 |
| computed dependency | computed | O57 | unspecified | O46 | unspecified | - | `true` | may | 32 |
| exact bits | exact identity | O46 | [0,32) | O47 | [0,32) | - | `true` | must | 33 |
| PHI alternative | PHI alternative | O35 | unspecified | O55 | unspecified | 3 | `true` | may | 55 |
| PHI alternative | PHI alternative | O36 | unspecified | O55 | unspecified | 4 | `true` | may | 55 |
| call argument | call argument transfer | O59 | [0,64) | O7 | [0,64) | 5 | `true` | may | 14 |
| exact bits | call argument transfer | O59 | [0,64) | O7 | [0,64) | 5 | `true` | may | 14 |
| call argument | call argument transfer | O60 | [0,32) | O12 | [0,32) | 5 | `true` | may | 14 |
| exact bits | call argument transfer | O60 | [0,32) | O12 | [0,32) | 5 | `true` | may | 14 |
| call argument | call argument transfer | O37 | [0,64) | O59 | [0,64) | 6 | `value:v5[unique:slot1:4] != const:1:4` | may | 23 |
| exact bits | call argument transfer | O37 | [0,64) | O59 | [0,64) | 6 | `value:v5[unique:slot1:4] != const:1:4` | may | 23 |
| call argument | call argument transfer | O61 | [0,32) | O60 | [0,32) | 6 | `value:v5[unique:slot1:4] != const:1:4` | may | 23 |
| exact bits | call argument transfer | O61 | [0,32) | O60 | [0,32) | 6 | `value:v5[unique:slot1:4] != const:1:4` | may | 23 |
| call argument | call argument transfer | O37 | [0,64) | O59 | [0,64) | 7 | `value:v5[unique:slot1:4] == const:1:4` | may | 25 |
| exact bits | call argument transfer | O37 | [0,64) | O59 | [0,64) | 7 | `value:v5[unique:slot1:4] == const:1:4` | may | 25 |
| call argument | call argument transfer | O61 | [0,32) | O60 | [0,32) | 7 | `value:v5[unique:slot1:4] == const:1:4` | may | 25 |
| exact bits | call argument transfer | O61 | [0,32) | O60 | [0,32) | 7 | `value:v5[unique:slot1:4] == const:1:4` | may | 25 |
| same object | exact identity | O48 | [0,64) | O37 | [0,64) | - | `true` | must | 18 |
| same object | call argument transfer | O59 | [0,64) | O7 | [0,64) | 5 | `true` | may | 14 |
| same object | call argument transfer | O37 | [0,64) | O59 | [0,64) | 6 | `value:v5[unique:slot1:4] != const:1:4` | may | 23 |
| same object | call argument transfer | O37 | [0,64) | O59 | [0,64) | 7 | `value:v5[unique:slot1:4] == const:1:4` | may | 25 |
| subobject / delta +4 bytes | address calculation | O7 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +24 bytes | address calculation | O7 | unspecified | O6 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 1 | `true` | must | 20 |
| subobject / delta +16 bytes | address calculation | O55 | unspecified | O41 | unspecified | 2 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 28 |
| subobject / delta +4 bytes | address calculation | O55 | unspecified | O44 | unspecified | 2 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 31 |
| address expression / delta +4 bytes | address calculation | O7 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +4 bytes | address calculation | O7 | unspecified | O5 | unspecified | 5 | `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | may | 0 |
| address expression / delta +24 bytes | address calculation | O7 | unspecified | O6 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +24 bytes | address calculation | O7 | unspecified | O6 | unspecified | 5 | `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | may | 2 |
| address expression / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 1 | `true` | must | 19 |
| address expression / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 6 | `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | may | 19 |
| address expression / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 7 | `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | may | 19 |
| address expression / delta +16 bytes | address calculation | O55 | unspecified | O41 | unspecified | 12 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 27 |
| address expression / delta +4 bytes | address calculation | O55 | unspecified | O44 | unspecified | 14 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 30 |
| subobject / delta +4 bytes | address calculation | O7 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +4 bytes | address calculation | O7 | unspecified | O5 | unspecified | 5 | `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | may | 0 |
| subobject / delta +24 bytes | address calculation | O7 | unspecified | O6 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +24 bytes | address calculation | O7 | unspecified | O6 | unspecified | 5 | `callsite(psm-function-sha256-v1-ccf9211649a80f51a549932e9c6f1781e29eda1b7a3a8c8bd9235b766103225b,op=1) && (true)` | may | 2 |
| subobject / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 1 | `true` | must | 19 |
| subobject / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 6 | `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=6) && (value:v5[unique:slot1:4] != const:1:4)` | may | 19 |
| subobject / delta +4 bytes | address calculation | O48 | unspecified | O38 | unspecified | 7 | `callsite(psm-function-sha256-v1-dff63740492a9ee1bf7d81025566f57ec1864dc16f49cd361ba8208cbd1ffd4f,op=8) && (value:v5[unique:slot1:4] == const:1:4)` | may | 19 |
| subobject / delta +16 bytes | address calculation | O55 | unspecified | O41 | unspecified | 12 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 27 |
| subobject / delta +4 bytes | address calculation | O55 | unspecified | O44 | unspecified | 14 | `((true && value:v5[unique:slot1:4] != const:1:4) || (true && value:v5[unique:slot1:4] == const:1:4))` | must | 30 |
| exact bits | memory load | O10 | [0,32) | O45 | [0,32) | 7 | `((true && value:v5[unique:slot1:4] == const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] == const:1:4))` | may | 31 |
| exact bits | memory load | O10 | [0,32) | O45 | [0,32) | 6 | `((true && value:v5[unique:slot1:4] != const:1:4) && (target(guarded_shared_writer_relay@ram:8513536) && target(guarded_shared_writer_leaf@ram:8515584) && value:v5[unique:slot1:4] != const:1:4))` | may | 31 |

## Independent machine oracle

### MUST

- Both callsite routes point to one static writer STORE and remain separately queryable after the join.
- The two invocation guards retain their distinct caller branch conditions and address substitutions.
- Each route links the typed type-field predicate through the object argument and omits the unrelated scalar argument from memory-base evidence.
- The post-join FLOAT_ADD use reaches the writer's exact 32-bit stored value through two separate MAY ExactBits relations, each retaining its own target-qualified caller guard.

### MAY

- No candidate projection expected.

### MUST NOT

- Equal source STORE identity does not collapse different invocation routes.
- The shared writer is not reported as one unconditional caller-memory fact.
- The two route contexts are not merged into one unguarded floating-point type requirement.

## Unresolved frontiers

- **call_boundary_value_unmaterialized** at `guarded_shared_writer_leaf/O4`: Backward transparent value flow could not reach a complete source for the stored value.
- **local_store_not_proven_reaching** at `guarded_shared_writer_caller/O3` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `guarded_shared_writer_caller/O11` / G2 / context C16: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
