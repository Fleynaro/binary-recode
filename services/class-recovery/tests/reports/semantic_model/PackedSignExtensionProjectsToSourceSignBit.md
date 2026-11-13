# PackedSignExtensionProjectsToSourceSignBit

The upper byte selected from a sign-extended one-byte LOAD depends on its original sign bit. The model projects the consumed source bit back to physical memory while retaining the one-to-many sign-extension relation as conservative support rather than bit equality.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `packed-sign-extension-reader-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 9 / 14 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 25 / 2 / 27 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `packed_sign_extension_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `packed_sign_extension_reader` at `ram:0x821c00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function packed_sign_extension_reader

Entry: `ram:0x821c00`; graph revision: 1; operations: 9; values: 14.

### Independent source-model oracle

```c
int read_signed_extension_bits(const unsigned char *p) {
    signed char raw = *(const signed char *)((const char *)p + 0x38);
    unsigned int extended = (unsigned int)(int)raw;
    return (extended >> 8) & 0xff;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821c00 | 0 | INT_ADD | unique:0x821d00:8 | register:0x8:8, const:0x38:8 |
| ram:0x821c00 | 1 | LOAD | unique:0x821d08:1 | const:0x1:8, unique:0x821d00:8 |
| ram:0x821c00 | 2 | INT_SEXT | unique:0x821d10:4 | unique:0x821d08:1 |
| ram:0x821c00 | 3 | INT_RIGHT | unique:0x821d18:4 | unique:0x821d10:4, const:0x8:4 |
| ram:0x821c00 | 4 | INT_AND | unique:0x821d20:4 | unique:0x821d18:4, const:0xff:4 |
| ram:0x821c00 | 5 | INT_ADD | unique:0x821d28:4 | unique:0x821d20:4, const:0x1:4 |
| ram:0x821c00 | 6 | INT_ZEXT | unique:0x821d30:8 | unique:0x821d28:4 |
| ram:0x821c00 | 7 | COPY | register:0x0:8 | unique:0x821d30:8 |
| ram:0x821c00 | 8 | RETURN | - | register:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  ENTRY_F0 -->|entry e1| B_F0_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 1 bytes | read | 56 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O15 (F0/V7), O16 (F0/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O14 | `integer.constant.quantity_update.v1` |
| 1 | O15, O16 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 56 | 1 bytes | whole access |  | read | integer (8 bits, must)<br/>integer (subject bits [0,8), 32 bits, must) | `true` | must | machine observation |
| G0 | 56 | 1 bytes | memory[7,8) |  | read | integer (1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,8), 1 logical bits, 32-bit carrier, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x38/1B / R / integer<br>+0x38/1B memory[7,8) / R / integer | F0, F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O17 (packed_sign_extension_reader / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (packed_sign_extension_reader / op2)` |
| `O17 (packed_sign_extension_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (packed_sign_extension_reader / op2)` |
| `O9 (packed_sign_extension_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (packed_sign_extension_reader / op2)` |
| `O9 (packed_sign_extension_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (packed_sign_extension_reader / op2)` |
| `O11 (packed_sign_extension_reader / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O2 (packed_sign_extension_reader / op3)` |
| `O10 (packed_sign_extension_reader / V2)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O2 (packed_sign_extension_reader / op3)` |
| `O12 (packed_sign_extension_reader / V4)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O3 (packed_sign_extension_reader / op4)` |
| `O11 (packed_sign_extension_reader / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (packed_sign_extension_reader / op4)` |
| `O13 (packed_sign_extension_reader / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O4 (packed_sign_extension_reader / op5)` |
| `O12 (packed_sign_extension_reader / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O4 (packed_sign_extension_reader / op5)` |
| `O14 (packed_sign_extension_reader / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O5 (packed_sign_extension_reader / op6)` |
| `O13 (packed_sign_extension_reader / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5 (packed_sign_extension_reader / op6)` |
| `O15 (packed_sign_extension_reader / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O6 (packed_sign_extension_reader / op7)` |
| `O14 (packed_sign_extension_reader / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O6 (packed_sign_extension_reader / op7)` |
| `O9 (packed_sign_extension_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (packed_sign_extension_reader / op2)` |
| `O17 (packed_sign_extension_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (packed_sign_extension_reader / op2)` |
| `O12 (packed_sign_extension_reader / V4)` | integer | 32 bits | [0,24); logical view `O11 (packed_sign_extension_reader / V3)` [8,32) | lower alternative | none | must | - | `O3 (packed_sign_extension_reader / op4)` |
| `O10 (packed_sign_extension_reader / V2)` | integer | 32 bits | [0,8); logical view `O11 (packed_sign_extension_reader / V3)` [0,8) | upper requirement | none | must | - | `O2 (packed_sign_extension_reader / op3)` |
| `O13 (packed_sign_extension_reader / V5)` | integer | 32 bits | [0,8); logical view `O12 (packed_sign_extension_reader / V4)` [0,8) | lower alternative | none | must | - | `O4 (packed_sign_extension_reader / op5)` |
| `O11 (packed_sign_extension_reader / V3)` | integer | 32 bits | [8,32); logical view `O12 (packed_sign_extension_reader / V4)` [0,24) | upper requirement | none | must | - | `O3 (packed_sign_extension_reader / op4)` |
| `O12 (packed_sign_extension_reader / V4)` | integer | 32 bits | [0,8); logical view `O13 (packed_sign_extension_reader / V5)` [0,8) | upper requirement | none | must | - | `O4 (packed_sign_extension_reader / op5)` |
| `O15 (packed_sign_extension_reader / V7)` | integer | 32 bits | [0,32) | lower alternative | none | must | - | `O6 (packed_sign_extension_reader / op7)` |
| `O16 (packed_sign_extension_reader / V8)` | integer | 64 bits | [0,32); logical view `O15 (packed_sign_extension_reader / V7)` [0,32) | lower alternative | none | must | - | `O7 (packed_sign_extension_reader / op8)` |
| `O16 (packed_sign_extension_reader / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O7 (packed_sign_extension_reader / op8)` |
| `O13 (packed_sign_extension_reader / V5)` | integer | 32 bits | [0,8); logical view `O11 (packed_sign_extension_reader / V3)` [8,16) | lower alternative | none | must | - | `O4 (packed_sign_extension_reader / op5)` |
| `O11 (packed_sign_extension_reader / V3)` | integer | 32 bits | [8,16); logical view `O13 (packed_sign_extension_reader / V5)` [0,8) | upper requirement | none | must | - | `O3 (packed_sign_extension_reader / op4)` |
| `O16 (packed_sign_extension_reader / V8)` | integer | 32 bits | [0,32) | lower alternative | none | must | - | `O7 (packed_sign_extension_reader / op8)` |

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
  O9["F0 / V1"]
  O10["F0 / V2"]
  O11["F0 / V3"]
  O12["F0 / V4"]
  O13["F0 / V5"]
  O14["F0 / V6"]
  O15["F0 / V7"]
  O16["F0 / V8"]
  O17["F0 / V9"]
  O18["F0 / V10"]
  O19["F0 / V11"]
  O20["F0 / V12"]
  O21["F0 / V13"]
  O22["F0 / V14"]
  O17 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O10 -->|exact bits / exact identity / 0..8 to 0..8 / c- / boundary O2| O11
  O10 -.->|computed dependency / sign extension / 7..8 to 8..32 / c- / boundary O2| O11
  O11 -->|exact bits / extraction / 8..32 to 0..24 / c- / boundary O3| O12
  O12 -->|exact bits / mask / 0..8 to 0..8 / c- / boundary O4| O13
  O13 -.->|computed dependency / computed / 0..8 to 0..32 / c- / boundary O5| O14
  O14 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O6| O15
  O15 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O16
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O10
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O10
  O10 -.->|computed dependency / sign extension / unspecified to unspecified / c- / boundary O2| O11
  O11 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O12
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O12
  O12 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O4| O13
  O21 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O4| O13
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O14
  O13 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O5| O14
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O14
  O14 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O6| O15
  O15 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O16
  O17 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O17 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O17 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +56 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| exact bits | exact identity | O10 | [0,8) | O11 | [0,8) | - | `true` | must | 2 |
| computed dependency | sign extension | O10 | [7,8) | O11 | [8,32) | - | `true` | must | 2 |
| exact bits | extraction | O11 | [8,32) | O12 | [0,24) | - | `true` | must | 3 |
| exact bits | mask | O12 | [0,8) | O13 | [0,8) | - | `true` | must | 4 |
| computed dependency | computed | O13 | [0,8) | O14 | [0,32) | - | `true` | must | 5 |
| exact bits | exact identity | O14 | [0,32) | O15 | [0,32) | - | `true` | must | 6 |
| exact bits | exact identity | O15 | [0,32) | O16 | [0,32) | - | `true` | must | 7 |
| computed dependency | address calculation | O17 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O18 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O19 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O9 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | sign extension | O10 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O11 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O20 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| computed dependency | mask | O12 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | mask | O21 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O13 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| semantic quantity | computed | O13 | unspecified | O14 | unspecified | - | `true` | hypothesis | 5 |
| computed dependency | computed | O22 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | zero extension | O14 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O15 | [0,64) | O16 | [0,64) | - | `true` | must | 7 |
| subobject / delta +56 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +56 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +56 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |

## Independent machine oracle

### MUST

- INT_SEXT maps source sign bit [7,8) to the selected widened bits [8,32).
- The semantic field points to source byte bit [7,8), not nonexistent memory bits [8,32).
- The canonical value-flow relation remains sign replication with conservative precision.

### MAY

- The remaining low and middle byte lanes remain separate from the sign-bit evidence.

### MUST NOT

- The source field is widened to [8,32) bits in the one-byte memory container.
- Sign extension is represented as exact whole-range bit identity.

## Unresolved frontiers

No unresolved frontiers were returned.
