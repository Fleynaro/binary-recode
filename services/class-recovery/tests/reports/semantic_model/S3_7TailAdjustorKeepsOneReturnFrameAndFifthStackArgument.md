# S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument

A calls an RCX-adjusting thunk B with a fifth pointer argument in its outgoing stack slot. B subtracts 0x10 from RCX and tail-branches to C without a local CALL or RETURN. C reads fields at adjusted receiver +0x20 and fifth-argument pointee +0x40, computes RAX, and returns through A's one real call frame. A different decoy at entry-RSP+0x28 makes an extra tail return-address shift observable.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s3-7-tail-adjustor-matched-continuation` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 17 / 28 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 41 / 4 / 35 / 0 |
| Source instructions / exact encodings / observed bytes | 17 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `tail_adjustor_thunk` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `tail_adjustor_method` | 0 / 8 | 0 B | partial | `unavailable` | 0 |
| `tail_adjustor_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `tail_adjustor_thunk` at `ram:0x938100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `tail_adjustor_method` at `ram:0x938200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `tail_adjustor_caller` at `ram:0x938000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function tail_adjustor_caller

Entry: `ram:0x938000`; graph revision: 1; operations: 6; values: 10.

### Independent source-model oracle

```c
struct Object { unsigned long long value_0x20; };
struct Extra { unsigned char reserved[0x40]; unsigned long long value_0x40; };
unsigned long long call_adjustor(Object *subobject, Extra *extra, uintptr_t ignored3,
                                 uintptr_t ignored4) {
    // The fixture stages extra in the outgoing fifth-argument slot at caller RSP+0x20.
    return adjustor_thunk(subobject, extra, ignored3, ignored4, extra) + 1;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x938000 | 0 | COPY | stack:0x20:8 | register:0x10:8 |
| ram:0x938001 | 0 | COPY | stack:0x28:8 | const:0xdead:8 |
| ram:0x938002 | 0 | CALL | - | const:0x938100:8 |
| ram:0x938003 | 0 | INT_ADD | unique:0x938328:8 | register:0x0:8, const:0x1:8 |
| ram:0x938004 | 0 | COPY | register:0x0:8 | unique:0x938328:8 |
| ram:0x938005 | 0 | RETURN | - | const:0x0:8 |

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

## Function tail_adjustor_thunk

Entry: `ram:0x938100`; graph revision: 2; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned long long adjustor_thunk(Object *subobject, Extra *second, uintptr_t ignored3,
                                   uintptr_t ignored4, Extra *fifth) {
    // Low P-code subtracts 0x10 from RCX, then ends with an out-of-body BRANCH.
    // There is no local CALL or RETURN frame at this tail-transfer boundary.
    return real_method((Object *)((char *)subobject - 0x10), second, ignored3, ignored4, fifth);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x938100 | 0 | INT_SUB | unique:0x938200:8 | register:0x8:8, const:0x10:8 |
| ram:0x938101 | 0 | COPY | register:0x8:8 | unique:0x938200:8 |
| ram:0x938102 | 0 | BRANCH | - | const:0x938200:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  ENTRY_F1 -->|entry e1| B_F1_1
  EXT_F1_E2["external ram:0x938200"]
  B_F1_1 -->|e2 / external target| EXT_F1_E2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | ram:0x938200 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function tail_adjustor_method

Entry: `ram:0x938200`; graph revision: 3; operations: 8; values: 13.

### Independent source-model oracle

```c
unsigned long long real_method(Object *object, uintptr_t ignored2, uintptr_t ignored3,
                               uintptr_t ignored4, Extra *fifth) {
    return object->value_0x20 + fifth->value_0x40;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x938200 | 0 | INT_ADD | unique:0x938300:8 | register:0x8:8, const:0x20:8 |
| ram:0x938201 | 0 | LOAD | unique:0x938308:8 | const:0x1:8, unique:0x938300:8 |
| ram:0x938202 | 0 | COPY | unique:0x938310:8 | stack:0x28:8 |
| ram:0x938203 | 0 | INT_ADD | unique:0x938318:8 | unique:0x938310:8, const:0x40:8 |
| ram:0x938204 | 0 | LOAD | unique:0x938320:8 | const:0x1:8, unique:0x938318:8 |
| ram:0x938205 | 0 | INT_ADD | unique:0x938328:8 | unique:0x938308:8, unique:0x938320:8 |
| ram:0x938206 | 0 | COPY | register:0x0:8 | unique:0x938328:8 |
| ram:0x938207 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 5 | 8 bytes | read | 64 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O4 (F0/V2) |
| 1 | O18 (F1/V3), O26 (F1/V11) |
| 2 | O21 (F1/V6), O22 (F1/V7) |
| 3 | O36 (F2/V2), O40 (F2/V6) |
| 4 | O37 (F2/V3), O41 (F2/V7) |
| 5 | O38 (F2/V4), O39 (F2/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4 | `copy.same-width.bits.v1` |
| 1 | O18, O26 | `copy.same-width.bits.v1` |
| 2 | O21, O22 | `copy.same-width.bits.v1` |
| 3 | O35, O38, O39 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 4 | O36, O40 | `copy.same-width.bits.v1` |
| 5 | O37, O41 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | must | machine observation |
| G1 | 64 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | must | machine observation |
| G4 | 16 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O3 / actual O2 / delta -16 |
| G8 | 16 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | may | prior row #2 / original machine field #0 / source guard context C0 `true` via call O3 / actual O9223372036854775853 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x20/8B / R / integer | F0 |
| S1 | G1 | 1 | yes | +0x40/8B / R / integer | F1 |
| S2 | G4, G8 | 1 | yes | +0x10/8B / R / integer | F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O23 (tail_adjustor_method / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (tail_adjustor_method / op2)` |
| `O23 (tail_adjustor_method / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (tail_adjustor_method / op2)` |
| `O16 (tail_adjustor_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (tail_adjustor_method / op2)` |
| `O16 (tail_adjustor_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (tail_adjustor_method / op2)` |
| `O26 (tail_adjustor_method / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O12 (tail_adjustor_method / op5)` |
| `O26 (tail_adjustor_method / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (tail_adjustor_method / op5)` |
| `O19 (tail_adjustor_method / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O12 (tail_adjustor_method / op5)` |
| `O19 (tail_adjustor_method / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (tail_adjustor_method / op5)` |
| `O21 (tail_adjustor_method / V6)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O13 (tail_adjustor_method / op6)` |
| `O17 (tail_adjustor_method / V2)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O13 (tail_adjustor_method / op6)` |
| `O20 (tail_adjustor_method / V5)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O13 (tail_adjustor_method / op6)` |
| `O38 (tail_adjustor_caller / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O32 (tail_adjustor_caller / op4)` |
| `O35 (tail_adjustor_caller / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O32 (tail_adjustor_caller / op4)` |
| `O7 (tail_adjustor_thunk / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (tail_adjustor_thunk / op3)` |
| `O16 (tail_adjustor_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (tail_adjustor_method / op2)` |
| `O19 (tail_adjustor_method / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O12 (tail_adjustor_method / op5)` |
| `O42 (tail_adjustor_caller / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O31 (tail_adjustor_caller / op3)` |
| `O4 (tail_adjustor_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` | `O2 (tail_adjustor_thunk / op3)` |
| `O18 (tail_adjustor_method / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O10 (tail_adjustor_method / op3)` |
| `O18 (tail_adjustor_method / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (tail_adjustor_method / op5)` |
| `O23 (tail_adjustor_method / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (tail_adjustor_method / op2)` |
| `O18 (tail_adjustor_method / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O12 (tail_adjustor_method / op5)` |
| `O3 (tail_adjustor_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` | `O1 (tail_adjustor_thunk / op2)` |
| `O4 (tail_adjustor_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` | `O2 (tail_adjustor_thunk / op3)` |
| `O26 (tail_adjustor_method / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (tail_adjustor_method / op3)` |
| `O5 (tail_adjustor_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` | `O2 (tail_adjustor_thunk / op3)` |
| `O3 (tail_adjustor_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` | `O1 (tail_adjustor_thunk / op2)` |
| `O45 (tail_adjustor_caller / V9223372036854775853)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-cafc837b32f7998e2b0f1b40720bf7a81c2ee28d70b822bc1c8b80d9912aae0a,op=3) && (true)` | `O31 (tail_adjustor_caller / op3)` |
| `O5 (tail_adjustor_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` | `O2 (tail_adjustor_thunk / op3)` |
| `O45 (tail_adjustor_caller / V9223372036854775853)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-cafc837b32f7998e2b0f1b40720bf7a81c2ee28d70b822bc1c8b80d9912aae0a,op=3) && (true)` | `O31 (tail_adjustor_caller / op3)` |
| `O22 (tail_adjustor_method / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O14 (tail_adjustor_method / op7)` |
| `O22 (tail_adjustor_method / V7)` | integer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-cafc837b32f7998e2b0f1b40720bf7a81c2ee28d70b822bc1c8b80d9912aae0a,op=3) && ((target(tail_adjustor_thunk@ram:9666816) && target(tail_adjustor_method@ram:9667072)))` | `O31 (tail_adjustor_caller / op3)` |
| `O39 (tail_adjustor_caller / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O33 (tail_adjustor_caller / op5)` |
| `O35 (tail_adjustor_caller / V1)` | integer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-cafc837b32f7998e2b0f1b40720bf7a81c2ee28d70b822bc1c8b80d9912aae0a,op=3) && ((target(tail_adjustor_thunk@ram:9666816) && target(tail_adjustor_method@ram:9667072)))` | `O31 (tail_adjustor_caller / op3)` |
| `O21 (tail_adjustor_method / V6)` | integer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-cafc837b32f7998e2b0f1b40720bf7a81c2ee28d70b822bc1c8b80d9912aae0a,op=3) && ((target(tail_adjustor_thunk@ram:9666816) && target(tail_adjustor_method@ram:9667072)))` | `O14 (tail_adjustor_method / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / tail_adjustor_method / G0 +0x20 / 8 bytes / operation tail_adjustor_method O2 / constant address / original guard C0 `true` | field #2 / tail_adjustor_thunk / G4 +0x10 / 8 bytes (delta -0x10, may; constant address; context C6: true) | tail_adjustor_thunk O2 -> tail_adjustor_method O8 | C1 / tail_adjustor_thunk / `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` |
| field #2 / immediate parent #0 / tail_adjustor_thunk / G4 +0x10 / 8 bytes / operation tail_adjustor_method O2 / constant address / original guard C0 `true` | field #3 / tail_adjustor_caller / G8 +0x10 / 8 bytes (delta +0x0, may; constant address; context C7: true) | tail_adjustor_caller O9223372036854775853 -> tail_adjustor_thunk O3 | C2 / tail_adjustor_caller / `callsite(psm-function-sha256-v1-cafc837b32f7998e2b0f1b40720bf7a81c2ee28d70b822bc1c8b80d9912aae0a,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | O23 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F2 | O5 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F2 | O35 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C0 | tail_adjustor_method / F1 | `true` |
| C6 | C1 | tail_adjustor_thunk / F0 | `callsite(psm-function-sha256-v1-496f39b3c02bbbae53d429ca6539894335746fb0b7c99a021ad34a11a6d9d1ce,op=3) && (true)` |
| C7 | C2 | tail_adjustor_caller / F2 | `callsite(psm-function-sha256-v1-cafc837b32f7998e2b0f1b40720bf7a81c2ee28d70b822bc1c8b80d9912aae0a,op=3) && (true)` |
| C7 | C6 | function-neutral | `projected F0 AND(context#1, context#0)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O45 | F2 | `register:0x8:8` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O16["F1 / V1"]
  O17["F1 / V2"]
  O18["F1 / V3"]
  O19["F1 / V4"]
  O20["F1 / V5"]
  O21["F1 / V6"]
  O22["F1 / V7"]
  O23["F1 / V8"]
  O24["F1 / V9"]
  O25["F1 / V10"]
  O26["F1 / V11"]
  O27["F1 / V12"]
  O35["F2 / V1"]
  O36["F2 / V2"]
  O37["F2 / V3"]
  O38["F2 / V4"]
  O39["F2 / V5"]
  O40["F2 / V6"]
  O41["F2 / V7"]
  O43["F2 / V9"]
  O45["F2 / implicit input register:0x8:8"]
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O16
  O18 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O19
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O3 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O4
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O16
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O16
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O17
  O26 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O10| O18
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O19
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O19
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O20
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O20
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O21
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O21
  O21 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O14| O22
  O40 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O29| O36
  O41 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O30| O37
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O38
  O35 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O32| O38
  O43 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O38
  O38 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O33| O39
  O4 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1 / boundary O2| O23
  O4 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1 / boundary O2| O23
  O5 -.->|address expression / delta -16 bytes / address calculation / unspecified to unspecified / c1 / boundary O2| O3
  O45 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O31| O5
  O45 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O31| O5
  O22 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O31| O35
  O22 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O31| O35
  O3 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O1| O4
  O26 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O10| O18
  O4 -.->|same object / call argument transfer / 0..64 to 0..64 / c1 / boundary O2| O23
  O45 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O31| O5
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O16
  O18 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O19
  O3 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O2| O5
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O16
  O18 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O19
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O16
  O18 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O19
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +64 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 12 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O3 | [0,64) | O4 | [0,64) | - | `true` | must | 1 |
| computed dependency | address calculation | O23 | unspecified | O16 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O24 | unspecified | O16 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O25 | unspecified | O17 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 9 |
| exact bits | exact identity | O26 | [0,64) | O18 | [0,64) | - | `true` | must | 10 |
| computed dependency | address calculation | O18 | unspecified | O19 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O27 | unspecified | O19 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O25 | unspecified | O20 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O19 | unspecified | O20 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O17 | unspecified | O21 | unspecified | - | `true` | may | 13 |
| computed dependency | computed | O20 | unspecified | O21 | unspecified | - | `true` | may | 13 |
| exact bits | exact identity | O21 | [0,64) | O22 | [0,64) | - | `true` | must | 14 |
| exact bits | exact identity | O40 | [0,64) | O36 | [0,64) | - | `true` | must | 29 |
| exact bits | exact identity | O41 | [0,64) | O37 | [0,64) | - | `true` | must | 30 |
| computed dependency | computed | O35 | unspecified | O38 | unspecified | - | `true` | may | 32 |
| semantic quantity | computed | O35 | unspecified | O38 | unspecified | - | `true` | hypothesis | 32 |
| computed dependency | computed | O43 | unspecified | O38 | unspecified | - | `true` | may | 32 |
| exact bits | exact identity | O38 | [0,64) | O39 | [0,64) | - | `true` | must | 33 |
| call argument | call argument transfer | O4 | [0,64) | O23 | [0,64) | 1 | `true` | may | 2 |
| exact bits | call argument transfer | O4 | [0,64) | O23 | [0,64) | 1 | `true` | may | 2 |
| address expression / delta -16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 1 | `true` | may | 2 |
| call argument | call argument transfer | O45 | [0,64) | O5 | [0,64) | 2 | `true` | may | 31 |
| exact bits | call argument transfer | O45 | [0,64) | O5 | [0,64) | 2 | `true` | may | 31 |
| call return | call return transfer | O22 | [0,64) | O35 | [0,64) | 3 | `(target(tail_adjustor_thunk@ram:9666816) && target(tail_adjustor_method@ram:9667072))` | may | 31 |
| exact bits | call return transfer | O22 | [0,64) | O35 | [0,64) | 3 | `(target(tail_adjustor_thunk@ram:9666816) && target(tail_adjustor_method@ram:9667072))` | may | 31 |
| same object | exact identity | O3 | [0,64) | O4 | [0,64) | - | `true` | must | 1 |
| same object | exact identity | O26 | [0,64) | O18 | [0,64) | - | `true` | must | 10 |
| same object | call argument transfer | O4 | [0,64) | O23 | [0,64) | 1 | `true` | may | 2 |
| same object | call argument transfer | O45 | [0,64) | O5 | [0,64) | 2 | `true` | may | 31 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +64 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 12 |
| subobject / delta +16 bytes | address calculation | O3 | unspecified | O5 | unspecified | 1 | `true` | may | 2 |
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +64 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +64 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 11 |

## Independent machine oracle

### MUST

- The receiver adjustment is applied before C reads its +0x20 field.
- C's entry-RSP+0x28 fifth argument resolves to A's outgoing entry-RSP+0x20 RDX store through one normal CALL and one frame-preserving tail branch.
- A's call-return relation and backward value-flow route preserve C's exact RAX bit mapping with MAY confidence.
- The return transition carries exact identity ranges while A's following INT_ADD remains computed.

### MAY

- The context-qualified field evidence does not name source-level types beyond its observed ranges.

### MUST NOT

- The tail branch adds a second return-address frame or selects A's +0x28 decoy.
- The adjustor receives a synthetic post-tail CALL effect or RETURN instruction.
- The branch target is treated as a virtual function or indirect CALL.

## Unresolved frontiers

No unresolved frontiers were returned.
