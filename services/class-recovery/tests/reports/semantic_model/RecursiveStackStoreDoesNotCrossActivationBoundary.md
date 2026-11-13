# RecursiveStackStoreDoesNotCrossActivationBoundary

A recursive function stores its depth in an RSP-relative local, recurses with a decremented depth, and has a distinct base-case STORE. Class Recovery exports an exact root-frame coordinate with its owning function attached; Global DFG must translate the physical address into the child frame and retain Unknown for any recursive memory history that is not proven.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `recursive-stack-activation-memory-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 14 / 18 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 59 / 3 / 56 / 4 |
| Source instructions / exact encodings / observed bytes | 14 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `recursive_stack_memory_activation` | 0 / 14 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `recursive_stack_memory_activation` at `ram:0xa21800` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function recursive_stack_memory_activation

Entry: `ram:0xa21800`; graph revision: 1; operations: 14; values: 18.

### Independent source-model oracle

```c
struct Frame { unsigned long long slot; };
unsigned long long recursive_frame(unsigned long long depth) {
    Frame local; local.slot = depth;
    if (depth == 0) { local.slot = 0x22; return 0; }
    recursive_frame(depth - 1);
    (void)local.slot;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21800 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21801 | 0 | INT_ADD | unique:0xa21900:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21802 | 0 | STORE | - | const:0x1:8, unique:0xa21900:8, register:0x10:8 |
| ram:0xa21803 | 0 | INT_EQUAL | unique:0xa21908:1 | register:0x10:8, const:0x0:8 |
| ram:0xa21804 | 0 | CBRANCH | - | const:0xa21820:8, unique:0xa21908:1 |
| ram:0xa21805 | 0 | INT_SUB | unique:0xa21910:8 | register:0x10:8, const:0x1:8 |
| ram:0xa21806 | 0 | COPY | register:0x10:8 | unique:0xa21910:8 |
| ram:0xa21807 | 0 | CALL | - | const:0xa21800:8, register:0x10:8 |
| ram:0xa21808 | 0 | LOAD | unique:0xa21918:8 | const:0x1:8, unique:0xa21900:8 |
| ram:0xa21809 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa2180a | 0 | RETURN | - | const:0x0:8 |
| ram:0xa21820 | 0 | STORE | - | const:0x1:8, unique:0xa21900:8, const:0x22:8 |
| ram:0xa21821 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21822 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_4
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `register:16:8 == const:0:8` | no |
| 3 | 1 | 2 | `register:16:8 != const:0:8` | no |
| 4 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | write | -32 | no |
| 2 | 9 | 8 bytes | read | -32 | yes |
| 3 | 12 | 8 bytes | write | -32 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O18 (F0/V5), O19 (F0/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O14, O21 | `integer.constant.quantity_update.v1` |
| 1 | O18, O19, O27 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && register:16:8 != const:0:8)` | must | machine observation |
| G0 | -32 | 8 bytes | whole access |  | write | integer (64 bits, may)<br/>integer (64 bits, may, C3: callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((true && register:16:8 != const:0:8)))<br/>integer (64 bits, must) | `true` | must | machine observation |
| G0 | -32 | 8 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:0:8)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | no | -0x20/8B / RW / integer | F0, F1, F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | stack frame activation | - | F0 / recursive_stack_memory_activation | must |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |

## Recursive stack activation uncertainty

A function-relative stack view in a recursive call component does not identify one runtime frame. Its observed fields remain useful layout evidence, but equal relative offsets across accesses do not prove exact alias or disjointness without an activation identity.

| Object view | Function scope | Observed fields | Alias certainty |
|---:|---|---:|---|
| G0 | F0 / recursive_stack_memory_activation | 3 | MAY / activation unresolved |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O17 (recursive_stack_memory_activation / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O3 (recursive_stack_memory_activation / op4)` |
| `O27 (recursive_stack_memory_activation / V14)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O3 (recursive_stack_memory_activation / op4)` |
| `O17 (recursive_stack_memory_activation / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O4 (recursive_stack_memory_activation / op5)` |
| `O18 (recursive_stack_memory_activation / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O5 (recursive_stack_memory_activation / op6)` |
| `O27 (recursive_stack_memory_activation / V14)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O5 (recursive_stack_memory_activation / op6)` |
| `O21 (recursive_stack_memory_activation / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O9 (recursive_stack_memory_activation / op10)` |
| `O14 (recursive_stack_memory_activation / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O9 (recursive_stack_memory_activation / op10)` |
| `O22 (recursive_stack_memory_activation / V9)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O12 (recursive_stack_memory_activation / op13)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O16 (recursive_stack_memory_activation / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O30 (recursive_stack_memory_activation / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O7 (recursive_stack_memory_activation / op8)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O15 (recursive_stack_memory_activation / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O14 (recursive_stack_memory_activation / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8))` | `O7 (recursive_stack_memory_activation / op8)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (recursive_stack_memory_activation / op3)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (recursive_stack_memory_activation / op9)` |
| `O23 (recursive_stack_memory_activation / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && register:16:8 == const:0:8)` | `O11 (recursive_stack_memory_activation / op12)` |
| `O15 (recursive_stack_memory_activation / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8))` | `O7 (recursive_stack_memory_activation / op8)` |
| `O19 (recursive_stack_memory_activation / V6)` | integer | 64 bits | whole value | lower alternative | none | may | - | `O6 (recursive_stack_memory_activation / op7)` |
| `O19 (recursive_stack_memory_activation / V6)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O6 (recursive_stack_memory_activation / op7)` |
| `O19 (recursive_stack_memory_activation / V6)` | integer | 64 bits | whole value | upper requirement | none | may | - | `O19 (recursive_stack_memory_activation / V6)` |
| `O19 (recursive_stack_memory_activation / V6)` | integer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((true && register:16:8 != const:0:8))` | `O7 (recursive_stack_memory_activation / op8)` |
| `O27 (recursive_stack_memory_activation / V14)` | integer | 64 bits | whole value | lower alternative | none | may | - | `O27 (recursive_stack_memory_activation / V14)` |
| `O27 (recursive_stack_memory_activation / V14)` | integer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((true && register:16:8 != const:0:8))` | `O7 (recursive_stack_memory_activation / op8)` |
| `O18 (recursive_stack_memory_activation / V5)` | integer | 64 bits | whole value | upper requirement | none | may | - | `O6 (recursive_stack_memory_activation / op7)` |
| `O18 (recursive_stack_memory_activation / V5)` | integer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((true && register:16:8 != const:0:8))` | `O6 (recursive_stack_memory_activation / op7)` |
| `O22 (recursive_stack_memory_activation / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && register:16:8 == const:0:8)` | `O12 (recursive_stack_memory_activation / op13)` |
| `O22 (recursive_stack_memory_activation / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O12 (recursive_stack_memory_activation / op13)` |
| `O22 (recursive_stack_memory_activation / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `(true && register:16:8 == const:0:8)` | `O12 (recursive_stack_memory_activation / op13)` |
| `O21 (recursive_stack_memory_activation / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `(callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8))) && ((true && register:16:8 != const:0:8))` | `O9 (recursive_stack_memory_activation / op10)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e3 | `!=` | O27 (64) | O28 (64) | O3 | may |
| C2 | 0 | yes | F0 | - | B1 | e2 | `==` | O27 (64) | O28 (64) | O3 | may |
| C3 | 0 | yes | F0 | O27 | B1 | e3 | `!=` | O27 (64) | O28 (64) | O3 | may |
| C4 | 0 | yes | F0 | O27 | B1 | e3 | `!=` | O27 (64) | O28 (64) | O3 | may |
| C7 | 0 | yes | F0 | - | B1 | e3 | `!=` | O27 (64) | O28 (64) | O3 | may |
| C8 | 0 | yes | F0 | - | B1 | e3 | `!=` | O27 (64) | O28 (64) | O3 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O27 (64) | O28 (64) | O3 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O27 (64) | O28 (64) | O3 | may |
| C11 | 0 | yes | F0 | - | B1 | e3 | `!=` | O27 (64) | O28 (64) | O3 | may |
| C11 | 0 | yes | F0 | - | B1 | e2 | `==` | O27 (64) | O28 (64) | O3 | may |
| C12 | 0 | yes | F0 | - | B1 | e2 | `==` | O27 (64) | O28 (64) | O3 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O14["F0 / V1"]
  O15["F0 / V2"]
  O16["F0 / V3"]
  O17["F0 / V4"]
  O18["F0 / V5"]
  O19["F0 / V6"]
  O20["F0 / V7"]
  O21["F0 / V8"]
  O22["F0 / V9"]
  O23["F0 / V10"]
  O24["F0 / V11"]
  O25["F0 / V12"]
  O26["F0 / V13"]
  O27["F0 / V14"]
  O28["F0 / V15"]
  O23 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O15
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O16
  O23 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O15
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O23 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O11| O15
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O11| O16
  O18 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O19
  O19 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary none| O27
  O26 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O5| O18
  O27 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O5| O18
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O16
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O16
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O17
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O17
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O18
  O27 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O5| O18
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O18
  O18 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O19
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O20
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O20
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O21
  O14 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O21
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O21
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O22
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O22
  O19 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O7| O27
  O19 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O7| O27
  O27 -.->|address expression / delta -1 bytes / address calculation / unspecified to unspecified / c3 / boundary O7| O18
  O15 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O7| O14
  O15 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O7| O14
  O15 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O7| O14
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O23
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O16
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O23
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O11| O23
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O11| O16
  O23 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O15
  O23 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O15
  O23 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O15
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O16
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O1| O16
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O1| O16
  O14 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c8 / boundary O9| O21
  O15 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c10 / boundary O12| O22
  O15 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c11 / boundary O12| O22
  O15 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c12 / boundary O12| O22
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O23
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O23
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O23
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O16
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O1| O16
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O1| O16
  O14 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c8 / boundary O9| O21
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c10 / boundary O12| O22
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c11 / boundary O12| O22
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c12 / boundary O12| O22
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -64 bytes | address calculation | O23 | unspecified | O15 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 0 | `true` | must | 2 |
| address expression / delta -64 bytes | address calculation | O23 | unspecified | O15 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 8 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 8 |
| address expression / delta -64 bytes | address calculation | O23 | unspecified | O15 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 11 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 11 |
| exact bits | exact identity | O18 | [0,64) | O19 | [0,64) | - | `(true && register:16:8 != const:0:8)` | may | 6 |
| exact bits | exact identity | O19 | [0,64) | O27 | [0,64) | - | `(true && register:16:8 != const:0:8)` | may | - |
| computed dependency | computed | O26 | [0,64) | O18 | [0,64) | - | `(true && register:16:8 != const:0:8)` | may | 5 |
| computed dependency | computed | O27 | [0,64) | O18 | [0,64) | - | `(true && register:16:8 != const:0:8)` | may | 5 |
| computed dependency | address calculation | O23 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O24 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O15 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O25 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O27 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O28 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O27 | unspecified | O18 | unspecified | - | `true` | may | 5 |
| semantic quantity | computed | O27 | unspecified | O18 | unspecified | - | `true` | hypothesis | 5 |
| computed dependency | computed | O26 | unspecified | O18 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O18 | [0,64) | O19 | [0,64) | - | `true` | must | 6 |
| computed dependency | memory load | O26 | unspecified | O20 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O16 | unspecified | O20 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O14 | unspecified | O21 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O14 | unspecified | O21 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O24 | unspecified | O21 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O15 | unspecified | O22 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O24 | unspecified | O22 | unspecified | - | `true` | may | 12 |
| call argument | call argument transfer | O19 | [0,64) | O27 | [0,64) | 3 | `(true && register:16:8 != const:0:8)` | may | 7 |
| exact bits | call argument transfer | O19 | [0,64) | O27 | [0,64) | 3 | `(true && register:16:8 != const:0:8)` | may | 7 |
| address expression / delta -1 bytes | address calculation | O27 | unspecified | O18 | unspecified | 3 | `(true && register:16:8 != const:0:8)` | may | 7 |
| call return | call return transfer | O15 | [0,64) | O14 | [0,64) | 4 | `(target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8)` | may | 7 |
| exact bits | call return transfer | O15 | [0,64) | O14 | [0,64) | 4 | `(target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8)` | may | 7 |
| same object | call return transfer | O15 | [0,64) | O14 | [0,64) | 4 | `(target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8)` | may | 7 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O23 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O23 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 8 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 8 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O23 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 11 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 11 |
| address expression / delta -64 bytes | address calculation | O23 | unspecified | O15 | unspecified | 0 | `true` | must | 0 |
| address expression / delta -64 bytes | address calculation | O23 | unspecified | O15 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 0 |
| address expression / delta -64 bytes | address calculation | O23 | unspecified | O15 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 0 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 1 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 1 |
| address expression / delta +64 bytes | address calculation | O14 | unspecified | O21 | unspecified | 8 | `(callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8))) && ((true && register:16:8 != const:0:8))` | may | 9 |
| address expression / delta +64 bytes | address calculation | O15 | unspecified | O22 | unspecified | 10 | `(true && register:16:8 == const:0:8)` | must | 12 |
| address expression / delta +64 bytes | address calculation | O15 | unspecified | O22 | unspecified | 11 | `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | must | 12 |
| address expression / delta +64 bytes | address calculation | O15 | unspecified | O22 | unspecified | 12 | `(true && register:16:8 == const:0:8)` | must | 12 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O23 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O23 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 0 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O23 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 0 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `(true && register:16:8 != const:0:8)` | must | 1 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O16 | unspecified | 2 | `(true && register:16:8 == const:0:8)` | must | 1 |
| subobject / delta +64 bytes | address calculation | O14 | unspecified | O21 | unspecified | 8 | `(callsite(psm-function-sha256-v1-eb6db383ae5f2afc87bd4254edf74804057e88849a92e0990766518f59368e14,op=8) && ((target(recursive_stack_memory_activation@ram:10622976) && register:16:8 != const:0:8))) && ((true && register:16:8 != const:0:8))` | may | 9 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O22 | unspecified | 10 | `(true && register:16:8 == const:0:8)` | must | 12 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O22 | unspecified | 11 | `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | must | 12 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O22 | unspecified | 12 | `(true && register:16:8 == const:0:8)` | must | 12 |

## Independent machine oracle

### MUST

- Class Recovery exports a root-query stack coordinate while retaining its static activation owner.
- The exact root-local STORE resolves before recursion, while the post-call query remains an explicit Unknown frontier.
- Global DFG retains an explicit incomplete route at the deeper recursive activation.
- The recursive base-case constant is never a MUST value for the root activation.

### MAY

- The exported static frame coordinate uniquely identifies every recursive activation.

### MUST NOT

- A function-relative stack offset is a unique runtime object across recursive activations.
- The base-case STORE value is MUST at the root LOAD.

## Unresolved frontiers

- **recursive_stack_activation_identity_unknown** at `recursive_stack_memory_activation/O3` / G0 / context C0: This stack view belongs to a recursive call-graph component. Its function-relative frame coordinates are reusable evidence, but the model does not identify one dynamic activation.
- **call_depth_budget** at `recursive_stack_memory_activation/O3` / context C0: Backward transparent value flow could not reach a complete source for the stored value.
- **discriminator_context_incomplete** at `recursive_stack_memory_activation/V10` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_call_or_memory_history** at `recursive_stack_memory_activation/O9` / G0 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.


## Recursive stack activation query

The production overlay exports **3** recursive-frame rows with the function owner attached. A query before the recursive CALL remains in the root activation and resolves the earlier STORE with certainty **must**. Across the recursive edge, Global DFG translates that same physical address from `entry RSP - 0x20` to `callee entry RSP + 0x28`: the caller's live RSP is `entry RSP - 0x40`, and CALL pushes an 8-byte return address. The post-call LOAD remains **partial** with reason `unknown_call_or_memory_history` because the bounded recursive memory history is still incomplete. The caller's earlier STORE is retained after the call: **yes** (certainty: **must**). The base-case constant `0x22` is present as a candidate: **no** (certainty: **not available**); it is never promoted to MUST for the root object.

```mermaid
flowchart LR
    root["Root activation<br/>object at entry RSP - 0x20"] --> root_store["Root STORE<br/>incoming depth"]
    root_store --> root_candidate["Root pre-call candidate<br/>certainty: must"]
    root --> caller_sp["At recursive CALL<br/>live RSP = entry - 0x40"]
    caller_sp --> recursive_call["CALL pushes 8-byte return address"]
    recursive_call --> child["Child entry RSP = root entry - 0x48"]
    child -->|"same physical address: +0x28"| child_query["Bound query address<br/>child entry RSP + 0x28"]
    child --> child_local["Child local slot<br/>child entry RSP - 0x20"]
    child_local -. "different physical address" .-> unknown["Recursive history remains partial<br/>must not merge frames"]
    child_query --> unknown
    child_local --> base_store["Base-case STORE<br/>writes 0x22"]
    base_store -. "not the root object" .-> unknown
```
