# LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates

A loop carries a record pointer through an exact back-edge PHI, reads a field at +0x08, and advances the pointer by a machine-observed 0x10-byte stride.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-loop-carried-pointer-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 10 / 16 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 17 / 1 / 12 / 1 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `loop_carried_object` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `loop_carried_object` at `ram:0x931000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function loop_carried_object

Entry: `ram:0x931000`; graph revision: 1; operations: 10; values: 16.

### Independent source-model oracle

```c
struct FxRecord { unsigned int value_0x08; unsigned char padding[4]; };
void scan(FxRecord *records, unsigned long long count) {
    while (count != 0) {
        observe32(records->value_0x08);
        records = (FxRecord *)((unsigned char *)records + 0x10);
        --count;
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x931000 | 0 | BRANCH | - | const:0x931001:8 |
| ram:0x931001 | 0 | INT_EQUAL | unique:0x931100:1 | register:0x10:8, const:0x0:8 |
| ram:0x931001 | 1 | CBRANCH | - | const:0x931007:8, unique:0x931100:1 |
| ram:0x931002 | 0 | INT_ADD | unique:0x931108:8 | register:0x8:8, const:0x8:8 |
| ram:0x931002 | 1 | LOAD | unique:0x931110:4 | const:0x1:8, unique:0x931108:8 |
| ram:0x931002 | 2 | INT_ADD | unique:0x931118:8 | register:0x8:8, const:0x10:8 |
| ram:0x931002 | 3 | COPY | register:0x8:8 | unique:0x931118:8 |
| ram:0x931002 | 4 | INT_SUB | register:0x10:8 | register:0x10:8, const:0x1:8 |
| ram:0x931002 | 5 | BRANCH | - | const:0x931001:8 |
| ram:0x931007 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2 / loop header"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / guarded| B_F0_4
  B_F0_2 -->|e4 / guarded| B_F0_3
  B_F0_3 -->|e5 / unconditional| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 4 | `value:v8[register:16:8] == const:0:8` | no |
| 4 | 2 | 3 | `value:v8[register:16:8] != const:0:8` | no |
| 5 | 3 | 2 | `true` | yes |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O13 (F0/V4), O14 (F0/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O14 | `copy.same-width.bits.v1` |
| 1 | O15, O17 | `integer.constant.quantity_update.v1` |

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
| `O21 (loop_carried_object / V12)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C0 / `unknown(cfg_path)` | `O4 (loop_carried_object / op5)` |
| `O21 (loop_carried_object / V12)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C0 / `unknown(cfg_path)` | `O4 (loop_carried_object / op5)` |
| `O11 (loop_carried_object / V2)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C0 / `unknown(cfg_path)` | `O4 (loop_carried_object / op5)` |
| `O11 (loop_carried_object / V2)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C0 / `unknown(cfg_path)` | `O4 (loop_carried_object / op5)` |
| `O10 (loop_carried_object / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O1 (loop_carried_object / op2)` |
| `O17 (loop_carried_object / V8)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O1 (loop_carried_object / op2)` |
| `O10 (loop_carried_object / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O2 (loop_carried_object / op3)` |
| `O13 (loop_carried_object / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O5 (loop_carried_object / op6)` |
| `O15 (loop_carried_object / V6)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O7 (loop_carried_object / op8)` |
| `O17 (loop_carried_object / V8)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O7 (loop_carried_object / op8)` |
| `O11 (loop_carried_object / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C0 / `unknown(cfg_path)` | `O4 (loop_carried_object / op5)` |
| `O14 (loop_carried_object / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O6 (loop_carried_object / op7)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | partial | F0 | - | B2 | e4 | `!=` | O17 (64) | O19 (64) | O1 | unknown |
| C1 | 0 | partial | F0 | O17 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | partial | F0 | O17 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | partial | F0 | O21 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | partial | F0 | O21 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O10["F0 / V1"]
  O11["F0 / V2"]
  O12["F0 / V3"]
  O13["F0 / V4"]
  O14["F0 / V5"]
  O15["F0 / V6"]
  O17["F0 / V8"]
  O18["F0 / V9"]
  O19["F0 / V10"]
  O21["F0 / V12"]
  O22["F0 / V13"]
  O23["F0 / V14"]
  O24["F0 / V15"]
  O25["F0 / V16"]
  O21 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O10
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O10
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O11
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O11
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O12
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O13
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O13
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O14
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O15
  O17 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O7| O15
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O15
  O18 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c1 / boundary O17| O17
  O15 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c2 / boundary O17| O17
  O22 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O21| O21
  O14 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O21| O21
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O21 | unspecified | O11 | unspecified | 0 | `unknown(cfg_path)` | unknown | 4 |
| computed dependency | computed | O17 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O19 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O21 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O23 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O24 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O21 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O25 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O13 | [0,64) | O14 | [0,64) | - | `true` | must | 6 |
| computed dependency | computed | O17 | unspecified | O15 | unspecified | - | `true` | may | 7 |
| semantic quantity | computed | O17 | unspecified | O15 | unspecified | - | `true` | hypothesis | 7 |
| computed dependency | computed | O24 | unspecified | O15 | unspecified | - | `true` | may | 7 |
| PHI alternative | PHI alternative | O18 | unspecified | O17 | unspecified | 1 | `true` | may | 17 |
| PHI alternative | PHI alternative | O15 | unspecified | O17 | unspecified | 2 | `true` | may | 17 |
| PHI alternative | PHI alternative | O22 | unspecified | O21 | unspecified | 3 | `true` | may | 21 |
| PHI alternative | PHI alternative | O14 | unspecified | O21 | unspecified | 4 | `true` | may | 21 |

## Independent machine oracle

### MUST

- The Global DFG has a two-input pointer PHI with distinct entry and loop-back CFG edges.
- The loop may diverge, so post-dominance is marked incomplete.
- The +0x08 four-byte memory read remains visible in the bounded semantic model.

### MAY

- The repeated address pattern is compatible with a record array of stride 0x10.

### MUST NOT

- The layout does not prove a source-language class or allocation strategy.

## Unresolved frontiers

- **field_guard_unresolved** at `loop_carried_object/O5` / G0 / context C0: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
