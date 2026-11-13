# HiddenSretAndExplicitReceiverKeepAbiPortsSeparate

The Win64 hidden structure-result pointer travels through RCX while the explicit Owner receiver travels through RDX. The callee writes Result.payload through the hidden destination, reads Owner.field_0x20 through the receiver, and mirrors the ABI destination in RAX. The source-level result remains a value object; the raw RAX pointer is only the platform return convention.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.10_hidden_sret_and_explicit_receiver` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 16 / 28 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 74 / 5 / 72 / 2 |
| Source instructions / exact encodings / observed bytes | 16 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `hidden_sret_receiver_callee` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `hidden_sret_receiver_caller` | 0 / 10 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `hidden_sret_receiver_callee` at `ram:0xa46100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-microsoft-x64-sret-frame; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `hidden_sret_receiver_caller` at `ram:0xa46000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-microsoft-x64-sret-frame; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function hidden_sret_receiver_caller

Entry: `ram:0xa46000`; graph revision: 2; operations: 10; values: 17.

### Independent source-model oracle

```c
typedef struct Result {
    unsigned int reserved_00;
    unsigned int reserved_04;
    unsigned int payload;
} Result;

typedef struct Owner {
    unsigned char reserved[0x20];
    unsigned int field_0x20;
} Owner;

