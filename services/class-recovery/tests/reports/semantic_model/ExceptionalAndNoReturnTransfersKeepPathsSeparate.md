# ExceptionalAndNoReturnTransfersKeepPathsSeparate

A returning call has both its normal continuation and a provider-supplied exceptional handler edge. The normal continuation then calls a function whose installed snapshot declares no_return, although decoded machine flow permits fallthrough; the service derives a terminal no-return edge and the later memory code is unreachable. The exception route remains possible but its throw condition and type are unknown.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `exception-noreturn-routes-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 10 / 14 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 1 |
| Relations / fields / type uses / frontiers | 10 / 2 / 12 / 4 |
| Source instructions / exact encodings / observed bytes | 8 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `exception_noreturn_returning_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `exception_noreturn_terminal_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `exception_noreturn_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `exception_noreturn_returning_callee` at `ram:0x936100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `exception_noreturn_terminal_callee` at `ram:0x936200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `exception_noreturn_caller` at `ram:0x936000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function exception_noreturn_caller

Entry: `ram:0x936000`; graph revision: 1; operations: 8; values: 12.

### Independent source-model oracle

```c
struct GuardedRecord { unsigned int normal_value; unsigned int exceptional_value; };
extern void may_throw(GuardedRecord *p);
[[noreturn]] extern void stop_without_return(GuardedRecord *p);
void caller(GuardedRecord *p) {
    try { may_throw(p); stop_without_return(p); read(p->normal_value); }
    catch (...) { read(p->exceptional_value); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936000 | 0 | CALL | - | const:0x936100:8 |
| ram:0x936001 | 0 | CALL | - | const:0x936200:8 |
| ram:0x936002 | 0 | INT_ADD | unique:0x936120:8 | register:0x8:8, const:0x8:8 |
| ram:0x936002 | 1 | LOAD | unique:0x936128:4 | const:0x1:8, unique:0x936120:8 |
| ram:0x936003 | 0 | RETURN | - | const:0x0:8 |
| ram:0x936006 | 0 | INT_ADD | unique:0x936140:8 | register:0x8:8, const:0x10:8 |
| ram:0x936006 | 1 | LOAD | unique:0x936148:4 | const:0x1:8, unique:0x936140:8 |
| ram:0x936007 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded / exceptional| B_F0_4
  B_F0_1 -->|e3 / guarded| B_F0_2
  EXT_F0_E4["external ram:0x936200"]
  B_F0_2 -->|e4 / non-returning call| EXT_F0_E4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `unknown(exceptional_handler)` | no |
| 3 | 1 | 2 | `call_normal_return` | no |
| 4 | 2 | ram:0x936200 | `known_no_return_call` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 4 | 4 bytes | read | 8 | yes |
| 2 | 7 | 4 bytes | read | 16 | yes |

## Function exception_noreturn_returning_callee

Entry: `ram:0x936100`; graph revision: 2; operations: 1; values: 1.

### Independent source-model oracle

```c
void may_throw(GuardedRecord *p) { return; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936100 | 0 | RETURN | - | const:0x0:8 |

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

## Function exception_noreturn_terminal_callee

Entry: `ram:0x936200`; graph revision: 3; operations: 1; values: 1.

### Independent source-model oracle

```c
[[noreturn]] void stop_without_return(GuardedRecord *p) { for (;;) {} }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936200 | 0 | BRANCH | - | const:0x936200:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1 / loop header"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 1 | `true` | yes |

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

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `unreachable` | unknown | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |
| S1 | G1 | 1 | yes | +0x10/4B / R | F1 |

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
| `O19 (exception_noreturn_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C0 / `unreachable` | `O7 (exception_noreturn_caller / op4)` |
| `O19 (exception_noreturn_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C0 / `unreachable` | `O7 (exception_noreturn_caller / op4)` |
| `O13 (exception_noreturn_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C0 / `unreachable` | `O7 (exception_noreturn_caller / op4)` |
| `O13 (exception_noreturn_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C0 / `unreachable` | `O7 (exception_noreturn_caller / op4)` |
| `O12 (exception_noreturn_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C1 / `unknown(cfg_path)` | `O10 (exception_noreturn_caller / op7)` |
| `O12 (exception_noreturn_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C1 / `unknown(cfg_path)` | `O10 (exception_noreturn_caller / op7)` |
| `O15 (exception_noreturn_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C1 / `unknown(cfg_path)` | `O10 (exception_noreturn_caller / op7)` |
| `O15 (exception_noreturn_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C1 / `unknown(cfg_path)` | `O10 (exception_noreturn_caller / op7)` |
| `O13 (exception_noreturn_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C0 / `unreachable` | `O7 (exception_noreturn_caller / op4)` |
| `O15 (exception_noreturn_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C1 / `unknown(cfg_path)` | `O10 (exception_noreturn_caller / op7)` |
| `O17 (exception_noreturn_caller / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (exception_noreturn_caller / op1)` |
| `O18 (exception_noreturn_caller / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O5 (exception_noreturn_caller / op2)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | partial | F2 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O12["F2 / V1"]
  O13["F2 / V2"]
  O14["F2 / V3"]
  O15["F2 / V4"]
  O16["F2 / V5"]
  O19["F2 / V8"]
  O20["F2 / V9"]
  O21["F2 / V10"]
  O23["F2 / V12"]
  O19 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O13
  O12 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O13
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O13
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O14
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O16
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `unreachable` | unknown | 7 |
| address expression / delta +16 bytes | address calculation | O12 | unspecified | O15 | unspecified | 1 | `unknown(cfg_path)` | unknown | 10 |
| computed dependency | address calculation | O19 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O20 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O21 | unspecified | O14 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O12 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O23 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O21 | unspecified | O16 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 10 |

## Independent machine oracle

### MUST

- The throwing call has distinct normal and exceptional CFG edges.
- The terminal call has no normal edge to the following read.
- The post-noreturn +0x08 read is marked unreachable and cannot become MUST field evidence.
- The handler +0x10 read remains visible with an unknown exception predicate.

### MAY

- The exception route is explicitly typed as exceptional while its runtime condition remains unresolved.

### MUST NOT

- An exceptional edge is presented as ordinary normal fallthrough.
- Instructions after the terminal call are certified as reachable or MUST evidence.

## Unresolved frontiers

- **cfg_edge_unknown** at `exception_noreturn_caller/O1`: One or more CFG successor edges or path predicates from this operation remain unresolved; observations below them are not exhaustive.
- **field_guard_unresolved** at `exception_noreturn_caller/O7` / G1 / context C1: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **storage_is_not_a_return_register** at `exception_noreturn_caller/V1` / context C1: Callee return binding includes an unresolved target, clobber, or execution path.
- **unclassified_local_discriminator_guard** at `exception_noreturn_caller/V1` / G1 / context C1: Same-object discriminator and caller-context analysis returned an open frontier.
