# S1_2ScalarRepeatedCallsiteReturns

Two callsites invoke the same scalar helper with distinct constants. The helper computes x+1 and returns it through RAX; input, result, and traversal relations must remain callsite-matched.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `two-scalar-callsite-fixture-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 7 / 12 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 2 |
| Relations / fields / type uses / frontiers | 15 / 0 / 12 / 0 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `scalar_increment_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `repeated_scalar_callsite_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `scalar_increment_callee` at `ram:0x832100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `repeated_scalar_callsite_caller` at `ram:0x832000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function scalar_increment_callee

Entry: `ram:0x832100`; graph revision: 1; operations: 1; values: 3.

### Independent source-model oracle

```c
uint64_t fx_increment(uint64_t x) {
    return x + 1;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832100 | 0 | INT_ADD | register:0x0:8 | register:0x8:8, const:0x1:8 |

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

## Function repeated_scalar_callsite_caller

Entry: `ram:0x832000`; graph revision: 2; operations: 6; values: 9.

### Independent source-model oracle

```c
void fx_two_calls(void) {
    uint64_t first = fx_increment(0x111);
    uint64_t second = fx_increment(0x222);
    observe(first);
    observe(second);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832000 | 0 | COPY | register:0x8:8 | const:0x111:8 |
| ram:0x832000 | 1 | CALL | - | const:0x832100:8 |
| ram:0x832000 | 2 | COPY | unique:0x832100:8 | register:0x0:8 |
| ram:0x832000 | 3 | COPY | register:0x8:8 | const:0x222:8 |
| ram:0x832000 | 4 | CALL | - | const:0x832100:8 |
| ram:0x832000 | 5 | COPY | unique:0x832108:8 | register:0x0:8 |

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
| 0 | O10 (F1/V1), O13 (F1/V4) |
| 1 | O11 (F1/V2), O15 (F1/V6) |
| 2 | O12 (F1/V3), O16 (F1/V7) |
| 3 | O14 (F1/V5), O18 (F1/V9) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O1, O2 | `integer.constant.quantity_update.v1` |
| 1 | O10, O13 | `copy.same-width.bits.v1` |
| 2 | O11, O15 | `copy.same-width.bits.v1` |
| 3 | O12, O16 | `copy.same-width.bits.v1` |
| 4 | O14, O18 | `copy.same-width.bits.v1` |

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
| `O1 (scalar_increment_callee / V1)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O0 (scalar_increment_callee / op1)` |
| `O2 (scalar_increment_callee / V2)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O0 (scalar_increment_callee / op1)` |
| `O17 (repeated_scalar_callsite_caller / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O5 (repeated_scalar_callsite_caller / op2)` |
| `O17 (repeated_scalar_callsite_caller / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O8 (repeated_scalar_callsite_caller / op5)` |
| `O10 (repeated_scalar_callsite_caller / V1)` | integer | 64 bits | whole value | lower alternative | none | may | C1 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=2) && (target(scalar_increment_callee@ram:8593664))` | `O5 (repeated_scalar_callsite_caller / op2)` |
| `O11 (repeated_scalar_callsite_caller / V2)` | integer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=5) && (target(scalar_increment_callee@ram:8593664))` | `O8 (repeated_scalar_callsite_caller / op5)` |
| `O12 (repeated_scalar_callsite_caller / V3)` | integer | 64 bits | whole value | upper requirement | none | may | C0 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=2) && (true)` | `O5 (repeated_scalar_callsite_caller / op2)` |
| `O14 (repeated_scalar_callsite_caller / V5)` | integer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=5) && (true)` | `O8 (repeated_scalar_callsite_caller / op5)` |
| `O13 (repeated_scalar_callsite_caller / V4)` | integer | 64 bits | whole value | lower alternative | none | may | C1 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=2) && (target(scalar_increment_callee@ram:8593664))` | `O6 (repeated_scalar_callsite_caller / op3)` |
| `O15 (repeated_scalar_callsite_caller / V6)` | integer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=5) && (target(scalar_increment_callee@ram:8593664))` | `O9 (repeated_scalar_callsite_caller / op6)` |
| `O16 (repeated_scalar_callsite_caller / V7)` | integer | 64 bits | whole value | upper requirement | none | may | C0 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=2) && (true)` | `O4 (repeated_scalar_callsite_caller / op1)` |
| `O18 (repeated_scalar_callsite_caller / V9)` | integer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-d5353d153cdfcf3ecc43a51af97a89d428941250091b485065679829ca811fac,op=5) && (true)` | `O7 (repeated_scalar_callsite_caller / op4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F1 | O2 | - | - | No typed atoms | - | - | - | - |
| C1 | 0 | yes | F1 | O10 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F1 | O2 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O11 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O1["F0 / V1"]
  O2["F0 / V2"]
  O3["F0 / V3"]
  O10["F1 / V1"]
  O11["F1 / V2"]
  O12["F1 / V3"]
  O13["F1 / V4"]
  O14["F1 / V5"]
  O15["F1 / V6"]
  O16["F1 / V7"]
  O18["F1 / V9"]
  O2 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O1
  O2 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O0| O1
  O3 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O1
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O12
  O10 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O13
  O18 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O14
  O11 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O15
  O12 -.->|call argument / call argument transfer / 0..64 to 0..64 / c0 / boundary O5| O2
  O12 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c0 / boundary O5| O2
  O1 -.->|call return / call return transfer / 0..64 to 0..64 / c1 / boundary O5| O10
  O1 -.->|exact bits / call return transfer / 0..64 to 0..64 / c1 / boundary O5| O10
  O14 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O8| O2
  O14 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O8| O2
  O1 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O8| O11
  O1 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O8| O11
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| computed dependency | computed | O2 | unspecified | O1 | unspecified | - | `true` | may | 0 |
| semantic quantity | computed | O2 | unspecified | O1 | unspecified | - | `true` | hypothesis | 0 |
| computed dependency | computed | O3 | unspecified | O1 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O16 | [0,64) | O12 | [0,64) | - | `true` | must | 4 |
| exact bits | exact identity | O10 | [0,64) | O13 | [0,64) | - | `true` | must | 6 |
| exact bits | exact identity | O18 | [0,64) | O14 | [0,64) | - | `true` | must | 7 |
| exact bits | exact identity | O11 | [0,64) | O15 | [0,64) | - | `true` | must | 9 |
| call argument | call argument transfer | O12 | [0,64) | O2 | [0,64) | 0 | `true` | may | 5 |
| exact bits | call argument transfer | O12 | [0,64) | O2 | [0,64) | 0 | `true` | may | 5 |
| call return | call return transfer | O1 | [0,64) | O10 | [0,64) | 1 | `target(scalar_increment_callee@ram:8593664)` | may | 5 |
| exact bits | call return transfer | O1 | [0,64) | O10 | [0,64) | 1 | `target(scalar_increment_callee@ram:8593664)` | may | 5 |
| call argument | call argument transfer | O14 | [0,64) | O2 | [0,64) | 2 | `true` | may | 8 |
| exact bits | call argument transfer | O14 | [0,64) | O2 | [0,64) | 2 | `true` | may | 8 |
| call return | call return transfer | O1 | [0,64) | O11 | [0,64) | 3 | `target(scalar_increment_callee@ram:8593664)` | may | 8 |
| exact bits | call return transfer | O1 | [0,64) | O11 | [0,64) | 3 | `target(scalar_increment_callee@ram:8593664)` | may | 8 |

## Independent machine oracle

### MUST

- The first call resolves RCX from constant 0x111 and the second resolves RCX from constant 0x222.
- Both calls resolve their RAX result to the same static INT_ADD operation in the shared callee.

### MAY

- The shared callee formal and arithmetic result appear under separate callsite contexts.

### MUST NOT

- The first input never reaches the second call's RAX effect, and the second input never reaches the first.

## Unresolved frontiers

No unresolved frontiers were returned.
