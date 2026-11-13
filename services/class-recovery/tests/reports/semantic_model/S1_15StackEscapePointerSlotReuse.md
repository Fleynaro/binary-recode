# S1_15StackEscapePointerSlotReuse

An RSP-relative slot is reused after an unknown-effect call, a local object's address is published through global memory and later observed by a second function, and a spilled receiver remains separate from its +0x20 object field. The stack-address route demonstrates provenance only; it does not claim the local remains alive after its publisher returns. The graphs omit RBP and retain exact frame and cross-function routes.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-15-stack-origin-lifetimes-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 27 / 43 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 10 / 9 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 1 |
| Relations / fields / type uses / frontiers | 100 / 10 / 91 / 9 |
| Source instructions / exact encodings / observed bytes | 27 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `receiver_spill_and_object_field` | 0 / 8 | 0 B | partial | `unavailable` | 0 |
| `stack_address_escape_reader` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `stack_slot_reuse_after_unknown_effect` | 0 / 8 | 0 B | partial | `unavailable` | 0 |
| `stack_address_escape_publisher` | 0 / 7 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `receiver_spill_and_object_field` at `ram:0xa21300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_address_escape_reader` at `ram:0xa21200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `stack_slot_reuse_after_unknown_effect` at `ram:0xa21000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_address_escape_publisher` at `ram:0xa21100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function stack_slot_reuse_after_unknown_effect

Entry: `ram:0xa21000`; graph revision: 1; operations: 8; values: 12.

### Independent source-model oracle

