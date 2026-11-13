# SemanticRepeatedCallsiteClassRecovery

The same local callee body is invoked twice with distinct RCX inputs; each call's RAX return must resume only its matching caller continuation.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `two-callsite-identity-fixture-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 7 / 11 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 3 |
| Relations / fields / type uses / frontiers | 13 / 0 / 2 / 1 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `repeated_callsite_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `pass_through_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `repeated_callsite_caller` at `ram:0x830000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `pass_through_callee` at `ram:0x830100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function pass_through_callee

Entry: `ram:0x830100`; graph revision: 1; operations: 1; values: 2.

### Independent source-model oracle

```c
struct Pair { unsigned long long left; unsigned long long right; };
Pair *identity(Pair *value) { return value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x830100 | 0 | COPY | register:0x0:8 | register:0x8:8 |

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

## Function repeated_callsite_caller

Entry: `ram:0x830000`; graph revision: 2; operations: 6; values: 9.

### Independent source-model oracle

```c
void use(Pair *first, Pair *second) {
    Pair *a = identity(first);
    Pair *b = identity(second);
    observe(a->left);
    observe(b->right);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x830000 | 0 | COPY | register:0x8:8 | register:0x10:8 |
| ram:0x830000 | 1 | CALL | - | const:0x830100:8 |
| ram:0x830000 | 2 | COPY | register:0x18:8 | register:0x0:8 |
| ram:0x830000 | 3 | COPY | register:0x8:8 | register:0x40:8 |
| ram:0x830000 | 4 | CALL | - | const:0x830100:8 |
| ram:0x830000 | 5 | COPY | register:0x48:8 | register:0x0:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O6 (F0/V1), O10 (F0/V5) |
| 1 | O7 (F0/V2), O11 (F0/V6) |
| 2 | O8 (F0/V3), O12 (F0/V7) |
| 3 | O9 (F0/V4), O13 (F0/V8) |
| 4 | O16 (F1/V1), O17 (F1/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O6, O10 | `copy.same-width.bits.v1` |
| 1 | O7, O11 | `copy.same-width.bits.v1` |
| 2 | O8, O12 | `copy.same-width.bits.v1` |
| 3 | O9, O13 | `copy.same-width.bits.v1` |
| 4 | O16, O17 | `copy.same-width.bits.v1` |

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
| `O14 (repeated_callsite_caller / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (repeated_callsite_caller / op2)` |
| `O14 (repeated_callsite_caller / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (repeated_callsite_caller / op5)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | O17 | - | - | No typed atoms | - | - | - | - |
| C1 | 0 | yes | F0 | O6 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F0 | O17 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F0 | O8 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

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
  O13["F0 / V8"]
  O16["F1 / V1"]
  O17["F1 / V2"]
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O6 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O10
  O7 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O11
  O8 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O5| O12
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O15| O16
  O9 -.->|call argument / call argument transfer / 0..64 to 0..64 / c0 / boundary O1| O17
  O9 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c0 / boundary O1| O17
  O16 -.->|call return / call return transfer / 0..64 to 0..64 / c1 / boundary O1| O6
  O16 -.->|exact bits / call return transfer / 0..64 to 0..64 / c1 / boundary O1| O6
  O11 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O17
  O11 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O17
  O16 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O4| O8
  O16 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O4| O8
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | exact identity | O13 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O6 | [0,64) | O10 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O7 | [0,64) | O11 | [0,64) | - | `true` | must | 3 |
| exact bits | exact identity | O8 | [0,64) | O12 | [0,64) | - | `true` | must | 5 |
| exact bits | exact identity | O17 | [0,64) | O16 | [0,64) | - | `true` | must | 15 |
| call argument | call argument transfer | O9 | [0,64) | O17 | [0,64) | 0 | `true` | may | 1 |
| exact bits | call argument transfer | O9 | [0,64) | O17 | [0,64) | 0 | `true` | may | 1 |
| call return | call return transfer | O16 | [0,64) | O6 | [0,64) | 1 | `target(pass_through_callee@ram:8585472)` | may | 1 |
| exact bits | call return transfer | O16 | [0,64) | O6 | [0,64) | 1 | `target(pass_through_callee@ram:8585472)` | may | 1 |
| call argument | call argument transfer | O11 | [0,64) | O17 | [0,64) | 2 | `true` | may | 4 |
| exact bits | call argument transfer | O11 | [0,64) | O17 | [0,64) | 2 | `true` | may | 4 |
| call return | call return transfer | O16 | [0,64) | O8 | [0,64) | 3 | `target(pass_through_callee@ram:8585472)` | may | 4 |
| exact bits | call return transfer | O16 | [0,64) | O8 | [0,64) | 3 | `target(pass_through_callee@ram:8585472)` | may | 4 |

## Independent machine oracle

### MUST

- Both callsites resolve their own caller argument into the callee RCX entry.
- Both callsites resolve the callee RAX definition into their own call effect and continuation.

### MAY

- The callee entry has one static node with multiple callsite context alternatives.

### MUST NOT

- The two actual object values are not merged by sharing a callee body.
- The first RAX result is not used as the second invocation's return.

## Unresolved frontiers

- **storage_is_not_a_return_register** at `repeated_callsite_caller/V2` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
