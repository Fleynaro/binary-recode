# S1_14PartialEaxAndTruncatedPointerKeepMachineRanges

Partial AL writes preserve high RAX bytes only under an explicit rule. An EAX write zero-extends only when the machine profile says so; without that rule the caller's old upper half is Unknown. A pointer narrowed to 32 bits and widened again stays an opaque, separate owner view.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1_14_partial_and_truncated_checked_v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 5 / 26 / 42 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 3 |
| Relations / fields / type uses / frontiers | 35 / 2 / 15 / 5 |
| Source instructions / exact encodings / observed bytes | 20 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_14_eax_without_write_rule` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `s1_14_partial_register_caller` | 0 / 10 | 0 B | partial | `unavailable` | 0 |
| `s1_14_truncated_pointer_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `s1_14_al_preserving_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `s1_14_eax_zero_extend_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `s1_14_eax_without_write_rule` at `ram:0xa51300` | unknown | unknown | s1_14_eax_without_write_rule.register-write-effects.v1; established: yes; return address: unknown B; stack pointer: unknown; preserved: none; volatile: none; register writes: none |
| `s1_14_partial_register_caller` at `ram:0xa51000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_14_truncated_pointer_reader` at `ram:0xa51400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_14_al_preserving_callee` at `ram:0xa51100` | unknown | unknown | s1_14_al_preserving_callee.register-write-effects.v1; established: yes; return address: unknown B; stack pointer: unknown; preserved: none; volatile: none; register writes: register:0x0:1 -> register:0x0:8 (preserve unwritten) |
| `s1_14_eax_zero_extend_callee` at `ram:0xa51200` | unknown | unknown | s1_14_eax_zero_extend_callee.register-write-effects.v1; established: yes; return address: unknown B; stack pointer: unknown; preserved: none; volatile: none; register writes: register:0x0:4 -> register:0x0:8 (zero extend) |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_14_partial_register_caller

Entry: `ram:0xa51000`; graph revision: 4; operations: 10; values: 14.

### Independent source-model oracle

