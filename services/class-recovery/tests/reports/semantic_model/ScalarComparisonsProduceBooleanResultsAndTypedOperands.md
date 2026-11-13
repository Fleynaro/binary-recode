# ScalarComparisonsProduceBooleanResultsAndTypedOperands

Floating and integer comparisons constrain their inputs independently from their Boolean results; Boolean XOR and negation preserve predicate use.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scalar-type-evidence-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 10 / 14 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 12 / 0 / 16 / 0 |
| Source instructions / exact encodings / observed bytes | 3 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `scalar_type_evidence` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `scalar_type_evidence` at `ram:0x9a0000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function scalar_type_evidence

Entry: `ram:0x9a0000`; graph revision: 1; operations: 10; values: 14.

### Independent source-model oracle

```c
bool scalar_type_evidence(float f, unsigned int x) {
    bool a = (f == 1.0f);
    float converted = (float)x;
    unsigned int truncated = (unsigned int)f;
    unsigned int sum = x + 2;
    bool b = (sum < 10);
    if (!(a ^ b)) return 0;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9a0000 | 0 | FLOAT_EQUAL | unique:0x9a0100:1 | register:0x80:4, const:0x3f800000:4 |
| ram:0x9a0000 | 1 | INT2FLOAT | unique:0x9a0114:4 | register:0x90:4 |
| ram:0x9a0000 | 2 | FLOAT_TRUNC | unique:0x9a0118:4 | register:0x80:4 |
| ram:0x9a0000 | 3 | INT_ADD | unique:0x9a0104:4 | register:0x90:4, const:0x2:4 |
| ram:0x9a0000 | 4 | INT_LESS | unique:0x9a0108:1 | unique:0x9a0104:4, const:0xa:4 |
| ram:0x9a0000 | 5 | BOOL_XOR | unique:0x9a010c:1 | unique:0x9a0100:1, unique:0x9a0108:1 |
| ram:0x9a0000 | 6 | BOOL_NEGATE | unique:0x9a0110:1 | unique:0x9a010c:1 |
| ram:0x9a0000 | 7 | CBRANCH | - | const:0x9a0002:8, unique:0x9a0110:1 |
| ram:0x9a0001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9a0002 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v6 == 0` | no |
| 3 | 1 | 2 | `value:v6 != 0` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O19 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| - | No observed-layout signatures | 0 | - | - | - |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| - | No candidate object views | - | - | - |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O10 (scalar_type_evidence / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O0 (scalar_type_evidence / op1)` |
| `O17 (scalar_type_evidence / V8)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O0 (scalar_type_evidence / op1)` |
| `O11 (scalar_type_evidence / V2)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O1 (scalar_type_evidence / op2)` |
| `O19 (scalar_type_evidence / V10)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O1 (scalar_type_evidence / op2)` |
| `O12 (scalar_type_evidence / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O2 (scalar_type_evidence / op3)` |
| `O17 (scalar_type_evidence / V8)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O2 (scalar_type_evidence / op3)` |
| `O13 (scalar_type_evidence / V4)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O3 (scalar_type_evidence / op4)` |
| `O19 (scalar_type_evidence / V10)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (scalar_type_evidence / op4)` |
| `O14 (scalar_type_evidence / V5)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O4 (scalar_type_evidence / op5)` |
| `O13 (scalar_type_evidence / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O4 (scalar_type_evidence / op5)` |
| `O15 (scalar_type_evidence / V6)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O5 (scalar_type_evidence / op6)` |
| `O10 (scalar_type_evidence / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O5 (scalar_type_evidence / op6)` |
| `O14 (scalar_type_evidence / V5)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O5 (scalar_type_evidence / op6)` |
| `O16 (scalar_type_evidence / V7)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O6 (scalar_type_evidence / op7)` |
| `O15 (scalar_type_evidence / V6)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O6 (scalar_type_evidence / op7)` |
| `O16 (scalar_type_evidence / V7)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O7 (scalar_type_evidence / op8)` |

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
  O10["F0 / V1"]
  O11["F0 / V2"]
  O12["F0 / V3"]
  O13["F0 / V4"]
  O14["F0 / V5"]
  O15["F0 / V6"]
  O16["F0 / V7"]
  O17["F0 / V8"]
  O18["F0 / V9"]
  O19["F0 / V10"]
  O20["F0 / V11"]
  O21["F0 / V12"]
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O10
  O18 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O10
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O11
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O12
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O13
  O19 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O3| O13
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O13
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O14
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O14
  O10 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O15
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O15
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O16
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| computed dependency | computed | O17 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O18 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O19 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O17 | unspecified | O12 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O19 | unspecified | O13 | unspecified | - | `true` | may | 3 |
| semantic quantity | computed | O19 | unspecified | O13 | unspecified | - | `true` | hypothesis | 3 |
| computed dependency | computed | O20 | unspecified | O13 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O13 | unspecified | O14 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O21 | unspecified | O14 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O10 | unspecified | O15 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O14 | unspecified | O15 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O15 | unspecified | O16 | unspecified | - | `true` | may | 6 |

## Independent machine oracle

### MUST

- FLOAT_EQUAL marks its non-constant operands as floating-point and its result as Boolean.
- FLOAT_INT_TO_FLOAT and FLOAT_TRUNC classify source and destination uses separately.
- INT_ADD marks its inputs and result as integer, while INT_LESS returns Boolean.
- Boolean operators and the CBRANCH condition retain Boolean evidence.

### MAY

- No candidate projection expected.

### MUST NOT

- Comparison results are classified as floating-point or integer values.

## Unresolved frontiers

No unresolved frontiers were returned.
