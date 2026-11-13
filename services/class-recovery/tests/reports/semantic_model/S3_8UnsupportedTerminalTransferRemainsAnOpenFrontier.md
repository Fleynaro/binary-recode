# S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier

A precise +0x08 field read executes before an opaque terminal transfer. The provider identifies neither its destination nor whether it is an unwind, trap, or architecture-specific transfer. The later decoded +0x10 read therefore remains an open route: it is not falsely labeled unreachable, and its uncertainty does not flow backward to the already established read.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s3-8-unsupported-terminal-transfer-frontier` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 6 / 10 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 14 / 2 / 11 / 3 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `unsupported_terminal_transfer` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `unsupported_terminal_transfer` at `ram:0x936300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function unsupported_terminal_transfer

Entry: `ram:0x936300`; graph revision: 1; operations: 6; values: 10.

### Independent source-model oracle

```c
struct Record { unsigned int before_transfer; unsigned int after_transfer; };
void inspect_before_opaque_terminal(Record *p) {
    read(p->before_transfer);
    opaque_terminal_transfer();
    read(p->after_transfer); // Target reachability is intentionally unresolved.
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936300 | 0 | INT_ADD | unique:0x936400:8 | register:0x8:8, const:0x8:8 |
| ram:0x936300 | 1 | LOAD | unique:0x936408:4 | const:0x1:8, unique:0x936400:8 |
| ram:0x936301 | 0 | CALLOTHER | - | const:0xfeed:8 |
| ram:0x936302 | 0 | INT_ADD | unique:0x936410:8 | register:0x8:8, const:0x10:8 |
| ram:0x936302 | 1 | LOAD | unique:0x936418:4 | const:0x1:8, unique:0x936410:8 |
| ram:0x936303 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  ENTRY_F0 -->|entry e1| B_F0_1
  UNKNOWN_F0_E2(["unknown successor"])
  B_F0_1 -->|e2 / unresolved| UNKNOWN_F0_E2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | unresolved | `unknown_terminal_transfer` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | yes |
| 2 | 5 | 4 bytes | read | 16 | yes |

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
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/4B / R<br>+0x10/4B / R | F0, F1 |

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
| `O10 (unsupported_terminal_transfer / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unsupported_terminal_transfer / op2)` |
| `O10 (unsupported_terminal_transfer / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unsupported_terminal_transfer / op2)` |
| `O6 (unsupported_terminal_transfer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unsupported_terminal_transfer / op2)` |
| `O6 (unsupported_terminal_transfer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unsupported_terminal_transfer / op2)` |
| `O10 (unsupported_terminal_transfer / V5)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C1 / `unknown(cfg_path)` | `O4 (unsupported_terminal_transfer / op5)` |
| `O10 (unsupported_terminal_transfer / V5)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C1 / `unknown(cfg_path)` | `O4 (unsupported_terminal_transfer / op5)` |
| `O8 (unsupported_terminal_transfer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C1 / `unknown(cfg_path)` | `O4 (unsupported_terminal_transfer / op5)` |
| `O8 (unsupported_terminal_transfer / V3)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C1 / `unknown(cfg_path)` | `O4 (unsupported_terminal_transfer / op5)` |
| `O6 (unsupported_terminal_transfer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unsupported_terminal_transfer / op2)` |
| `O8 (unsupported_terminal_transfer / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C1 / `unknown(cfg_path)` | `O4 (unsupported_terminal_transfer / op5)` |
| `O10 (unsupported_terminal_transfer / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unsupported_terminal_transfer / op2)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |
| C1 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |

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
  O14["F0 / V9"]
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O10 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O4| O8
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O6 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O8
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O8
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O9
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O10 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O3| O8
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O10 | unspecified | O8 | unspecified | 1 | `unknown(cfg_path)` | unknown | 4 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O12 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O10 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O14 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O12 | unspecified | O9 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 4 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O10 | unspecified | O8 | unspecified | 4 | `unknown(cfg_path)` | unknown | 3 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |

## Independent machine oracle

### MUST

- The earlier +0x08 read keeps its exact true context and MUST field evidence.
- The terminal opaque transfer creates one explicit unresolved CFG edge and an incomplete-graph frontier.

### MAY

- The later +0x10 read remains visible under an unknown CFG path and is not certified as reachable or dead.

### MUST NOT

- The opaque terminal operation is silently treated as an ordinary function exit.
- The later read is reported as definitely unreachable despite the unresolved transfer destination.
- An unknown unwind guard from the later frontier contaminates the earlier +0x08 read.

## Unresolved frontiers

- **cfg_edge_unknown** at `unsupported_terminal_transfer/O3`: One or more CFG successor edges or path predicates from this operation remain unresolved; observations below them are not exhaustive.
- **field_guard_unresolved** at `unsupported_terminal_transfer/O5` / G0 / context C1: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **unclassified_local_discriminator_guard** at `unsupported_terminal_transfer/V5` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
