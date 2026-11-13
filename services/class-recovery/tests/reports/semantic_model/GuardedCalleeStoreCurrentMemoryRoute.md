# GuardedCalleeStoreCurrentMemoryRoute

A caller reads its discriminator, invokes a writer on the matching CFG branch, and then reads a payload. The current discriminator comes from the callee STORE; the earlier predicate remains attached to the exact call hop and argument substitution.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-callee-current-memory-state-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 16 / 24 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 37 / 5 / 41 / 2 |
| Source instructions / exact encodings / observed bytes | 7 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_memory_state_caller` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `guarded_memory_state_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `guarded_memory_state_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_memory_state_caller` at `ram:0x81c800` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `guarded_memory_state_writer` at `ram:0x81d800` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_memory_state_relay` at `ram:0x81d000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guarded_memory_state_caller

Entry: `ram:0x81c800`; graph revision: 3; operations: 11; values: 16.

### Independent source-model oracle

```c
struct GuardedRecord { unsigned int type; unsigned int payload; };
void relay_update_type(GuardedRecord *object);
unsigned int read_payload(GuardedRecord *object) {
    if (object->type == 1) { relay_update_type(object); return object->payload; }
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81c800 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x81c800 | 1 | INT_ADD | unique:0x81c900:8 | register:0x38:8, const:0x4:8 |
| ram:0x81c800 | 2 | LOAD | unique:0x81c908:4 | const:0x1:8, unique:0x81c900:8 |
| ram:0x81c800 | 3 | INT_EQUAL | unique:0x81c90c:1 | unique:0x81c908:4, const:0x1:4 |
| ram:0x81c800 | 4 | CBRANCH | - | const:0x81c804:8, unique:0x81c90c:1 |
| ram:0x81c801 | 0 | RETURN | - | const:0x0:8 |
| ram:0x81c804 | 0 | CALL | - | const:0x81d000:8 |
| ram:0x81c805 | 0 | INT_ADD | unique:0x81c910:8 | register:0x38:8, const:0x10:8 |
| ram:0x81c805 | 1 | LOAD | unique:0x81c918:4 | const:0x1:8, unique:0x81c910:8 |
| ram:0x81c805 | 2 | COPY | register:0x0:4 | unique:0x81c918:4 |
| ram:0x81c805 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v4[unique:8505608:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v4[unique:8505608:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 4 | no |
| 2 | 9 | 4 bytes | read | 16 | yes |

## Function guarded_memory_state_relay

Entry: `ram:0x81d000`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
void relay_update_type(GuardedRecord *object) { update_type(object); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81d000 | 0 | CALL | - | const:0x81d800:8 |
| ram:0x81d001 | 0 | RETURN | - | const:0x0:8 |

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

## Function guarded_memory_state_writer

Entry: `ram:0x81d800`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void update_type(GuardedRecord *object) { object->type = 2; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81d800 | 0 | INT_ADD | unique:0x81d900:8 | register:0x8:8, const:0x4:8 |
| ram:0x81d800 | 1 | STORE | - | const:0x1:8, unique:0x81d900:8, const:0x2:4 |
| ram:0x81d800 | 2 | RETURN | - | const:0x0:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O12 (F0/V2), O19 (F0/V9) |
| 1 | O17 (F0/V7), O18 (F0/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O12, O19 | `copy.same-width.bits.v1` |
| 1 | O17, O18 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 4 | 4 bytes | whole access |  | write | unknown (no typed use) | `value:v4[unique:8505608:4] == const:1:4` | may | prior row #3 / original machine field #2 / source guard context C2 `true` via call O7 / actual O2 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v4[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 4 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G7 | 4 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O1 / actual O9223372036854775848 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x4/4B / RW / integer | F0, F4 |
| S1 | G1 | 1 | yes | +0x10/4B / R | F1 |
| S2 | G2, G7 | 1 | yes | +0x4/4B / W | F2, F3 |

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
| G1 | +0x4 / 4 bytes | `O8 (guarded_memory_state_caller / op9)` | must value `0x2` | `O28 (guarded_memory_state_writer / op2)` = `O34 (guarded_memory_state_writer / V5)` / contexts C2 (`0x2`) / must / guard `((true && value:v4[unique:slot1:4] == const:1:4) && (target(guarded_memory_state_relay@ram:8507392) && target(guarded_memory_state_writer@ram:8509440) && value:v4[unique:slot1:4] == const:1:4))` | C9 / `(true && value:v4[unique:slot1:4] == const:1:4)` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O8 (guarded_memory_state_caller / op9)` | `O28 (guarded_memory_state_writer / op2)` | `O6 (guarded_memory_state_caller / op7)` | `(true && value:v4[unique:slot1:4] == const:1:4)` | C12 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (true)` | A0.P0 left: G0 +0x4/4B via object root O19 | memory base `register:0x38:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R17: `O12 (guarded_memory_state_caller / V2)` &rarr; `O40 (guarded_memory_state_relay / V9223372036854775848)` / may | yes | yes |
| `O8 (guarded_memory_state_caller / op9)` | `O28 (guarded_memory_state_writer / op2)` | `O36 (guarded_memory_state_relay / op1)` | `true` | C13 / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R19: `O40 (guarded_memory_state_relay / V9223372036854775848)` &rarr; `O31 (guarded_memory_state_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O19 (guarded_memory_state_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (guarded_memory_state_caller / op3)` |
| `O19 (guarded_memory_state_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (guarded_memory_state_caller / op3)` |
| `O13 (guarded_memory_state_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (guarded_memory_state_caller / op3)` |
| `O13 (guarded_memory_state_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (guarded_memory_state_caller / op3)` |
| `O11 (guarded_memory_state_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O8 (guarded_memory_state_caller / op9)` |
| `O11 (guarded_memory_state_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O8 (guarded_memory_state_caller / op9)` |
| `O16 (guarded_memory_state_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O8 (guarded_memory_state_caller / op9)` |
| `O16 (guarded_memory_state_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O8 (guarded_memory_state_caller / op9)` |
| `O31 (guarded_memory_state_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O28 (guarded_memory_state_writer / op2)` |
| `O31 (guarded_memory_state_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O28 (guarded_memory_state_writer / op2)` |
| `O30 (guarded_memory_state_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O28 (guarded_memory_state_writer / op2)` |
| `O30 (guarded_memory_state_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O28 (guarded_memory_state_writer / op2)` |
| `O15 (guarded_memory_state_caller / V5)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O3 (guarded_memory_state_caller / op4)` |
| `O14 (guarded_memory_state_caller / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (guarded_memory_state_caller / op4)` |
| `O15 (guarded_memory_state_caller / V5)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O4 (guarded_memory_state_caller / op5)` |
| `O13 (guarded_memory_state_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (guarded_memory_state_caller / op3)` |
| `O16 (guarded_memory_state_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O8 (guarded_memory_state_caller / op9)` |
| `O25 (guarded_memory_state_caller / V15)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O6 (guarded_memory_state_caller / op7)` |
| `O30 (guarded_memory_state_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O28 (guarded_memory_state_writer / op2)` |
| `O38 (guarded_memory_state_relay / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O36 (guarded_memory_state_relay / op1)` |
| `O12 (guarded_memory_state_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (guarded_memory_state_caller / op1)` |
| `O40 (guarded_memory_state_relay / V9223372036854775848)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | `O36 (guarded_memory_state_relay / op1)` |
| `O19 (guarded_memory_state_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (guarded_memory_state_caller / op3)` |
| `O11 (guarded_memory_state_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O8 (guarded_memory_state_caller / op9)` |
| `O31 (guarded_memory_state_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O28 (guarded_memory_state_writer / op2)` |
| `O40 (guarded_memory_state_relay / V9223372036854775848)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | `O6 (guarded_memory_state_caller / op7)` |
| `O12 (guarded_memory_state_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | `O6 (guarded_memory_state_caller / op7)` |
| `O40 (guarded_memory_state_relay / V9223372036854775848)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | `O36 (guarded_memory_state_relay / op1)` |
| `O31 (guarded_memory_state_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | `O36 (guarded_memory_state_relay / op1)` |
| `O19 (guarded_memory_state_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | `O0 (guarded_memory_state_caller / op1)` |
| `O12 (guarded_memory_state_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | `O6 (guarded_memory_state_caller / op7)` |
| `O30 (guarded_memory_state_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O28 (guarded_memory_state_writer / op2)` |
| `O19 (guarded_memory_state_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | `O0 (guarded_memory_state_caller / op1)` |
| `O13 (guarded_memory_state_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | `O1 (guarded_memory_state_caller / op2)` |
| `O16 (guarded_memory_state_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O7 (guarded_memory_state_caller / op8)` |
| `O11 (guarded_memory_state_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O7 (guarded_memory_state_caller / op8)` |
| `O30 (guarded_memory_state_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | `O27 (guarded_memory_state_writer / op1)` |
| `O31 (guarded_memory_state_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | `O27 (guarded_memory_state_writer / op1)` |
| `O19 (guarded_memory_state_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | `O1 (guarded_memory_state_caller / op2)` |
| `O11 (guarded_memory_state_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v4[unique:slot1:4] == const:1:4)` | `O7 (guarded_memory_state_caller / op8)` |
| `O31 (guarded_memory_state_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | `O27 (guarded_memory_state_writer / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / guarded_memory_state_writer / G2 +0x4 / 4 bytes / operation guarded_memory_state_writer O2 / constant address / original guard C2 `true` | field #3 / guarded_memory_state_relay / G7 +0x4 / 4 bytes (delta +0x0, may; constant address; context C10: true) | guarded_memory_state_relay O9223372036854775848 -> guarded_memory_state_writer O2 | C4 / guarded_memory_state_relay / `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` |
| field #3 / immediate parent #2 / guarded_memory_state_relay / G7 +0x4 / 4 bytes / operation guarded_memory_state_writer O2 / constant address / original guard C2 `true` | field #4 / guarded_memory_state_caller / G0 +0x4 / 4 bytes (delta +0x0, may; constant address; context C11: value:v4[unique:8505608:4] == const:1:4) | guarded_memory_state_caller O2 -> guarded_memory_state_relay O9223372036854775848 | C3 / guarded_memory_state_caller / `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O3 | may |
| C3 | 0 | yes | F0 | O14 | B1 | e2 | `==` | O14 (32) | O22 (32) | O3 | may |
| C4 | 0 | yes | F2 | O31 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O3 | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O3 | may |
| C9 | 0 | yes | F0 | O11 | B1 | e2 | `==` | O14 (32) | O22 (32) | O3 | may |
| C12 | 0 | yes | F0 | O14 | B1 | e2 | `==` | O14 (32) | O22 (32) | O3 | may |
| C13 | 0 | yes | F2 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C2 | guarded_memory_state_writer / F1 | `true` |
| C10 | C4 | guarded_memory_state_relay / F2 | `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` |
| C11 | C3 | guarded_memory_state_caller / F0 | `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` |
| C11 | C10 | function-neutral | `projected F2 AND(context#4, context#2)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O40 | F2 | `register:0x8:8` |
```mermaid
flowchart LR
  O11["F0 / V1"]
  O12["F0 / V2"]
  O13["F0 / V3"]
  O14["F0 / V4"]
  O15["F0 / V5"]
  O16["F0 / V6"]
  O17["F0 / V7"]
  O18["F0 / V8"]
  O19["F0 / V9"]
  O20["F0 / V10"]
  O21["F0 / V11"]
  O22["F0 / V12"]
  O26["F0 / V16"]
  O30["F1 / V1"]
  O31["F1 / V2"]
  O32["F1 / V3"]
  O40["F2 / implicit input register:0x8:8"]
  O19 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O13
  O11 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O31 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O30
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O12
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O13
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O13
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O14
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O15
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O15
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O16
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O16
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O17
  O17 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O9| O18
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O30
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O30
  O12 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O6| O40
  O12 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O6| O40
  O40 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O36| O31
  O40 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O36| O31
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O12
  O12 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O6| O40
  O40 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O36| O31
  O19 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O13
  O11 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O31 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O30
  O19 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O19 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O13
  O11 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O7| O16
  O31 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O30
  O31 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O30
  O19 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O19 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O13
  O11 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O7| O16
  O31 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O30
  O31 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O30
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +4 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O11 | unspecified | O16 | unspecified | 1 | `(true && value:v4[unique:slot1:4] == const:1:4)` | must | 8 |
| address expression / delta +4 bytes | address calculation | O31 | unspecified | O30 | unspecified | 2 | `true` | must | 28 |
| exact bits | exact identity | O19 | [0,64) | O12 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O19 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O20 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O21 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O14 | unspecified | O15 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O22 | unspecified | O15 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O11 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O26 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O21 | unspecified | O17 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 8 |
| exact bits | exact identity | O17 | [0,32) | O18 | [0,32) | - | `true` | must | 9 |
| computed dependency | address calculation | O31 | unspecified | O30 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O32 | unspecified | O30 | unspecified | - | `true` | may | 27 |
| call argument | call argument transfer | O12 | [0,64) | O40 | [0,64) | 3 | `value:v4[unique:slot1:4] == const:1:4` | may | 6 |
| exact bits | call argument transfer | O12 | [0,64) | O40 | [0,64) | 3 | `value:v4[unique:slot1:4] == const:1:4` | may | 6 |
| call argument | call argument transfer | O40 | [0,64) | O31 | [0,64) | 4 | `true` | may | 36 |
| exact bits | call argument transfer | O40 | [0,64) | O31 | [0,64) | 4 | `true` | may | 36 |
| same object | exact identity | O19 | [0,64) | O12 | [0,64) | - | `true` | must | 0 |
| same object | call argument transfer | O12 | [0,64) | O40 | [0,64) | 3 | `value:v4[unique:slot1:4] == const:1:4` | may | 6 |
| same object | call argument transfer | O40 | [0,64) | O31 | [0,64) | 4 | `true` | may | 36 |
| subobject / delta +4 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O11 | unspecified | O16 | unspecified | 1 | `(true && value:v4[unique:slot1:4] == const:1:4)` | must | 8 |
| subobject / delta +4 bytes | address calculation | O31 | unspecified | O30 | unspecified | 2 | `true` | must | 28 |
| address expression / delta +4 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +4 bytes | address calculation | O19 | unspecified | O13 | unspecified | 3 | `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | may | 1 |
| address expression / delta +16 bytes | address calculation | O11 | unspecified | O16 | unspecified | 7 | `(true && value:v4[unique:slot1:4] == const:1:4)` | must | 7 |
| address expression / delta +4 bytes | address calculation | O31 | unspecified | O30 | unspecified | 2 | `true` | must | 27 |
| address expression / delta +4 bytes | address calculation | O31 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | may | 27 |
| subobject / delta +4 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +4 bytes | address calculation | O19 | unspecified | O13 | unspecified | 3 | `callsite(psm-function-sha256-v1-d2b19c52e995bee5925dad4adadd790d22c8d3c97ff230b601ae9dafaf873ac4,op=7) && (value:v4[unique:slot1:4] == const:1:4)` | may | 1 |
| subobject / delta +16 bytes | address calculation | O11 | unspecified | O16 | unspecified | 7 | `(true && value:v4[unique:slot1:4] == const:1:4)` | must | 7 |
| subobject / delta +4 bytes | address calculation | O31 | unspecified | O30 | unspecified | 2 | `true` | must | 27 |
| subobject / delta +4 bytes | address calculation | O31 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-eb6877a4f79b2811d879365efb4a4ad5b4b0a4829a4c0d90cb692dec175a3010,op=1) && (true)` | may | 27 |

## Independent machine oracle

### MUST

- The callee STORE is retained as the current discriminator source at the caller payload access.
- Both call hops are ordered from the guarded caller toward the STORE-owning function.
- Each hop names an exact full-width caller-to-callee storage substitution for the object base.

### MAY

- The invocation guard is path history; it does not imply that the callee still sees the old tag value.

### MUST NOT

- A caller guard is copied onto sibling callsites or another indirect target.
- A cross-function STORE is treated as an unconditional memory fact when its argument substitution is absent.

## Unresolved frontiers

- **local_store_not_proven_reaching** at `guarded_memory_state_caller/O3` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `guarded_memory_state_caller/O9` / G1 / context C9: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