Result build_for_owner(Owner *owner);
unsigned long long exercise(Owner *owner) {
    Result result = build_for_owner(owner);
    return result.payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa46000 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa46001 | 0 | INT_ADD | unique:0xa46100:8 | register:0x20:8, const:0x20:8 |
| ram:0xa46002 | 0 | COPY | register:0x10:8 | register:0x8:8 |
| ram:0xa46003 | 0 | COPY | register:0x8:8 | unique:0xa46100:8 |
| ram:0xa46004 | 0 | CALL | - | const:0xa46100:8 |
| ram:0xa46005 | 0 | INT_ADD | unique:0xa46108:8 | register:0x20:8, const:0x28:8 |
| ram:0xa46006 | 0 | LOAD | unique:0xa46110:4 | const:0x1:8, unique:0xa46108:8 |
| ram:0xa46007 | 0 | INT_ZEXT | register:0x0:8 | unique:0xa46110:4 |
| ram:0xa46008 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa46009 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 7 | 4 bytes | read | 40 | yes |

## Function hidden_sret_receiver_callee

Entry: `ram:0xa46100`; graph revision: 1; operations: 6; values: 11.

### Independent source-model oracle

```c
typedef struct Result {
    unsigned int reserved_00;
    unsigned int reserved_04;
    unsigned int payload;
} Result;

typedef struct Owner {
    unsigned char reserved[0x20];
    unsigned int field_0x20;
} Owner;

Result build_for_owner(Owner *owner) {
    Result result;
    result.payload = 0x2a;
    (void)owner->field_0x20;
    return result;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa46100 | 0 | INT_ADD | unique:0xa46200:8 | register:0x8:8, const:0x8:8 |
| ram:0xa46101 | 0 | STORE | - | const:0x1:8, unique:0xa46200:8, const:0x2a:4 |
| ram:0xa46102 | 0 | INT_ADD | unique:0xa46208:8 | register:0x10:8, const:0x20:8 |
| ram:0xa46103 | 0 | LOAD | unique:0xa46210:4 | const:0x1:8, unique:0xa46208:8 |
| ram:0xa46104 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0xa46105 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 8 | no |
| 2 | 4 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O9 (F0/V4), O10 (F0/V5) |
| 1 | O29 (F1/V3), O31 (F1/V5) |
| 2 | O30 (F1/V4), O39 (F1/V13) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O10 | `copy.same-width.bits.v1` |
| 1 | O29, O31 | `copy.same-width.bits.v1` |
| 2 | O30, O39 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | -16 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | machine observation |
| G2 | -16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O5 / delta -24 |
| G12 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C0 `true` via call O5 / actual O4 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / W | F0 |
| S1 | G1, G12 | 1 | yes | +0x20/4B / R | F1, F4 |
| S2 | G2 | 1 | yes | -0x10/4B / RW / integer | F2, F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | stack frame activation | - | F1 / hidden_sret_receiver_caller | may |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O10 (hidden_sret_receiver_callee / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (hidden_sret_receiver_callee / op2)` |
| `O10 (hidden_sret_receiver_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (hidden_sret_receiver_callee / op2)` |
| `O6 (hidden_sret_receiver_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (hidden_sret_receiver_callee / op2)` |
| `O6 (hidden_sret_receiver_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (hidden_sret_receiver_callee / op2)` |
| `O14 (hidden_sret_receiver_callee / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (hidden_sret_receiver_callee / op4)` |
| `O14 (hidden_sret_receiver_callee / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (hidden_sret_receiver_callee / op4)` |
| `O7 (hidden_sret_receiver_callee / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (hidden_sret_receiver_callee / op4)` |
| `O7 (hidden_sret_receiver_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (hidden_sret_receiver_callee / op4)` |
| `O36 (hidden_sret_receiver_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O36 (hidden_sret_receiver_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O32 (hidden_sret_receiver_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O32 (hidden_sret_receiver_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O34 (hidden_sret_receiver_caller / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O24 (hidden_sret_receiver_caller / op8)` |
| `O33 (hidden_sret_receiver_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O24 (hidden_sret_receiver_caller / op8)` |
| `O35 (hidden_sret_receiver_caller / V9)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O25 (hidden_sret_receiver_caller / op9)` |
| `O6 (hidden_sret_receiver_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (hidden_sret_receiver_callee / op2)` |
| `O7 (hidden_sret_receiver_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (hidden_sret_receiver_callee / op4)` |
| `O32 (hidden_sret_receiver_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O40 (hidden_sret_receiver_caller / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O21 (hidden_sret_receiver_caller / op5)` |
| `O9 (hidden_sret_receiver_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (hidden_sret_receiver_callee / op5)` |
| `O31 (hidden_sret_receiver_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O30 (hidden_sret_receiver_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O10 (hidden_sret_receiver_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (hidden_sret_receiver_callee / op2)` |
| `O14 (hidden_sret_receiver_callee / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (hidden_sret_receiver_callee / op4)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O29 (hidden_sret_receiver_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O20 (hidden_sret_receiver_caller / op4)` |
| `O39 (hidden_sret_receiver_caller / V13)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O19 (hidden_sret_receiver_caller / op3)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O29 (hidden_sret_receiver_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O31 (hidden_sret_receiver_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O30 (hidden_sret_receiver_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O31 (hidden_sret_receiver_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O20 (hidden_sret_receiver_caller / op4)` |
| `O36 (hidden_sret_receiver_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O29 (hidden_sret_receiver_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O20 (hidden_sret_receiver_caller / op4)` |
| `O39 (hidden_sret_receiver_caller / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O19 (hidden_sret_receiver_caller / op3)` |
| `O36 (hidden_sret_receiver_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O36 (hidden_sret_receiver_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O10 (hidden_sret_receiver_callee / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O6 (hidden_sret_receiver_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (hidden_sret_receiver_callee / op2)` |
| `O9 (hidden_sret_receiver_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O4 (hidden_sret_receiver_callee / op5)` |
| `O36 (hidden_sret_receiver_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O23 (hidden_sret_receiver_caller / op7)` |
| `O36 (hidden_sret_receiver_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O6 (hidden_sret_receiver_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O0 (hidden_sret_receiver_callee / op1)` |
| `O10 (hidden_sret_receiver_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O0 (hidden_sret_receiver_callee / op1)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O22 (hidden_sret_receiver_caller / op6)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O22 (hidden_sret_receiver_caller / op6)` |
| `O10 (hidden_sret_receiver_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O0 (hidden_sret_receiver_callee / op1)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O22 (hidden_sret_receiver_caller / op6)` |
| `O27 (hidden_sret_receiver_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O22 (hidden_sret_receiver_caller / op6)` |
| `O29 (hidden_sret_receiver_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O18 (hidden_sret_receiver_caller / op2)` |
| `O29 (hidden_sret_receiver_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O18 (hidden_sret_receiver_caller / op2)` |
| `O32 (hidden_sret_receiver_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O22 (hidden_sret_receiver_caller / op6)` |
| `O32 (hidden_sret_receiver_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O22 (hidden_sret_receiver_caller / op6)` |
| `O35 (hidden_sret_receiver_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O25 (hidden_sret_receiver_caller / op9)` |
| `O35 (hidden_sret_receiver_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O25 (hidden_sret_receiver_caller / op9)` |
| `O35 (hidden_sret_receiver_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O25 (hidden_sret_receiver_caller / op9)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O18 (hidden_sret_receiver_caller / op2)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O18 (hidden_sret_receiver_caller / op2)` |
| `O28 (hidden_sret_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | `O21 (hidden_sret_receiver_caller / op5)` |
| `O31 (hidden_sret_receiver_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O20 (hidden_sret_receiver_caller / op4)` |
| `O31 (hidden_sret_receiver_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | `O20 (hidden_sret_receiver_caller / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / hidden_sret_receiver_callee / G0 +0x8 / 4 bytes / operation hidden_sret_receiver_callee O2 / constant address / original guard C0 `true` | field #3 / hidden_sret_receiver_caller / G2 -0x10 / 4 bytes (delta -0x18, may; constant address; context C10: true) | hidden_sret_receiver_caller O5 -> hidden_sret_receiver_callee O5 | C2 / hidden_sret_receiver_caller / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` |
| field #1 / local observation / hidden_sret_receiver_callee / G1 +0x20 / 4 bytes / operation hidden_sret_receiver_callee O4 / constant address / original guard C0 `true` | field #4 / hidden_sret_receiver_caller / G12 +0x20 / 4 bytes (delta +0x0, may; constant address; context C10: true) | hidden_sret_receiver_caller O4 -> hidden_sret_receiver_callee O9 | C2 / hidden_sret_receiver_caller / `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O10 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O27 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C0 | hidden_sret_receiver_callee / F0 | `true` |
| C10 | C2 | hidden_sret_receiver_caller / F1 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` |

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
  O14["F0 / V9"]
  O15["F0 / V10"]
  O27["F1 / V1"]
  O28["F1 / V2"]
  O29["F1 / V3"]
  O30["F1 / V4"]
  O31["F1 / V5"]
  O32["F1 / V6"]
  O33["F1 / V7"]
  O34["F1 / V8"]
  O35["F1 / V9"]
  O36["F1 / V10"]
  O37["F1 / V11"]
  O38["F1 / V12"]
  O39["F1 / V13"]
  O41["F1 / V15"]
  O42["F1 / V16"]
  O28 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O21| O27
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O7
  O36 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O28
  O27 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O32
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O8
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O8
  O10 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O9
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O28
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O28
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O29
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O29
  O39 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O19| O30
  O29 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O31
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O32
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O32
  O42 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O33
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O33
  O33 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O24| O34
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O35
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O35
  O31 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O21| O10
  O31 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O21| O10
  O36 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O28
  O28 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O29
  O30 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O21| O14
  O30 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O21| O14
  O28 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O21| O27
  O28 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O21| O27
  O28 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O21| O27
  O10 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O4| O9
  O39 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O19| O30
  O29 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O20| O31
  O31 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O21| O10
  O30 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O21| O14
  O28 -.->|same object / call return transfer / 0..64 to 0..64 / c3 / boundary O21| O27
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O7
  O28 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O36
  O27 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O32
  O28 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O36
  O28 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O29
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O10 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O6
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O36 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O28
  O36 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O17| O28
  O28 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O29
  O28 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O18| O29
  O28 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O29
  O27 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O32
  O27 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O32
  O27 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O32
  O27 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O35
  O27 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O35
  O27 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O25| O35
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O10 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O6
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O28 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O36
  O28 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O17| O36
  O28 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O29
  O28 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O18| O29
  O28 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O29
  O27 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O32
  O27 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O32
  O27 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O32
  O27 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O35
  O27 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O35
  O27 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O25| O35
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | exact identity | O28 | [0,64) | O27 | [0,64) | - | `true` | may | 21 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O7 | unspecified | 0 | `true` | must | 3 |
| address expression / delta -56 bytes | address calculation | O36 | unspecified | O28 | unspecified | 1 | `true` | may | 23 |
| address expression / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 1 | `true` | may | 23 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O14 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O15 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O12 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O7 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| exact bits | exact identity | O10 | [0,64) | O9 | [0,64) | - | `true` | must | 4 |
| computed dependency | address calculation | O36 | unspecified | O28 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O37 | unspecified | O28 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O28 | unspecified | O29 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O38 | unspecified | O29 | unspecified | - | `true` | may | 18 |
| exact bits | exact identity | O39 | [0,64) | O30 | [0,64) | - | `true` | must | 19 |
| exact bits | exact identity | O29 | [0,64) | O31 | [0,64) | - | `true` | must | 20 |
| computed dependency | address calculation | O27 | unspecified | O32 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O41 | unspecified | O32 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O42 | unspecified | O33 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O32 | unspecified | O33 | unspecified | - | `true` | may | 23 |
| computed dependency | zero extension | O33 | unspecified | O34 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O27 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | computed | O37 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| call argument | call argument transfer | O31 | [0,64) | O10 | [0,64) | 2 | `true` | may | 21 |
| exact bits | call argument transfer | O31 | [0,64) | O10 | [0,64) | 2 | `true` | may | 21 |
| address expression / delta -56 bytes | address calculation | O36 | unspecified | O28 | unspecified | 2 | `true` | may | 21 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `true` | may | 21 |
| call argument | call argument transfer | O30 | [0,64) | O14 | [0,64) | 2 | `true` | may | 21 |
| exact bits | call argument transfer | O30 | [0,64) | O14 | [0,64) | 2 | `true` | may | 21 |
| call return | call return transfer | O28 | [0,64) | O27 | [0,64) | 3 | `target(hidden_sret_receiver_callee@ram:10772736) && true` | may | 21 |
| exact bits | call return transfer | O28 | [0,64) | O27 | [0,64) | 3 | `target(hidden_sret_receiver_callee@ram:10772736) && true` | may | 21 |
| same object | exact identity | O28 | [0,64) | O27 | [0,64) | - | `true` | may | 21 |
| same object | exact identity | O10 | [0,64) | O9 | [0,64) | - | `true` | must | 4 |
| same object | exact identity | O39 | [0,64) | O30 | [0,64) | - | `true` | must | 19 |
| same object | exact identity | O29 | [0,64) | O31 | [0,64) | - | `true` | must | 20 |
| same object | call argument transfer | O31 | [0,64) | O10 | [0,64) | 2 | `true` | may | 21 |
| same object | call argument transfer | O30 | [0,64) | O14 | [0,64) | 2 | `true` | may | 21 |
| same object | call return transfer | O28 | [0,64) | O27 | [0,64) | 3 | `target(hidden_sret_receiver_callee@ram:10772736) && true` | may | 21 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O7 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O36 | unspecified | 1 | `true` | may | 23 |
| subobject / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 1 | `true` | may | 23 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O36 | unspecified | 2 | `true` | may | 21 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `true` | may | 21 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| address expression / delta -56 bytes | address calculation | O36 | unspecified | O28 | unspecified | 1 | `true` | may | 17 |
| address expression / delta -56 bytes | address calculation | O36 | unspecified | O28 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 17 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 1 | `true` | may | 18 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 18 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 3 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | may | 18 |
| address expression / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 1 | `true` | may | 22 |
| address expression / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 22 |
| address expression / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 3 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | may | 22 |
| address expression / delta +56 bytes | address calculation | O27 | unspecified | O35 | unspecified | 1 | `true` | may | 25 |
| address expression / delta +56 bytes | address calculation | O27 | unspecified | O35 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 25 |
| address expression / delta +56 bytes | address calculation | O27 | unspecified | O35 | unspecified | 3 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | may | 25 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O36 | unspecified | 1 | `true` | may | 17 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O36 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 17 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 1 | `true` | may | 18 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 18 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 3 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | may | 18 |
| subobject / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 1 | `true` | may | 22 |
| subobject / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 22 |
| subobject / delta +40 bytes | address calculation | O27 | unspecified | O32 | unspecified | 3 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | may | 22 |
| subobject / delta +56 bytes | address calculation | O27 | unspecified | O35 | unspecified | 1 | `true` | may | 25 |
| subobject / delta +56 bytes | address calculation | O27 | unspecified | O35 | unspecified | 2 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (true)` | may | 25 |
| subobject / delta +56 bytes | address calculation | O27 | unspecified | O35 | unspecified | 3 | `callsite(psm-function-sha256-v1-5ae66da149b332ab4bab47f2ebfe7e96bc709c24f8857a476eed937e1d9589ff,op=5) && (target(hidden_sret_receiver_callee@ram:10772736) && true)` | may | 25 |

## Independent machine oracle

### MUST

- The RCX hidden-result binding owns a four-byte STORE at result offset +0x08.
- The RDX explicit receiver binding owns a separate four-byte LOAD at owner offset +0x20.
- The caller's post-call LOAD observes the same stack-buffer field at entry-RSP-0x10.

### MAY

- The caller's RCX/RDX actual values bind to matching callee ABI ports as separate MAY call-argument facts.
- Other Result and Owner fields are not observed by this fixture.

### MUST NOT

- The hidden result pointer is the explicit Owner receiver.
- The returned object's +0x08 payload is a field of the input receiver.
- The callee's RAX mirror proves that the source function returns a pointer.

## Unresolved frontiers

- **local_store_not_proven_reaching** at `hidden_sret_receiver_callee/O4` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `hidden_sret_receiver_caller/O7` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