```c
void reuse_stack_slot(void) {
    unsigned long long first = 1;
    opaque_call();
    unsigned long long second = 2;
    (void)second;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21000 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21001 | 0 | INT_ADD | unique:0xa21100:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21002 | 0 | STORE | - | const:0x1:8, unique:0xa21100:8, const:0x1:8 |
| ram:0xa21003 | 0 | CALL | - | const:0xdead7000:8 |
| ram:0xa21004 | 0 | STORE | - | const:0x1:8, unique:0xa21100:8, const:0x2:8 |
| ram:0xa21005 | 0 | LOAD | unique:0xa21108:8 | const:0x1:8, unique:0xa21100:8 |
| ram:0xa21006 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21007 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | write | -32 | no |
| 2 | 5 | 8 bytes | write | -32 | yes |
| 3 | 6 | 8 bytes | read | -32 | yes |

## Function stack_address_escape_publisher

Entry: `ram:0xa21100`; graph revision: 2; operations: 7; values: 12.

### Independent source-model oracle

```c
struct LocalRecord { unsigned long long escaped_field; };
LocalRecord *shared_local;
void publish_stack_address(void) {
    LocalRecord local; local.escaped_field = 0x1234;
    shared_local = &local;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21100 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21101 | 0 | INT_ADD | unique:0xa21200:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21102 | 0 | INT_ADD | unique:0xa21208:8 | unique:0xa21200:8, const:0x8:8 |
| ram:0xa21103 | 0 | STORE | - | const:0x1:8, unique:0xa21208:8, const:0x1234:8 |
| ram:0xa21104 | 0 | STORE | - | const:0x1:8, const:0xb02000:8, unique:0xa21200:8 |
| ram:0xa21105 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21106 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 4 | 8 bytes | write | -24 | no |
| 2 | 5 | 8 bytes | write | 0 | no |

## Function stack_address_escape_reader

Entry: `ram:0xa21200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
// The later machine-level observation may use a dangling pointer; it is not a lifetime-validity claim.
unsigned long long consume_escaped_local(void) {
    return shared_local->escaped_field;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21200 | 0 | LOAD | unique:0xa21300:8 | const:0x1:8, const:0xb02000:8 |
| ram:0xa21201 | 0 | INT_ADD | unique:0xa21308:8 | unique:0xa21300:8, const:0x8:8 |
| ram:0xa21202 | 0 | LOAD | unique:0xa21310:8 | const:0x1:8, unique:0xa21308:8 |
| ram:0xa21203 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |
| 2 | 3 | 8 bytes | read | 8 | no |

## Function receiver_spill_and_object_field

Entry: `ram:0xa21300`; graph revision: 4; operations: 8; values: 12.

### Independent source-model oracle

```c
struct Receiver { unsigned int field_0x20; };
unsigned int receiver_method(Receiver *self) {
    Receiver *saved = self;
    return saved->field_0x20;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21300 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21301 | 0 | INT_ADD | unique:0xa21400:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21302 | 0 | STORE | - | const:0x1:8, unique:0xa21400:8, register:0x8:8 |
| ram:0xa21303 | 0 | LOAD | unique:0xa21408:8 | const:0x1:8, unique:0xa21400:8 |
| ram:0xa21304 | 0 | INT_ADD | unique:0xa21410:8 | unique:0xa21408:8, const:0x20:8 |
| ram:0xa21305 | 0 | LOAD | unique:0xa21418:4 | const:0x1:8, unique:0xa21410:8 |
| ram:0xa21306 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21307 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | write | -24 | no |
| 2 | 4 | 8 bytes | read | -24 | no |
| 3 | 6 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O39, O43 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | -24 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | -24 | 8 bytes | whole access |  | write | data pointer (64 bits, may, C0: true) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C3: true)<br/>data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | write | data pointer (64 bits, may, C1: true)<br/>data pointer (64 bits, may, C3: true)<br/>data pointer (64 bits, must, C3: true) | `true` | must | machine observation |
| G3 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | -32 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G5 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | -32 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G6 | -24 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | -0x18/8B / RW / data pointer | F0, F1 |
| S1 | G1 | 1 | yes | +0x20/4B / R | F2 |
| S2 | G2 | 1 | yes | +0x0/8B / RW / data pointer | F3, F9 |
| S3 | G3 | 1 | yes | +0x8/8B / R | F4 |
| S4 | G4 | 1 | yes | -0x20/8B / W | F5 |
| S5 | G5 | 1 | no | -0x20/8B / RW | F6, F7 |
| S6 | G6 | 1 | yes | -0x18/8B / W | F8 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | stack frame activation | - | F0 / receiver_spill_and_object_field | must |
| G1 | unknown origin | - | - | unknown |
| G2 | absolute addressed storage | ram:0xb02000 | - | must |
| G3 | unknown origin | - | - | unknown |
| G4 | stack frame activation | - | F2 / stack_slot_reuse_after_unknown_effect | must |
| G5 | stack frame activation | - | F2 / stack_slot_reuse_after_unknown_effect | must |
| G6 | stack frame activation | - | F3 / stack_address_escape_publisher | must |
| G7 | unknown origin | - | - | unknown |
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
| G18 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O14 (receiver_spill_and_object_field / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O14 (receiver_spill_and_object_field / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O9 (receiver_spill_and_object_field / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O9 (receiver_spill_and_object_field / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O14 (receiver_spill_and_object_field / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (receiver_spill_and_object_field / op4)` |
| `O14 (receiver_spill_and_object_field / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (receiver_spill_and_object_field / op4)` |
| `O9 (receiver_spill_and_object_field / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (receiver_spill_and_object_field / op4)` |
| `O9 (receiver_spill_and_object_field / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (receiver_spill_and_object_field / op4)` |
| `O10 (receiver_spill_and_object_field / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (receiver_spill_and_object_field / op6)` |
| `O10 (receiver_spill_and_object_field / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (receiver_spill_and_object_field / op6)` |
| `O11 (receiver_spill_and_object_field / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (receiver_spill_and_object_field / op6)` |
| `O11 (receiver_spill_and_object_field / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (receiver_spill_and_object_field / op6)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (stack_address_escape_reader / op3)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (stack_address_escape_reader / op3)` |
| `O25 (stack_address_escape_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (stack_address_escape_reader / op3)` |
| `O25 (stack_address_escape_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (stack_address_escape_reader / op3)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O35 (stack_slot_reuse_after_unknown_effect / op5)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O35 (stack_slot_reuse_after_unknown_effect / op5)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O35 (stack_slot_reuse_after_unknown_effect / op5)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O35 (stack_slot_reuse_after_unknown_effect / op5)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O36 (stack_slot_reuse_after_unknown_effect / op6)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O36 (stack_slot_reuse_after_unknown_effect / op6)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O36 (stack_slot_reuse_after_unknown_effect / op6)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O36 (stack_slot_reuse_after_unknown_effect / op6)` |
| `O62 (stack_address_escape_publisher / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O62 (stack_address_escape_publisher / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O60 (stack_address_escape_publisher / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O60 (stack_address_escape_publisher / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O13 (receiver_spill_and_object_field / V6)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O6 (receiver_spill_and_object_field / op7)` |
| `O43 (stack_slot_reuse_after_unknown_effect / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O37 (stack_slot_reuse_after_unknown_effect / op7)` |
| `O39 (stack_slot_reuse_after_unknown_effect / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O37 (stack_slot_reuse_after_unknown_effect / op7)` |
| `O61 (stack_address_escape_publisher / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O56 (stack_address_escape_publisher / op6)` |
| `O9 (receiver_spill_and_object_field / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O9 (receiver_spill_and_object_field / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (receiver_spill_and_object_field / op4)` |
| `O11 (receiver_spill_and_object_field / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (receiver_spill_and_object_field / op6)` |
| `O25 (stack_address_escape_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O22 (stack_address_escape_reader / op3)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O35 (stack_slot_reuse_after_unknown_effect / op5)` |
| `O41 (stack_slot_reuse_after_unknown_effect / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O36 (stack_slot_reuse_after_unknown_effect / op6)` |
| `O48 (stack_slot_reuse_after_unknown_effect / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O34 (stack_slot_reuse_after_unknown_effect / op4)` |
| `O60 (stack_address_escape_publisher / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O8 (receiver_spill_and_object_field / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O8 (receiver_spill_and_object_field / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O20 (stack_address_escape_reader / op1)` |
| `O40 (stack_slot_reuse_after_unknown_effect / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O40 (stack_slot_reuse_after_unknown_effect / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O58 (stack_address_escape_publisher / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O8 (receiver_spill_and_object_field / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O8 (receiver_spill_and_object_field / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O10 (receiver_spill_and_object_field / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (receiver_spill_and_object_field / op6)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O22 (stack_address_escape_reader / op3)` |
| `O40 (stack_slot_reuse_after_unknown_effect / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O40 (stack_slot_reuse_after_unknown_effect / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O58 (stack_address_escape_publisher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O58 (stack_address_escape_publisher / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O14 (receiver_spill_and_object_field / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O14 (receiver_spill_and_object_field / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O20 (stack_address_escape_reader / op1)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O44 (stack_slot_reuse_after_unknown_effect / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O33 (stack_slot_reuse_after_unknown_effect / op3)` |
| `O58 (stack_address_escape_publisher / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O62 (stack_address_escape_publisher / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `true` | `O20 (stack_address_escape_reader / op1)` |
| `O58 (stack_address_escape_publisher / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O62 (stack_address_escape_publisher / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O25 (stack_address_escape_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O22 (stack_address_escape_reader / op3)` |
| `O62 (stack_address_escape_publisher / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O25 (stack_address_escape_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `true` | `O21 (stack_address_escape_reader / op2)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `true` | `O21 (stack_address_escape_reader / op2)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `true` | `O21 (stack_address_escape_reader / op2)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O53 (stack_address_escape_publisher / op3)` |
| `O13 (receiver_spill_and_object_field / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (receiver_spill_and_object_field / op7)` |
| `O61 (stack_address_escape_publisher / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O56 (stack_address_escape_publisher / op6)` |
| `O60 (stack_address_escape_publisher / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O53 (stack_address_escape_publisher / op3)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `true` | `O20 (stack_address_escape_reader / op1)` |
| `O59 (stack_address_escape_publisher / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `true` | `O20 (stack_address_escape_reader / op1)` |
| `O58 (stack_address_escape_publisher / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O62 (stack_address_escape_publisher / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `true` | `O54 (stack_address_escape_publisher / op4)` |
| `O10 (receiver_spill_and_object_field / V3)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O3 (receiver_spill_and_object_field / op4)` |
| `O10 (receiver_spill_and_object_field / V3)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O3 (receiver_spill_and_object_field / op4)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O20 (stack_address_escape_reader / op1)` |
| `O24 (stack_address_escape_reader / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O20 (stack_address_escape_reader / op1)` |
| `O18 (receiver_spill_and_object_field / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |
| `O18 (receiver_spill_and_object_field / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O2 (receiver_spill_and_object_field / op3)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O8["F0 / V1"]
  O9["F0 / V2"]
  O10["F0 / V3"]
  O11["F0 / V4"]
  O12["F0 / V5"]
  O13["F0 / V6"]
  O14["F0 / V7"]
  O15["F0 / V8"]
  O16["F0 / V9"]
  O17["F0 / V10"]
  O18["F0 / V11"]
  O24["F1 / V1"]
  O25["F1 / V2"]
  O26["F1 / V3"]
  O27["F1 / V4"]
  O28["F1 / V5"]
  O29["F1 / V6"]
  O39["F2 / V1"]
  O40["F2 / V2"]
  O41["F2 / V3"]
  O42["F2 / V4"]
  O43["F2 / V5"]
  O44["F2 / V6"]
  O45["F2 / V7"]
  O46["F2 / V8"]
  O47["F2 / V9"]
  O58["F3 / V1"]
  O59["F3 / V2"]
  O60["F3 / V3"]
  O61["F3 / V4"]
  O62["F3 / V5"]
  O63["F3 / V6"]
  O64["F3 / V7"]
  O65["F3 / V8"]
  O68["F3 / V11"]
  O14 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O8 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O9
  O14 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O8 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O9
  O10 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O11
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O25
  O44 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O40
  O40 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O41
  O44 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O40
  O40 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O41
  O44 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O36| O40
  O40 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O36| O41
  O62 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c3 / boundary O54| O58
  O58 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O54| O59
  O59 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O54| O60
  O28 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O68
  O58 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O52| O59
  O62 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O51| O58
  O63 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O51| O58
  O64 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O52| O59
  O59 -.->|exact bits / memory load / 0..64 to 0..64 / c- / boundary O20| O24
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O9
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O9
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O10
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O10
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O11
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O11
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O12
  O8 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O13
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O13
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O24
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O24
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O25
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O25
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O26
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O26
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O40
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O40
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O41
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O41
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O36| O42
  O41 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O36| O42
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O37| O43
  O39 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O37| O43
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O37| O43
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O51| O58
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O51| O58
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O52| O59
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O52| O59
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O60
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O60
  O58 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O61
  O63 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O61
  O59 -.->|same object / memory load / 0..64 to 0..64 / c- / boundary O20| O24
  O8 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O14
  O8 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O9
  O8 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O14
  O8 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O9
  O10 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O11
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O25
  O40 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O44
  O40 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O41
  O40 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O44
  O40 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O41
  O40 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O36| O44
  O40 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O36| O41
  O58 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O54| O62
  O58 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O54| O59
  O59 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O54| O60
  O14 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O8 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O10 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O8 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O25
  O24 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O25
  O44 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O40
  O40 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O32| O41
  O62 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c3 / boundary O51| O58
  O58 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O52| O59
  O59 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O53| O60
  O59 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O53| O60
  O58 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O56| O61
  O8 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O14
  O8 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O10 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O8 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O25
  O24 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O25
  O40 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O44
  O40 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O32| O41
  O58 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O51| O62
  O58 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O52| O59
  O59 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O53| O60
  O59 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O53| O60
  O58 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O56| O61
  O18 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O10
  O59 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O24
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -56 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 2 |
| address expression / delta -56 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +32 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O25 | unspecified | 1 | `true` | must | 22 |
| address expression / delta -64 bytes | address calculation | O44 | unspecified | O40 | unspecified | 2 | `true` | must | 33 |
| address expression / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 33 |
| address expression / delta -64 bytes | address calculation | O44 | unspecified | O40 | unspecified | 2 | `true` | must | 35 |
| address expression / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 35 |
| address expression / delta -64 bytes | address calculation | O44 | unspecified | O40 | unspecified | 2 | `true` | must | 36 |
| address expression / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 36 |
| address expression / delta -64 bytes | address calculation | O62 | unspecified | O58 | unspecified | 3 | `true` | must | 54 |
| address expression / delta +32 bytes | address calculation | O58 | unspecified | O59 | unspecified | 3 | `true` | must | 54 |
| address expression / delta +8 bytes | address calculation | O59 | unspecified | O60 | unspecified | 3 | `true` | must | 54 |
| same object | unspecified | O28 | unspecified | O68 | unspecified | - | `true` | must | - |
| computed dependency | computed | O58 | [0,64) | O59 | [0,64) | - | `true` | must | 52 |
| computed dependency | computed | O62 | [0,64) | O58 | [0,64) | - | `true` | must | 51 |
| computed dependency | computed | O63 | [0,64) | O58 | [0,64) | - | `true` | must | 51 |
| computed dependency | computed | O64 | [0,64) | O59 | [0,64) | - | `true` | must | 52 |
| exact bits | memory load | O59 | [0,64) | O24 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 20 |
| computed dependency | address calculation | O14 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O15 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O16 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O17 | unspecified | O10 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O16 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O17 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O8 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O15 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O27 | unspecified | O24 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O28 | unspecified | O24 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O24 | unspecified | O25 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O29 | unspecified | O25 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O27 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O25 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O44 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O45 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O40 | unspecified | O41 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O46 | unspecified | O41 | unspecified | - | `true` | may | 32 |
| computed dependency | memory load | O47 | unspecified | O42 | unspecified | - | `true` | may | 36 |
| computed dependency | memory load | O41 | unspecified | O42 | unspecified | - | `true` | may | 36 |
| computed dependency | computed | O39 | unspecified | O43 | unspecified | - | `true` | may | 37 |
| semantic quantity | computed | O39 | unspecified | O43 | unspecified | - | `true` | hypothesis | 37 |
| computed dependency | computed | O45 | unspecified | O43 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O62 | unspecified | O58 | unspecified | - | `true` | may | 51 |
| computed dependency | address calculation | O63 | unspecified | O58 | unspecified | - | `true` | may | 51 |
| computed dependency | address calculation | O58 | unspecified | O59 | unspecified | - | `true` | may | 52 |
| computed dependency | address calculation | O64 | unspecified | O59 | unspecified | - | `true` | may | 52 |
| computed dependency | address calculation | O59 | unspecified | O60 | unspecified | - | `true` | may | 53 |
| computed dependency | address calculation | O65 | unspecified | O60 | unspecified | - | `true` | may | 53 |
| computed dependency | computed | O58 | unspecified | O61 | unspecified | - | `true` | may | 56 |
| computed dependency | computed | O63 | unspecified | O61 | unspecified | - | `true` | may | 56 |
| same object | memory load | O59 | [0,64) | O24 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 20 |
| subobject / delta +56 bytes | address calculation | O8 | unspecified | O14 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +56 bytes | address calculation | O8 | unspecified | O14 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +32 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O25 | unspecified | 1 | `true` | must | 22 |
| subobject / delta +64 bytes | address calculation | O40 | unspecified | O44 | unspecified | 2 | `true` | must | 33 |
| subobject / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 33 |
| subobject / delta +64 bytes | address calculation | O40 | unspecified | O44 | unspecified | 2 | `true` | must | 35 |
| subobject / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 35 |
| subobject / delta +64 bytes | address calculation | O40 | unspecified | O44 | unspecified | 2 | `true` | must | 36 |
| subobject / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 36 |
| subobject / delta +64 bytes | address calculation | O58 | unspecified | O62 | unspecified | 3 | `true` | must | 54 |
| subobject / delta +32 bytes | address calculation | O58 | unspecified | O59 | unspecified | 3 | `true` | must | 54 |
| subobject / delta +8 bytes | address calculation | O59 | unspecified | O60 | unspecified | 3 | `true` | must | 54 |
| address expression / delta -56 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +56 bytes | address calculation | O8 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O25 | unspecified | 1 | `true` | must | 21 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O25 | unspecified | 3 | `true` | may | 21 |
| address expression / delta -64 bytes | address calculation | O44 | unspecified | O40 | unspecified | 2 | `true` | must | 31 |
| address expression / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 32 |
| address expression / delta -64 bytes | address calculation | O62 | unspecified | O58 | unspecified | 3 | `true` | must | 51 |
| address expression / delta +32 bytes | address calculation | O58 | unspecified | O59 | unspecified | 3 | `true` | must | 52 |
| address expression / delta +8 bytes | address calculation | O59 | unspecified | O60 | unspecified | 1 | `true` | may | 53 |
| address expression / delta +8 bytes | address calculation | O59 | unspecified | O60 | unspecified | 3 | `true` | must | 53 |
| address expression / delta +64 bytes | address calculation | O58 | unspecified | O61 | unspecified | 3 | `true` | must | 56 |
| subobject / delta +56 bytes | address calculation | O8 | unspecified | O14 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +56 bytes | address calculation | O8 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O25 | unspecified | 1 | `true` | must | 21 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O25 | unspecified | 3 | `true` | may | 21 |
| subobject / delta +64 bytes | address calculation | O40 | unspecified | O44 | unspecified | 2 | `true` | must | 31 |
| subobject / delta +32 bytes | address calculation | O40 | unspecified | O41 | unspecified | 2 | `true` | must | 32 |
| subobject / delta +64 bytes | address calculation | O58 | unspecified | O62 | unspecified | 3 | `true` | must | 51 |
| subobject / delta +32 bytes | address calculation | O58 | unspecified | O59 | unspecified | 3 | `true` | must | 52 |
| subobject / delta +8 bytes | address calculation | O59 | unspecified | O60 | unspecified | 1 | `true` | may | 53 |
| subobject / delta +8 bytes | address calculation | O59 | unspecified | O60 | unspecified | 3 | `true` | must | 53 |
| subobject / delta +64 bytes | address calculation | O58 | unspecified | O61 | unspecified | 3 | `true` | must | 56 |
| type assignability | unspecified | O18 | unspecified | O10 | unspecified | - | `true` | may | - |
| type assignability | unspecified | O59 | unspecified | O24 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The first and later accesses use the same exact entry-RSP-relative slot at -0x20.
- The unresolved direct call creates a possible lifetime boundary, and the later access is kept in a separate stack-object view with an explicit lifetime frontier.
- The publisher stores the exact local stack base in an absolute global pointer slot; forward traversal reaches the reader's loaded pointer and +0x08 field access.
- The receiver spill at -0x18 has a stack-frame origin while the receiver's +0x20 field is a separate object view.
- Frame-pointer omission is visible in the raw P-code: no operation reads or writes RBP.

### MAY

- The reader may retain the publisher activation as the escaped pointer's stack origin when the value-flow evidence supports that interpretation; returning or storing a stack address does not make it a heap object.
- The reader's machine-level LOAD demonstrates where the escaped value flows, not that the local object remains alive after the publisher returns.

### MUST NOT

- Equal RSP-relative coordinates before and after an unknown-effect boundary are one uninterrupted object lifetime.
- The global pointer slot itself is the stack object or has the stack object's +0x08 field.
- The receiver spill at -0x18 is a field of the object reached through RCX.
- An RSP-only fixture contains an RBP-based address or stack-field coordinate.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `stack_slot_reuse_after_unknown_effect/O5` / G5 / context C2: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **no_caller_for_implicit_entry** at `receiver_spill_and_object_field/O3` / context C0: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `stack_address_escape_publisher/O5` / context C3: Backward transparent value flow could not reach a complete source for the stored value.
- **global_memory_order_unknown** at `stack_address_escape_publisher/O5` / context C3: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **call_target_unresolved** at `stack_slot_reuse_after_unknown_effect/O4`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `stack_slot_reuse_after_unknown_effect/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **unknown_memory_endianness** at `receiver_spill_and_object_field/O4` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **pointer_value_not_constant** at `receiver_spill_and_object_field/O6` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_memory_endianness** at `stack_slot_reuse_after_unknown_effect/O6` / G5 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
