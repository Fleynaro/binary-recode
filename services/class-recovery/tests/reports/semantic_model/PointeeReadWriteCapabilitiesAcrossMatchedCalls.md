# PointeeReadWriteCapabilitiesAcrossMatchedCalls

One caller passes the same pointer through a read-only helper and a write helper. Each memory requirement must travel backward to its matched call actual while retaining a distinct invocation context.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `pointee-read-write-capabilities-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 14 / 22 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 33 / 4 / 26 / 0 |
| Source instructions / exact encodings / observed bytes | 14 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `read_record_value` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `write_record_value` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `use_record_capabilities` | 0 / 7 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `read_record_value` at `ram:0x846100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `write_record_value` at `ram:0x846200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `use_record_capabilities` at `ram:0x846000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function read_record_value

Entry: `ram:0x846100`; graph revision: 1; operations: 4; values: 7.

### Independent source-model oracle

```c
uint64_t read_record_value(const Record *p) {
    return p->field_0x08;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846100 | 0 | INT_ADD | unique:0x846200:8 | register:0x8:8, const:0x8:8 |
| ram:0x846101 | 0 | LOAD | unique:0x846208:8 | const:0x1:8, unique:0x846200:8 |
| ram:0x846102 | 0 | COPY | register:0x0:8 | unique:0x846208:8 |
| ram:0x846103 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 8 | no |

## Function write_record_value

Entry: `ram:0x846200`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_record_value(Record *p, uint64_t value) {
    p->field_0x08 = value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846200 | 0 | INT_ADD | unique:0x846300:8 | register:0x8:8, const:0x8:8 |
| ram:0x846201 | 0 | STORE | - | const:0x1:8, unique:0x846300:8, register:0x10:8 |
| ram:0x846202 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | write | 8 | no |

## Function use_record_capabilities

Entry: `ram:0x846000`; graph revision: 3; operations: 7; values: 9.

### Independent source-model oracle

```c
void use_record_capabilities(Record *p) {
    read_record_value(p);
    write_record_value(p, 0x2a);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846000 | 0 | COPY | unique:0x846100:8 | const:0x910000:8 |
| ram:0x846001 | 0 | COPY | register:0x8:8 | unique:0x846100:8 |
| ram:0x846002 | 0 | CALL | - | const:0x846100:8 |
| ram:0x846003 | 0 | COPY | register:0x8:8 | unique:0x846100:8 |
| ram:0x846004 | 0 | COPY | register:0x10:8 | const:0x2a:8 |
| ram:0x846005 | 0 | CALL | - | const:0x846200:8 |
| ram:0x846006 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
  B_F2_2 -->|e3 / unconditional| B_F2_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O27 (F2/V1), O28 (F2/V2), O29 (F2/V3), O31 (F2/V5) |
| 2 | O30 (F2/V4), O33 (F2/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O27, O28, O29, O31 | `copy.same-width.bits.v1` |
| 2 | O30, O33 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G7 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O3 / actual O2 / delta 0 |
| G7 | 8 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O6 / actual O3 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/8B / R | F0 |
| S1 | G1 | 1 | yes | +0x8/8B / W | F1 |
| S2 | G7 | 1 | yes | +0x8/8B / RW | F2, F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (read_record_value / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (read_record_value / op2)` |
| `O7 (read_record_value / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (read_record_value / op2)` |
| `O4 (read_record_value / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (read_record_value / op2)` |
| `O4 (read_record_value / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (read_record_value / op2)` |
| `O15 (write_record_value / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (write_record_value / op2)` |
| `O15 (write_record_value / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (write_record_value / op2)` |
| `O14 (write_record_value / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (write_record_value / op2)` |
| `O14 (write_record_value / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (write_record_value / op2)` |
| `O4 (read_record_value / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (read_record_value / op2)` |
| `O14 (write_record_value / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O12 (write_record_value / op2)` |
| `O32 (use_record_capabilities / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O22 (use_record_capabilities / op3)` |
| `O34 (use_record_capabilities / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25 (use_record_capabilities / op6)` |
| `O28 (use_record_capabilities / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` | `O22 (use_record_capabilities / op3)` |
| `O29 (use_record_capabilities / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` | `O25 (use_record_capabilities / op6)` |
| `O7 (read_record_value / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (read_record_value / op2)` |
| `O15 (write_record_value / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O12 (write_record_value / op2)` |
| `O27 (use_record_capabilities / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` | `O21 (use_record_capabilities / op2)` |
| `O27 (use_record_capabilities / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` | `O23 (use_record_capabilities / op4)` |
| `O28 (use_record_capabilities / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` | `O22 (use_record_capabilities / op3)` |
| `O29 (use_record_capabilities / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` | `O25 (use_record_capabilities / op6)` |
| `O31 (use_record_capabilities / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` | `O20 (use_record_capabilities / op1)` |
| `O31 (use_record_capabilities / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` | `O20 (use_record_capabilities / op1)` |
| `O27 (use_record_capabilities / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` | `O21 (use_record_capabilities / op2)` |
| `O27 (use_record_capabilities / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` | `O23 (use_record_capabilities / op4)` |
| `O31 (use_record_capabilities / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` | `O20 (use_record_capabilities / op1)` |
| `O31 (use_record_capabilities / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` | `O20 (use_record_capabilities / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / read_record_value / G0 +0x8 / 8 bytes / operation read_record_value O2 / constant address / original guard C0 `true` | field #2 / use_record_capabilities / G7 +0x8 / 8 bytes (delta +0x0, may; constant address; context C6: true) | use_record_capabilities O2 -> read_record_value O4 | C2 / use_record_capabilities / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` |
| field #1 / local observation / write_record_value / G1 +0x8 / 8 bytes / operation write_record_value O2 / constant address / original guard C1 `true` | field #3 / use_record_capabilities / G7 +0x8 / 8 bytes (delta +0x0, may; constant address; context C7: true) | use_record_capabilities O3 -> write_record_value O2 | C3 / use_record_capabilities / `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F2 | O7 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F2 | O15 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C0 | read_record_value / F0 | `true` |
| C6 | C2 | use_record_capabilities / F2 | `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=3) && (true)` |
| C7 | C1 | write_record_value / F1 | `true` |
| C7 | C3 | use_record_capabilities / F2 | `callsite(psm-function-sha256-v1-cc7a8c93d04295ee87dc2dc6d49c26acee5b05b651689ed78af662e8c5a04a4d,op=6) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O9["F0 / V6"]
  O14["F1 / V1"]
  O15["F1 / V2"]
  O16["F1 / V3"]
  O18["F1 / V5"]
  O27["F2 / V1"]
  O28["F2 / V2"]
  O29["F2 / V3"]
  O30["F2 / V4"]
  O31["F2 / V5"]
  O33["F2 / V7"]
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O14
  O30 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary none| O18
  O33 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O30
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O14
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O14
  O31 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O27
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O21| O28
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O23| O29
  O33 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O30
  O28 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O22| O7
  O28 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O22| O7
  O29 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O25| O15
  O29 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O25| O15
  O30 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O25| O18
  O30 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O25| O18
  O31 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O20| O27
  O27 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O21| O28
  O27 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O23| O29
  O28 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O22| O7
  O29 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O25| O15
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O14
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O14
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O14
  O18 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O5
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 12 |
| exact bits | exact identity | O30 | [0,64) | O18 | [0,64) | - | `true` | may | - |
| exact bits | exact identity | O33 | [0,64) | O30 | [0,64) | - | `true` | may | 24 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| computed dependency | address calculation | O15 | unspecified | O14 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O16 | unspecified | O14 | unspecified | - | `true` | may | 11 |
| exact bits | exact identity | O31 | [0,64) | O27 | [0,64) | - | `true` | must | 20 |
| exact bits | exact identity | O27 | [0,64) | O28 | [0,64) | - | `true` | must | 21 |
| exact bits | exact identity | O27 | [0,64) | O29 | [0,64) | - | `true` | must | 23 |
| exact bits | exact identity | O33 | [0,64) | O30 | [0,64) | - | `true` | must | 24 |
| call argument | call argument transfer | O28 | [0,64) | O7 | [0,64) | 2 | `true` | may | 22 |
| exact bits | call argument transfer | O28 | [0,64) | O7 | [0,64) | 2 | `true` | may | 22 |
| call argument | call argument transfer | O29 | [0,64) | O15 | [0,64) | 3 | `true` | may | 25 |
| exact bits | call argument transfer | O29 | [0,64) | O15 | [0,64) | 3 | `true` | may | 25 |
| call argument | call argument transfer | O30 | [0,64) | O18 | [0,64) | 3 | `true` | may | 25 |
| exact bits | call argument transfer | O30 | [0,64) | O18 | [0,64) | 3 | `true` | may | 25 |
| same object | exact identity | O31 | [0,64) | O27 | [0,64) | - | `true` | must | 20 |
| same object | exact identity | O27 | [0,64) | O28 | [0,64) | - | `true` | must | 21 |
| same object | exact identity | O27 | [0,64) | O29 | [0,64) | - | `true` | must | 23 |
| same object | call argument transfer | O28 | [0,64) | O7 | [0,64) | 2 | `true` | may | 22 |
| same object | call argument transfer | O29 | [0,64) | O15 | [0,64) | 3 | `true` | may | 25 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 11 |
| type assignability | unspecified | O18 | unspecified | O5 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The LOAD in read_record_value produces a read-pointee upper requirement on its RCX formal.
- The STORE in write_record_value produces a write-pointee upper requirement on its RCX formal.
- Both requirements flow back through their own call-argument bindings to the shared caller pointer.

### MAY

- The shared caller value is read in one call context and written in another.

### MUST NOT

- A read requirement is not copied into the writer call context, and a write requirement is not copied into the reader call context.
- No absent capability is interpreted as a proof that the memory cannot be accessed in that way.

## Unresolved frontiers

No unresolved frontiers were returned.