```c
void s1_14_partial_register_caller(void) {
    RAX = 0x1122334455667788; s1_14_al_preserving_callee();
    RAX = 0x1122334455667788; s1_14_eax_zero_extend_callee();
    RAX = 0x1122334455667788; s1_14_eax_without_write_rule();
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51000 | 0 | COPY | register:0x0:8 | const:0x1122334455667788:8 |
| ram:0xa51001 | 0 | CALL | - | const:0xa51100:8 |
| ram:0xa51002 | 0 | COPY | unique:0xa51100:8 | register:0x0:8 |
| ram:0xa51003 | 0 | COPY | register:0x0:8 | const:0x1122334455667788:8 |
| ram:0xa51004 | 0 | CALL | - | const:0xa51200:8 |
| ram:0xa51005 | 0 | COPY | unique:0xa51108:8 | register:0x0:8 |
| ram:0xa51006 | 0 | COPY | register:0x0:8 | const:0x1122334455667788:8 |
| ram:0xa51007 | 0 | CALL | - | const:0xa51300:8 |
| ram:0xa51008 | 0 | COPY | unique:0xa51110:8 | register:0x0:8 |
| ram:0xa51009 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
  B_F0_3 -->|e4 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function s1_14_al_preserving_callee

Entry: `ram:0xa51100`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
uint64_t s1_14_al_preserving_callee(void) {
    // Low P-code writes AL; the explicit machine effect preserves RAX bits [8,64).
    return (old_RAX & ~0xffULL) | 0xaa;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51100 | 0 | COPY | register:0x0:1 | const:0xaa:1 |
| ram:0xa51101 | 0 | COPY | unique:0xa51200:8 | register:0x0:8 |
| ram:0xa51102 | 0 | RETURN | - | const:0x0:8 |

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

## Function s1_14_eax_zero_extend_callee

Entry: `ram:0xa51200`; graph revision: 2; operations: 3; values: 5.

### Independent source-model oracle

```c
uint64_t s1_14_eax_zero_extend_callee(void) {
    // The machine profile specifies that a 32-bit EAX write clears RAX bits [32,64).
    return (uint64_t)0xa1b2c3d4U;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51200 | 0 | COPY | register:0x0:4 | const:0xa1b2c3d4:4 |
| ram:0xa51201 | 0 | COPY | unique:0xa51300:8 | register:0x0:8 |
| ram:0xa51202 | 0 | RETURN | - | const:0x0:8 |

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

## Function s1_14_eax_without_write_rule

Entry: `ram:0xa51300`; graph revision: 3; operations: 3; values: 5.

### Independent source-model oracle

```c
uint64_t s1_14_eax_without_write_rule(void) {
    EAX = 0xa1b2c3d4U;
    // Full RAX high bits stay unknown because this fixture supplies no write rule.
    return unknown_RAX;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51300 | 0 | COPY | register:0x0:4 | const:0xa1b2c3d4:4 |
| ram:0xa51301 | 0 | COPY | unique:0xa51400:8 | register:0x0:8 |
| ram:0xa51302 | 0 | RETURN | - | const:0x0:8 |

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

## Function s1_14_truncated_pointer_reader

Entry: `ram:0xa51400`; graph revision: 5; operations: 7; values: 12.

### Independent source-model oracle

```c
void s1_14_truncated_pointer_reader(Wide *p) {
    (void)*(uint32_t *)((uintptr_t)p + 0x18);
    uint32_t low = (uint32_t)(uintptr_t)p;
    (void)*(uint32_t *)(uintptr_t)(low + 0x10);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51400 | 0 | INT_ADD | unique:0xa51500:8 | register:0x8:8, const:0x18:8 |
| ram:0xa51400 | 1 | LOAD | unique:0xa51508:4 | const:0x1:8, unique:0xa51500:8 |
| ram:0xa51400 | 2 | SUBPIECE | unique:0xa51510:4 | register:0x8:8, const:0x0:4 |
| ram:0xa51400 | 3 | INT_ZEXT | unique:0xa51518:8 | unique:0xa51510:4 |
| ram:0xa51400 | 4 | INT_ADD | unique:0xa51520:8 | unique:0xa51518:8, const:0x10:8 |
| ram:0xa51400 | 5 | LOAD | unique:0xa51528:4 | const:0x1:8, unique:0xa51520:8 |
| ram:0xa51400 | 6 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  ENTRY_F4 -->|entry e1| B_F4_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 24 | no |
| 2 | 6 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O5 (F0/V3) |
| 1 | O4 (F0/V2), O6 (F0/V4) |
| 2 | O18 (F1/V1), O22 (F1/V5) |
| 3 | O19 (F1/V2), O24 (F1/V7) |
| 4 | O20 (F1/V3), O26 (F1/V9) |
| 5 | O21 (F1/V4), O23 (F1/V6), O25 (F1/V8), O27 (F1/V10) |
| 6 | O54 (F3/V1), O56 (F3/V3) |
| 7 | O55 (F3/V2), O57 (F3/V4) |
| 8 | O63 (F4/V1), O65 (F4/V3) |
| 9 | O64 (F4/V2), O66 (F4/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O5 | `copy.same-width.bits.v1` |
| 1 | O4, O6 | `copy.same-width.bits.v1` |
| 2 | O18, O22 | `copy.same-width.bits.v1` |
| 3 | O19, O24 | `copy.same-width.bits.v1` |
| 4 | O20, O26 | `copy.same-width.bits.v1` |
| 5 | O21, O23, O25, O27 | `copy.same-width.bits.v1` |
| 6 | O54, O56 | `copy.same-width.bits.v1` |
| 7 | O55, O57 | `copy.same-width.bits.v1` |
| 8 | O63, O65 | `copy.same-width.bits.v1` |
| 9 | O64, O66 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x18/4B / R | F0 |
| S1 | G1 | 1 | no | +0x10/4B / R | F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O45 (s1_14_truncated_pointer_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O33 (s1_14_truncated_pointer_reader / op2)` |
| `O45 (s1_14_truncated_pointer_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O33 (s1_14_truncated_pointer_reader / op2)` |
| `O39 (s1_14_truncated_pointer_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O33 (s1_14_truncated_pointer_reader / op2)` |
| `O39 (s1_14_truncated_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O33 (s1_14_truncated_pointer_reader / op2)` |
| `O42 (s1_14_truncated_pointer_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O37 (s1_14_truncated_pointer_reader / op6)` |
| `O42 (s1_14_truncated_pointer_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O37 (s1_14_truncated_pointer_reader / op6)` |
| `O43 (s1_14_truncated_pointer_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O37 (s1_14_truncated_pointer_reader / op6)` |
| `O43 (s1_14_truncated_pointer_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O37 (s1_14_truncated_pointer_reader / op6)` |
| `O28 (s1_14_partial_register_caller / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O9 (s1_14_partial_register_caller / op2)` |
| `O29 (s1_14_partial_register_caller / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O12 (s1_14_partial_register_caller / op5)` |
| `O30 (s1_14_partial_register_caller / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O15 (s1_14_partial_register_caller / op8)` |
| `O39 (s1_14_truncated_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O33 (s1_14_truncated_pointer_reader / op2)` |
| `O43 (s1_14_truncated_pointer_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O37 (s1_14_truncated_pointer_reader / op6)` |
| `O45 (s1_14_truncated_pointer_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O33 (s1_14_truncated_pointer_reader / op2)` |
| `O42 (s1_14_truncated_pointer_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O37 (s1_14_truncated_pointer_reader / op6)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | O18 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F1 | O19 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O18["F1 / V1"]
  O19["F1 / V2"]
  O20["F1 / V3"]
  O21["F1 / V4"]
  O22["F1 / V5"]
  O23["F1 / V6"]
  O24["F1 / V7"]
  O25["F1 / V8"]
  O26["F1 / V9"]
  O27["F1 / V10"]
  O39["F2 / V1"]
  O40["F2 / V2"]
  O41["F2 / V3"]
  O42["F2 / V4"]
  O43["F2 / V5"]
  O44["F2 / V6"]
  O45["F2 / V7"]
  O46["F2 / V8"]
  O47["F2 / V9"]
  O48["F2 / V10"]
  O49["F2 / V11"]
  O54["F3 / V1"]
  O55["F3 / V2"]
  O56["F3 / V3"]
  O57["F3 / V4"]
  O63["F4 / V1"]
  O64["F4 / V2"]
  O65["F4 / V3"]
  O66["F4 / V4"]
  O45 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O33| O39
  O42 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O37| O43
  O5 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O0| O3
  O6 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O4
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O21
  O18 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O10| O22
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11| O23
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O24
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O14| O25
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O16| O26
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O39
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O39
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O33| O40
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O33| O40
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O41
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O41
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O42
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O43
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O43
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O37| O44
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O37| O44
  O56 -->|exact bits / exact identity / 0..8 to 0..8 / c- / boundary O51| O54
  O57 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O52| O55
  O65 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O60| O63
  O66 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O61| O64
  O57 -.->|call return / call return transfer / 0..64 to 0..64 / c1 / boundary O9| O18
  O57 -.->|exact bits / call return transfer / 0..64 to 0..64 / c1 / boundary O9| O18
  O66 -.->|call return / call return transfer / 0..64 to 0..64 / c2 / boundary O12| O19
  O66 -.->|exact bits / call return transfer / 0..64 to 0..64 / c2 / boundary O12| O19
  O45 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O33| O39
  O42 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O37| O43
  O45 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O32| O39
  O42 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O36| O43
  O45 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O32| O39
  O42 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O36| O43
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +24 bytes | address calculation | O45 | unspecified | O39 | unspecified | 0 | `true` | must | 33 |
| address expression / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 0 | `true` | must | 37 |
| exact bits | exact identity | O5 | [0,32) | O3 | [0,32) | - | `true` | must | 0 |
| exact bits | exact identity | O6 | [0,64) | O4 | [0,64) | - | `true` | must | 1 |
| exact bits | exact identity | O27 | [0,64) | O21 | [0,64) | - | `true` | must | 8 |
| exact bits | exact identity | O18 | [0,64) | O22 | [0,64) | - | `true` | must | 10 |
| exact bits | exact identity | O27 | [0,64) | O23 | [0,64) | - | `true` | must | 11 |
| exact bits | exact identity | O19 | [0,64) | O24 | [0,64) | - | `true` | must | 13 |
| exact bits | exact identity | O27 | [0,64) | O25 | [0,64) | - | `true` | must | 14 |
| exact bits | exact identity | O20 | [0,64) | O26 | [0,64) | - | `true` | must | 16 |
| computed dependency | address calculation | O45 | unspecified | O39 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O46 | unspecified | O39 | unspecified | - | `true` | may | 32 |
| computed dependency | memory load | O47 | unspecified | O40 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O39 | unspecified | O40 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O45 | unspecified | O41 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O48 | unspecified | O41 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O41 | unspecified | O42 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O42 | unspecified | O43 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O49 | unspecified | O43 | unspecified | - | `true` | may | 36 |
| computed dependency | memory load | O47 | unspecified | O44 | unspecified | - | `true` | may | 37 |
| computed dependency | memory load | O43 | unspecified | O44 | unspecified | - | `true` | may | 37 |
| exact bits | exact identity | O56 | [0,8) | O54 | [0,8) | - | `true` | must | 51 |
| exact bits | exact identity | O57 | [0,64) | O55 | [0,64) | - | `true` | must | 52 |
| exact bits | exact identity | O65 | [0,32) | O63 | [0,32) | - | `true` | must | 60 |
| exact bits | exact identity | O66 | [0,64) | O64 | [0,64) | - | `true` | must | 61 |
| call return | call return transfer | O57 | [0,64) | O18 | [0,64) | 1 | `target(s1_14_al_preserving_callee@ram:10817792)` | may | 9 |
| exact bits | call return transfer | O57 | [0,64) | O18 | [0,64) | 1 | `target(s1_14_al_preserving_callee@ram:10817792)` | may | 9 |
| call return | call return transfer | O66 | [0,64) | O19 | [0,64) | 2 | `target(s1_14_eax_zero_extend_callee@ram:10818048)` | may | 12 |
| exact bits | call return transfer | O66 | [0,64) | O19 | [0,64) | 2 | `target(s1_14_eax_zero_extend_callee@ram:10818048)` | may | 12 |
| subobject / delta +24 bytes | address calculation | O45 | unspecified | O39 | unspecified | 0 | `true` | must | 33 |
| subobject / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 0 | `true` | must | 37 |
| address expression / delta +24 bytes | address calculation | O45 | unspecified | O39 | unspecified | 0 | `true` | must | 32 |
| address expression / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 0 | `true` | must | 36 |
| subobject / delta +24 bytes | address calculation | O45 | unspecified | O39 | unspecified | 0 | `true` | must | 32 |
| subobject / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 0 | `true` | must | 36 |

## Independent machine oracle

### MUST

- AL composition keeps the callee's one-byte definition and the caller's seven high bytes.
- The declared EAX rule produces a full RAX composition whose high 32 bits are zero-extension bits.
- The unmodeled EAX case retains an Unknown remainder and excludes the caller's stale full-width value.
- The precise +0x18 read and truncated-pointer +0x10 read belong to distinct object groups.

### MAY

- The narrowed address has a locally exact +0x10 field offset, but its parent-object relationship remains unresolved.

### MUST NOT

- An EAX write preserves the caller's old high RAX bytes without a machine write rule.
- Truncating and re-extending a pointer proves identity with the original pointer.

## Unresolved frontiers

- **opaque_address_root** at `s1_14_truncated_pointer_reader/O6` / G1 / context C0: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **call_input_profile_missing** at `s1_14_partial_register_caller/O2`: The callee has no established ABI profile for mapping entry reads to call arguments.
- **call_input_profile_missing** at `s1_14_partial_register_caller/O5`: The callee has no established ABI profile for mapping entry reads to call arguments.
- **call_input_profile_missing** at `s1_14_partial_register_caller/O8`: The callee has no established ABI profile for mapping entry reads to call arguments.
- **candidate_may_modify_storage** at `s1_14_partial_register_caller/V3` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
