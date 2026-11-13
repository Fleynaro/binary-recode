# WideWordCopyAndSubpieceFieldLanes

An eight-byte memory word is copied intact to a second offset. Later SUBPIECE users interpret the source word as separate four-byte low and high lanes, while an independent four-byte LOAD observes the copied high-half address.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `wide-word-copy-subpiece-fixture-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 12 / 21 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 42 / 5 / 26 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `wide_word_copy_and_subpiece` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `wide_word_copy_and_subpiece` at `ram:0x821000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function wide_word_copy_and_subpiece

Entry: `ram:0x821000`; graph revision: 1; operations: 12; values: 21.

### Independent source-model oracle

```c
struct WideRecord { unsigned char prefix[0x10]; unsigned long long packed_word; unsigned long long copied_word; };
void copy_and_inspect(WideRecord *p) {
    unsigned long long word = *(unsigned long long *)((char *)p + 0x10);
    *(unsigned long long *)((char *)p + 0x18) = word;
    float low = bit_cast<float>((unsigned int)word) * 2.0f;
    unsigned int high = (unsigned int)(word >> 32) + 1;
    unsigned int reread = *(unsigned int *)((char *)p + 0x1c);
    (void)low; (void)high; (void)reread;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821000 | 0 | INT_ADD | unique:0x821100:8 | register:0x8:8, const:0x10:8 |
| ram:0x821000 | 1 | LOAD | unique:0x821108:8 | const:0x1:8, unique:0x821100:8 |
| ram:0x821000 | 2 | SUBPIECE | unique:0x821110:4 | unique:0x821108:8, const:0x0:4 |
| ram:0x821000 | 3 | SUBPIECE | unique:0x821114:4 | unique:0x821108:8, const:0x4:4 |
| ram:0x821000 | 4 | FLOAT_MULT | unique:0x821118:4 | unique:0x821110:4, const:0x40000000:4 |
| ram:0x821000 | 5 | INT_ADD | unique:0x82111c:4 | unique:0x821114:4, const:0x1:4 |
| ram:0x821000 | 6 | INT_ADD | unique:0x821120:8 | register:0x8:8, const:0x18:8 |
| ram:0x821000 | 7 | STORE | - | const:0x1:8, unique:0x821120:8, unique:0x821108:8 |
| ram:0x821000 | 8 | INT_ADD | unique:0x821128:8 | register:0x8:8, const:0x20:8 |
| ram:0x821000 | 9 | INT_SUB | unique:0x82112c:8 | unique:0x821128:8, const:0x4:8 |
| ram:0x821000 | 10 | LOAD | unique:0x821130:4 | const:0x1:8, unique:0x82112c:8 |
| ram:0x821000 | 11 | COPY | register:0x0:4 | unique:0x821130:4 |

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
| 1 | 2 | 8 bytes | read | 16 | no |
| 2 | 8 | 8 bytes | write | 24 | no |
| 3 | 11 | 4 bytes | read | 28 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O21 (F0/V10), O22 (F0/V11) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O15, O17 | `integer.constant.quantity_update.v1` |
| 1 | O21, O22 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 8 bytes | whole access |  | read | floating point (subject bits [0,32), 32 bits, must)<br/>integer (subject bits [32,64), 32 bits, must) | `true` | must | machine observation |
| G0 | 16 | 8 bytes | memory[0,32) |  | read | floating point (32 logical bits, must) | `true` | must | machine observation |
| G0 | 16 | 8 bytes | value[0,32) -> memory[32,64) |  | read | integer (32 logical bits, must) | `true` | must | machine observation |
| G0 | 24 | 8 bytes | whole access |  | write | floating point (subject bits [0,32), 32 bits, must)<br/>integer (subject bits [32,64), 32 bits, must) | `true` | must | machine observation |
| G0 | 28 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 5 | yes | +0x10/8B / R<br>+0x10/8B memory[0,32) / R / floating point<br>+0x10/8B map{V[0,32)->M[32,64)} / R / integer<br>+0x18/8B / W<br>+0x1c/4B / R | F0, F1, F2, F3, F4 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | +0x1c / 4 bytes | `O10 (wide_word_copy_and_subpiece / op11)` | complete alternatives | `O7 (wide_word_copy_and_subpiece / op8)` = `O13 (wide_word_copy_and_subpiece / V2)` / contexts C0 / source bits [32,64) &rarr; memory bits [0,32) / must / guard `true` | C0 / `true` | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (wide_word_copy_and_subpiece / op2)` |
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (wide_word_copy_and_subpiece / op2)` |
| `O12 (wide_word_copy_and_subpiece / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (wide_word_copy_and_subpiece / op2)` |
| `O12 (wide_word_copy_and_subpiece / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (wide_word_copy_and_subpiece / op2)` |
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (wide_word_copy_and_subpiece / op8)` |
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (wide_word_copy_and_subpiece / op8)` |
| `O18 (wide_word_copy_and_subpiece / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (wide_word_copy_and_subpiece / op8)` |
| `O18 (wide_word_copy_and_subpiece / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (wide_word_copy_and_subpiece / op8)` |
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O20 (wide_word_copy_and_subpiece / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O20 (wide_word_copy_and_subpiece / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O16 (wide_word_copy_and_subpiece / V5)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O4 (wide_word_copy_and_subpiece / op5)` |
| `O14 (wide_word_copy_and_subpiece / V3)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O4 (wide_word_copy_and_subpiece / op5)` |
| `O17 (wide_word_copy_and_subpiece / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O5 (wide_word_copy_and_subpiece / op6)` |
| `O15 (wide_word_copy_and_subpiece / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5 (wide_word_copy_and_subpiece / op6)` |
| `O12 (wide_word_copy_and_subpiece / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (wide_word_copy_and_subpiece / op2)` |
| `O18 (wide_word_copy_and_subpiece / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O7 (wide_word_copy_and_subpiece / op8)` |
| `O20 (wide_word_copy_and_subpiece / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O19 (wide_word_copy_and_subpiece / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O19 (wide_word_copy_and_subpiece / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (wide_word_copy_and_subpiece / op2)` |
| `O23 (wide_word_copy_and_subpiece / V12)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O7 (wide_word_copy_and_subpiece / op8)` |
| `O19 (wide_word_copy_and_subpiece / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O10 (wide_word_copy_and_subpiece / op11)` |
| `O13 (wide_word_copy_and_subpiece / V2)` | floating point | 32 bits | [0,32) | upper requirement | none | must | - | `O2 (wide_word_copy_and_subpiece / op3)` |
| `O13 (wide_word_copy_and_subpiece / V2)` | integer | 32 bits | [32,64) | upper requirement | none | must | - | `O3 (wide_word_copy_and_subpiece / op4)` |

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
  O7["F0 / op8"]
  O12["F0 / V1"]
  O13["F0 / V2"]
  O14["F0 / V3"]
  O15["F0 / V4"]
  O16["F0 / V5"]
  O17["F0 / V6"]
  O18["F0 / V7"]
  O19["F0 / V8"]
  O20["F0 / V9"]
  O21["F0 / V10"]
  O22["F0 / V11"]
  O23["F0 / V12"]
  O24["F0 / V13"]
  O25["F0 / V14"]
  O26["F0 / V15"]
  O27["F0 / V16"]
  O28["F0 / V17"]
  O29["F0 / V18"]
  O30["F0 / V19"]
  O31["F0 / V20"]
  O32["F0 / V21"]
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O23 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O18
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O19
  O19 -->|address expression / delta -4 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O20
  O13 -->|exact bits / extraction / 0..32 to 0..32 / c- / boundary O2| O14
  O13 -->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O3| O15
  O13 -->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O10| O21
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O7
  O14 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O4| O16
  O15 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O5| O17
  O21 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O11| O22
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O13 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O14
  O26 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O14
  O13 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O3| O15
  O27 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O3| O15
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O16
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O16
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O17
  O15 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O5| O17
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O17
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O18
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O18
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O19
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O19
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O20
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O20
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O21
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O23 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O18
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O19
  O20 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O19
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O23 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O18
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O19
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O23 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O18
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O19
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +24 bytes | address calculation | O23 | unspecified | O18 | unspecified | 0 | `true` | must | 7 |
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O19 | unspecified | 0 | `true` | must | 10 |
| address expression / delta -4 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 10 |
| exact bits | extraction | O13 | [0,32) | O14 | [0,32) | - | `true` | must | 2 |
| exact bits | extraction | O13 | [32,64) | O15 | [0,32) | - | `true` | must | 3 |
| exact bits | extraction | O13 | [32,64) | O21 | [0,32) | - | `true` | must | 10 |
| exact bits | exact identity | O13 | [0,64) | O7 | [0,64) | - | `true` | must | 7 |
| computed dependency | computed | O14 | [0,32) | O16 | [0,32) | - | `true` | must | 4 |
| computed dependency | computed | O15 | [0,32) | O17 | [0,32) | - | `true` | must | 5 |
| exact bits | exact identity | O21 | [0,32) | O22 | [0,32) | - | `true` | must | 11 |
| computed dependency | address calculation | O23 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O24 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O25 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | extraction | O13 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | extraction | O26 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | extraction | O13 | unspecified | O15 | unspecified | - | `true` | may | 3 |
| computed dependency | extraction | O27 | unspecified | O15 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O14 | unspecified | O16 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O28 | unspecified | O16 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O15 | unspecified | O17 | unspecified | - | `true` | may | 5 |
| semantic quantity | computed | O15 | unspecified | O17 | unspecified | - | `true` | hypothesis | 5 |
| computed dependency | computed | O29 | unspecified | O17 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O23 | unspecified | O18 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O30 | unspecified | O18 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O23 | unspecified | O19 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O31 | unspecified | O19 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O19 | unspecified | O20 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O32 | unspecified | O20 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O25 | unspecified | O21 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 10 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +24 bytes | address calculation | O23 | unspecified | O18 | unspecified | 0 | `true` | must | 7 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O19 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +4 bytes | address calculation | O20 | unspecified | O19 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +24 bytes | address calculation | O23 | unspecified | O18 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O19 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +24 bytes | address calculation | O23 | unspecified | O18 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O19 | unspecified | 0 | `true` | must | 8 |

## Independent machine oracle

### MUST

- The physical copy is one eight-byte LOAD and one eight-byte STORE.
- SUBPIECE exposes source intervals [0,32) and [32,64) as distinct four-byte values.
- The later memory access remains four bytes at object offset +0x1c.

### MAY

- The low lane has floating-point use evidence and the high lane has integer use evidence.

### MUST NOT

- Neither arithmetic result is an exact copy of its input lane.
- The wide STORE is not split into two fictional four-byte writes.

## Unresolved frontiers

No unresolved frontiers were returned.
