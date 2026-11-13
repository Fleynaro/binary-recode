# MultipleBackedgePointerPhiPreservesEveryEdgeAlternative

The receiver PHI has one entry input and two guarded loop back edges. The paths advance by different strides while reading the same field offset, so traversal and type evidence must preserve all three edge slots.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-multiple-backedge-phi-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 16 / 25 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 31 / 1 / 19 / 1 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `multiple_backedge_object` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `multiple_backedge_object` at `ram:0x931800` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function multiple_backedge_object

Entry: `ram:0x931800`; graph revision: 1; operations: 16; values: 25.

### Independent source-model oracle

```c
struct FxRecord { unsigned int value_0x08; unsigned char padding[4]; };
void scan(FxRecord *current, unsigned long long count, bool alternate) {
    while (count != 0) {
        observe32(current->value_0x08);
        current = (FxRecord *)((unsigned char *)current + (alternate ? 0x20 : 0x10));
        --count;
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x931800 | 0 | BRANCH | - | const:0x931801:8 |
| ram:0x931801 | 0 | INT_EQUAL | unique:0x931910:1 | register:0x10:8, const:0x0:8 |
| ram:0x931801 | 1 | CBRANCH | - | const:0x93180a:8, unique:0x931910:1 |
| ram:0x931802 | 0 | INT_ADD | unique:0x931900:8 | register:0x8:8, const:0x8:8 |
| ram:0x931802 | 1 | LOAD | unique:0x931908:4 | const:0x1:8, unique:0x931900:8 |
| ram:0x931802 | 2 | INT_EQUAL | unique:0x931918:1 | register:0x40:8, const:0x0:8 |
| ram:0x931802 | 3 | CBRANCH | - | const:0x931805:8, unique:0x931918:1 |
| ram:0x931803 | 0 | INT_ADD | unique:0x931920:8 | register:0x8:8, const:0x10:8 |
| ram:0x931803 | 1 | COPY | register:0x8:8 | unique:0x931920:8 |
| ram:0x931803 | 2 | INT_SUB | register:0x10:8 | register:0x10:8, const:0x1:8 |
| ram:0x931803 | 3 | BRANCH | - | const:0x931801:8 |
| ram:0x931805 | 0 | INT_ADD | unique:0x931928:8 | register:0x8:8, const:0x20:8 |
| ram:0x931805 | 1 | COPY | register:0x8:8 | unique:0x931928:8 |
| ram:0x931805 | 2 | INT_SUB | register:0x10:8 | register:0x10:8, const:0x1:8 |
| ram:0x931805 | 3 | BRANCH | - | const:0x931801:8 |
| ram:0x93180a | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2 / loop header"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  B_F0_6["block 6"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / guarded| B_F0_6
  B_F0_2 -->|e4 / guarded| B_F0_3
  B_F0_3 -->|e5 / guarded| B_F0_5
  B_F0_3 -->|e6 / guarded| B_F0_4
  B_F0_4 -->|e7 / unconditional| B_F0_2
  B_F0_5 -->|e8 / unconditional| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 6 | `value:v12[register:16:8] == const:0:8` | no |
| 4 | 2 | 3 | `value:v12[register:16:8] != const:0:8` | no |
| 5 | 3 | 5 | `value:v22[register:64:8] == const:0:8` | no |
| 6 | 3 | 4 | `value:v22[register:64:8] != const:0:8` | no |
| 7 | 4 | 2 | `true` | yes |
| 8 | 5 | 2 | `true` | yes |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O20 (F0/V5), O21 (F0/V6) |
| 1 | O23 (F0/V8), O24 (F0/V9) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O20, O21 | `copy.same-width.bits.v1` |
| 1 | O22, O25, O27 | `integer.constant.quantity_update.v1` |
| 2 | O23, O24 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O31 (multiple_backedge_object / V16)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C0 / `unknown(cfg_path)` | `O4 (multiple_backedge_object / op5)` |
| `O31 (multiple_backedge_object / V16)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C0 / `unknown(cfg_path)` | `O4 (multiple_backedge_object / op5)` |
| `O17 (multiple_backedge_object / V2)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C0 / `unknown(cfg_path)` | `O4 (multiple_backedge_object / op5)` |
| `O17 (multiple_backedge_object / V2)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C0 / `unknown(cfg_path)` | `O4 (multiple_backedge_object / op5)` |
| `O16 (multiple_backedge_object / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O1 (multiple_backedge_object / op2)` |
| `O27 (multiple_backedge_object / V12)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O1 (multiple_backedge_object / op2)` |
| `O16 (multiple_backedge_object / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O2 (multiple_backedge_object / op3)` |
| `O19 (multiple_backedge_object / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O5 (multiple_backedge_object / op6)` |
| `O37 (multiple_backedge_object / V22)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O5 (multiple_backedge_object / op6)` |
| `O19 (multiple_backedge_object / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O6 (multiple_backedge_object / op7)` |
| `O20 (multiple_backedge_object / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O7 (multiple_backedge_object / op8)` |
| `O22 (multiple_backedge_object / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O9 (multiple_backedge_object / op10)` |
| `O27 (multiple_backedge_object / V12)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O9 (multiple_backedge_object / op10)` |
| `O23 (multiple_backedge_object / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O11 (multiple_backedge_object / op12)` |
| `O25 (multiple_backedge_object / V10)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O13 (multiple_backedge_object / op14)` |
| `O27 (multiple_backedge_object / V12)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O13 (multiple_backedge_object / op14)` |
| `O17 (multiple_backedge_object / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C0 / `unknown(cfg_path)` | `O4 (multiple_backedge_object / op5)` |
| `O21 (multiple_backedge_object / V6)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O8 (multiple_backedge_object / op9)` |
| `O24 (multiple_backedge_object / V9)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O12 (multiple_backedge_object / op13)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | partial | F0 | - | B2 | e4 | `!=` | O27 (64) | O29 (64) | O1 | unknown |
| C1 | 0 | partial | F0 | O27 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | partial | F0 | O27 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | partial | F0 | O27 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | partial | F0 | O31 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | partial | F0 | O31 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | partial | F0 | O31 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | partial | F0 | O35 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | partial | F0 | O35 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | partial | F0 | O35 | - | - | No typed atoms | - | - | - | - |
| C10 | 0 | partial | F0 | O37 | B2 | e4 | `!=` | O27 (64) | O29 (64) | O1 | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O16["F0 / V1"]
  O17["F0 / V2"]
  O18["F0 / V3"]
  O19["F0 / V4"]
  O20["F0 / V5"]
  O21["F0 / V6"]
  O22["F0 / V7"]
  O23["F0 / V8"]
  O24["F0 / V9"]
  O25["F0 / V10"]
  O27["F0 / V12"]
  O28["F0 / V13"]
  O29["F0 / V14"]
  O31["F0 / V16"]
  O32["F0 / V17"]
  O33["F0 / V18"]
  O34["F0 / V19"]
  O35["F0 / V20"]
  O36["F0 / V21"]
  O37["F0 / V22"]
  O39["F0 / V24"]
  O40["F0 / V25"]
  O31 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O17
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O16
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O16
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O17
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O17
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O18
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O18
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O19
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O19
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O20
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O20
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O21
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O22
  O27 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O22
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O22
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O11| O23
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O11| O23
  O23 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O24
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O25
  O27 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O13| O25
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O25
  O28 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c1 / boundary O27| O27
  O22 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c2 / boundary O27| O27
  O25 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O27| O27
  O32 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O31| O31
  O21 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c5 / boundary O31| O31
  O24 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c6 / boundary O31| O31
  O36 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c7 / boundary O35| O35
  O37 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c8 / boundary O35| O35
  O37 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c9 / boundary O35| O35
  O35 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c10 / boundary O37| O37
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O31 | unspecified | O17 | unspecified | 0 | `unknown(cfg_path)` | unknown | 4 |
| computed dependency | computed | O27 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O29 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O31 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O33 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O34 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O17 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O37 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O29 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O31 | unspecified | O20 | unspecified | - | `true` | may | 7 |
| computed dependency | computed | O39 | unspecified | O20 | unspecified | - | `true` | may | 7 |
| exact bits | exact identity | O20 | [0,64) | O21 | [0,64) | - | `true` | must | 8 |
| computed dependency | computed | O27 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O27 | unspecified | O22 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O34 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O31 | unspecified | O23 | unspecified | - | `true` | may | 11 |
| computed dependency | computed | O40 | unspecified | O23 | unspecified | - | `true` | may | 11 |
| exact bits | exact identity | O23 | [0,64) | O24 | [0,64) | - | `true` | must | 12 |
| computed dependency | computed | O27 | unspecified | O25 | unspecified | - | `true` | may | 13 |
| semantic quantity | computed | O27 | unspecified | O25 | unspecified | - | `true` | hypothesis | 13 |
| computed dependency | computed | O34 | unspecified | O25 | unspecified | - | `true` | may | 13 |
| PHI alternative | PHI alternative | O28 | unspecified | O27 | unspecified | 1 | `true` | may | 27 |
| PHI alternative | PHI alternative | O22 | unspecified | O27 | unspecified | 2 | `true` | may | 27 |
| PHI alternative | PHI alternative | O25 | unspecified | O27 | unspecified | 3 | `true` | may | 27 |
| PHI alternative | PHI alternative | O32 | unspecified | O31 | unspecified | 4 | `true` | may | 31 |
| PHI alternative | PHI alternative | O21 | unspecified | O31 | unspecified | 5 | `true` | may | 31 |
| PHI alternative | PHI alternative | O24 | unspecified | O31 | unspecified | 6 | `true` | may | 31 |
| PHI alternative | PHI alternative | O36 | unspecified | O35 | unspecified | 7 | `true` | may | 35 |
| PHI alternative | PHI alternative | O37 | unspecified | O35 | unspecified | 8 | `true` | may | 35 |
| PHI alternative | PHI alternative | O37 | unspecified | O35 | unspecified | 9 | `true` | may | 35 |
| PHI alternative | PHI alternative | O35 | unspecified | O37 | unspecified | 10 | `value:v12[register:16:8] != const:0:8` | may | 37 |

## Independent machine oracle

### MUST

- The receiver PHI retains the entry value and both exact back-edge occurrences.
- The two back-edge updates preserve their distinct +0x10 and +0x20 address computations.
- The loop-header four-byte read at +0x08 remains attached to the joined receiver view.
- The PHI traversal shows both cyclic paths and remains bounded.

### MAY

- Both loop arms observe a compatible field at byte offset +0x08.

### MUST NOT

- The two stride-updated pointers are exact copies of the PHI receiver.
- A shared field offset proves that the entry and back-edge pointer values identify one object.

## Unresolved frontiers

- **field_guard_unresolved** at `multiple_backedge_object/O5` / G0 / context C0: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
