# S1_4InterproceduralChildReturnViews

A pointer field LOAD returns a child object through one function, while another function conditionally returns either its own input or that child. Caller fields stay attached to context-qualified object views.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-s1-4-child-return-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 24 / 37 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 4 |
| Relations / fields / type uses / frontiers | 65 / 6 / 65 / 2 |
| Source instructions / exact encodings / observed bytes | 17 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_4_child_return_caller` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `s1_4_get_next` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `s1_4_choose_next_or_self` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `s1_4_child_return_caller` at `ram:0x980300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_4_get_next` at `ram:0x980100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_4_choose_next_or_self` at `ram:0x980200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_4_get_next

Entry: `ram:0x980100`; graph revision: 1; operations: 4; values: 6.

### Independent source-model oracle

```c
struct Node { Node *next; unsigned int value; };
Node *get_next(Node *p) { return p->next; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x980100 | 0 | INT_ADD | unique:0x980200:8 | register:0x8:8, const:0x0:8 |
| ram:0x980101 | 0 | LOAD | unique:0x980208:8 | const:0x1:8, unique:0x980200:8 |
| ram:0x980102 | 0 | COPY | register:0x0:8 | unique:0x980208:8 |
| ram:0x980103 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 0 | no |

## Function s1_4_choose_next_or_self

Entry: `ram:0x980200`; graph revision: 2; operations: 9; values: 12.

### Independent source-model oracle

```c
struct Node { Node *next; unsigned int value; };
Node *choose_next_or_self(Node *p, bool choose_next) {
    return choose_next ? p->next : p;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x980200 | 0 | INT_EQUAL | unique:0x980300:1 | register:0x10:4, const:0x1:4 |
| ram:0x980200 | 1 | CBRANCH | - | const:0x980203:8, unique:0x980300:1 |
| ram:0x980201 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x980201 | 1 | BRANCH | - | const:0x980204:8 |
| ram:0x980203 | 0 | INT_ADD | unique:0x980308:8 | register:0x8:8, const:0x0:8 |
| ram:0x980203 | 1 | LOAD | unique:0x980310:8 | const:0x1:8, unique:0x980308:8 |
| ram:0x980203 | 2 | COPY | register:0x0:8 | unique:0x980310:8 |
| ram:0x980203 | 3 | BRANCH | - | const:0x980204:8 |
| ram:0x980204 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  B_F1_4["block 4"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
  B_F1_2 -->|e4 / unconditional| B_F1_4
  B_F1_3 -->|e5 / unconditional| B_F1_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:4 == const:1:4` | no |
| 3 | 1 | 2 | `register:16:4 != const:1:4` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 6 | 8 bytes | read | 0 | no |

## Function s1_4_child_return_caller

Entry: `ram:0x980300`; graph revision: 3; operations: 11; values: 19.

### Independent source-model oracle

```c
struct Node { Node *next; unsigned int value; };
unsigned int inspect_children(Node *root, bool choose_next) {
    Node *child = get_next(root);
    observe(child->value);
    Node *selected = choose_next_or_self(root, choose_next);
    return selected->value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x980300 | 0 | COPY | register:0x18:8 | register:0x8:8 |
| ram:0x980300 | 1 | COPY | register:0x30:8 | register:0x10:8 |
| ram:0x980301 | 0 | CALL | - | const:0x980100:8 |
| ram:0x980302 | 0 | INT_ADD | unique:0x980400:8 | register:0x0:8, const:0x8:8 |
| ram:0x980303 | 0 | LOAD | unique:0x980408:4 | const:0x1:8, unique:0x980400:8 |
| ram:0x980304 | 0 | COPY | register:0x8:8 | register:0x18:8 |
| ram:0x980304 | 1 | COPY | register:0x10:4 | register:0x30:4 |
| ram:0x980305 | 0 | CALL | - | const:0x980200:8 |
| ram:0x980306 | 0 | INT_ADD | unique:0x980410:8 | register:0x0:8, const:0x8:8 |
| ram:0x980307 | 0 | LOAD | unique:0x980418:4 | const:0x1:8, unique:0x980410:8 |
| ram:0x980308 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 5 | 4 bytes | read | 8 | yes |
| 2 | 10 | 4 bytes | read | 8 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O12 (F0/V2), O19 (F0/V9) |
| 1 | O13 (F0/V3), O20 (F0/V10) |
| 2 | O15 (F0/V5), O23 (F0/V13) |
| 3 | O16 (F0/V6), O24 (F0/V14) |
| 4 | O35 (F1/V2), O36 (F1/V3) |
| 5 | O50 (F2/V2), O57 (F2/V9) |
| 6 | O52 (F2/V4), O53 (F2/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O12, O19 | `copy.same-width.bits.v1` |
| 1 | O13, O20 | `copy.same-width.bits.v1` |
| 2 | O15, O23 | `copy.same-width.bits.v1` |
| 3 | O16, O24 | `copy.same-width.bits.v1` |
| 4 | O35, O36 | `copy.same-width.bits.v1` |
| 5 | O50, O57 | `copy.same-width.bits.v1` |
| 6 | O52, O53 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C4: callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728))) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C7: callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4)))) | `(true && register:16:4 == const:1:4)` | must | machine observation |
| G9 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C4: callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728))) | `true` | may | prior row #2 / original machine field #2 / source guard context C1 `true` via call O3 / actual O13 / delta 0 |
| G9 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C7: callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4)))) | `(true && register:16:4 == const:1:4)` | may | prior row #3 / original machine field #3 / source guard context C2 `(true && register:16:4 == const:1:4)` via call O8 / actual O9 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 1 | yes | +0x8/4B / R | F0, F1 |
| S1 | G2, G3, G9 | 1 | yes | +0x0/8B / R / data pointer | F2, F3, F4, F5 |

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
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |
| G14 | unknown origin | - | - | unknown |
| G15 | unknown origin | - | - | unknown |
| G16 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O11 (s1_4_child_return_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (s1_4_child_return_caller / op5)` |
| `O11 (s1_4_child_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (s1_4_child_return_caller / op5)` |
| `O17 (s1_4_child_return_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (s1_4_child_return_caller / op5)` |
| `O17 (s1_4_child_return_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (s1_4_child_return_caller / op5)` |
| `O14 (s1_4_child_return_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (s1_4_child_return_caller / op10)` |
| `O14 (s1_4_child_return_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (s1_4_child_return_caller / op10)` |
| `O21 (s1_4_child_return_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (s1_4_child_return_caller / op10)` |
| `O21 (s1_4_child_return_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (s1_4_child_return_caller / op10)` |
| `O37 (s1_4_get_next / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (s1_4_get_next / op2)` |
| `O37 (s1_4_get_next / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (s1_4_get_next / op2)` |
| `O34 (s1_4_get_next / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (s1_4_get_next / op2)` |
| `O34 (s1_4_get_next / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (s1_4_get_next / op2)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:4 == const:1:4)` | `O45 (s1_4_choose_next_or_self / op6)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:4 == const:1:4)` | `O45 (s1_4_choose_next_or_self / op6)` |
| `O51 (s1_4_choose_next_or_self / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:4 == const:1:4)` | `O45 (s1_4_choose_next_or_self / op6)` |
| `O51 (s1_4_choose_next_or_self / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:4 == const:1:4)` | `O45 (s1_4_choose_next_or_self / op6)` |
| `O49 (s1_4_choose_next_or_self / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O40 (s1_4_choose_next_or_self / op1)` |
| `O54 (s1_4_choose_next_or_self / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O40 (s1_4_choose_next_or_self / op1)` |
| `O49 (s1_4_choose_next_or_self / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O41 (s1_4_choose_next_or_self / op2)` |
| `O17 (s1_4_child_return_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (s1_4_child_return_caller / op5)` |
| `O21 (s1_4_child_return_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (s1_4_child_return_caller / op10)` |
| `O25 (s1_4_child_return_caller / V15)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (s1_4_child_return_caller / op3)` |
| `O28 (s1_4_child_return_caller / V18)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O7 (s1_4_child_return_caller / op8)` |
| `O34 (s1_4_get_next / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (s1_4_get_next / op2)` |
| `O51 (s1_4_choose_next_or_self / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && register:16:4 == const:1:4)` | `O45 (s1_4_choose_next_or_self / op6)` |
| `O36 (s1_4_get_next / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728))` | `O2 (s1_4_child_return_caller / op3)` |
| `O53 (s1_4_choose_next_or_self / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4)))` | `O7 (s1_4_child_return_caller / op8)` |
| `O50 (s1_4_choose_next_or_self / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O7 (s1_4_child_return_caller / op8)` |
| `O23 (s1_4_child_return_caller / V13)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (true)` | `O2 (s1_4_child_return_caller / op3)` |
| `O50 (s1_4_choose_next_or_self / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:4 == const:1:4)` | `O42 (s1_4_choose_next_or_self / op3)` |
| `O19 (s1_4_child_return_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` | `O7 (s1_4_child_return_caller / op8)` |
| `O11 (s1_4_child_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (s1_4_child_return_caller / op5)` |
| `O14 (s1_4_child_return_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (s1_4_child_return_caller / op10)` |
| `O37 (s1_4_get_next / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (s1_4_get_next / op2)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && register:16:4 == const:1:4)` | `O45 (s1_4_choose_next_or_self / op6)` |
| `O35 (s1_4_get_next / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728))` | `O32 (s1_4_get_next / op3)` |
| `O52 (s1_4_choose_next_or_self / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4)))` | `O46 (s1_4_choose_next_or_self / op7)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O42 (s1_4_choose_next_or_self / op3)` |
| `O14 (s1_4_child_return_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O7 (s1_4_child_return_caller / op8)` |
| `O12 (s1_4_child_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` | `O5 (s1_4_child_return_caller / op6)` |
| `O36 (s1_4_get_next / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728))` | `O2 (s1_4_child_return_caller / op3)` |
| `O53 (s1_4_choose_next_or_self / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4)))` | `O7 (s1_4_child_return_caller / op8)` |
| `O50 (s1_4_choose_next_or_self / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O7 (s1_4_child_return_caller / op8)` |
| `O23 (s1_4_child_return_caller / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (true)` | `O2 (s1_4_child_return_caller / op3)` |
| `O19 (s1_4_child_return_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` | `O7 (s1_4_child_return_caller / op8)` |
| `O21 (s1_4_child_return_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O9 (s1_4_child_return_caller / op10)` |
| `O15 (s1_4_child_return_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728) && true)` | `O2 (s1_4_child_return_caller / op3)` |
| `O35 (s1_4_get_next / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728))` | `O32 (s1_4_get_next / op3)` |
| `O52 (s1_4_choose_next_or_self / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4)))` | `O46 (s1_4_choose_next_or_self / op7)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O42 (s1_4_choose_next_or_self / op3)` |
| `O12 (s1_4_child_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` | `O5 (s1_4_child_return_caller / op6)` |
| `O23 (s1_4_child_return_caller / V13)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728) && true)` | `O0 (s1_4_child_return_caller / op1)` |
| `O15 (s1_4_child_return_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728) && true)` | `O2 (s1_4_child_return_caller / op3)` |
| `O23 (s1_4_child_return_caller / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728) && true)` | `O0 (s1_4_child_return_caller / op1)` |
| `O20 (s1_4_child_return_caller / V10)` | integer | 32 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` | `O7 (s1_4_child_return_caller / op8)` |
| `O13 (s1_4_child_return_caller / V3)` | integer | 32 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` | `O6 (s1_4_child_return_caller / op7)` |
| `O21 (s1_4_child_return_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O8 (s1_4_child_return_caller / op9)` |
| `O14 (s1_4_child_return_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O8 (s1_4_child_return_caller / op9)` |
| `O51 (s1_4_choose_next_or_self / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `(true && register:16:4 == const:1:4)` | `O44 (s1_4_choose_next_or_self / op5)` |
| `O51 (s1_4_choose_next_or_self / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C14 / `(callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))) && ((true && register:16:4 == const:1:4))` | `O44 (s1_4_choose_next_or_self / op5)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(true && register:16:4 == const:1:4)` | `O44 (s1_4_choose_next_or_self / op5)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C14 / `(callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))) && ((true && register:16:4 == const:1:4))` | `O44 (s1_4_choose_next_or_self / op5)` |
| `O14 (s1_4_child_return_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | `O8 (s1_4_child_return_caller / op9)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `(true && register:16:4 == const:1:4)` | `O44 (s1_4_choose_next_or_self / op5)` |
| `O57 (s1_4_choose_next_or_self / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C14 / `(callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))) && ((true && register:16:4 == const:1:4))` | `O44 (s1_4_choose_next_or_self / op5)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / s1_4_child_return_caller / G0 +0x8 / 4 bytes / operation s1_4_child_return_caller O5 / constant address / original guard C0 `true` | — | s1_4_get_next O3 -> s1_4_child_return_caller O1 | C4 / s1_4_child_return_caller / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (target(s1_4_get_next@ram:9961728))` |
| field #1 / local observation / s1_4_child_return_caller / G1 +0x8 / 4 bytes / operation s1_4_child_return_caller O10 / constant address / original guard C0 `true` | — | s1_4_choose_next_or_self O5 -> s1_4_child_return_caller O4 | C7 / s1_4_child_return_caller / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4)))` |
| field #1 / local observation / s1_4_child_return_caller / G1 +0x8 / 4 bytes / operation s1_4_child_return_caller O10 / constant address / original guard C0 `true` | — | s1_4_choose_next_or_self O2 -> s1_4_child_return_caller O4 | C8 / s1_4_child_return_caller / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` |
| field #2 / local observation / s1_4_get_next / G2 +0x0 / 8 bytes / operation s1_4_get_next O2 / constant address / original guard C1 `true` | field #4 / s1_4_child_return_caller / G9 +0x0 / 8 bytes (delta +0x0, may; constant address; context C15: true) | s1_4_child_return_caller O13 -> s1_4_get_next O4 | C3 / s1_4_child_return_caller / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (true)` |
| field #3 / local observation / s1_4_choose_next_or_self / G3 +0x0 / 8 bytes / operation s1_4_choose_next_or_self O6 / constant address / original guard C2 `(true && register:16:4 == const:1:4)` | field #5 / s1_4_child_return_caller / G9 +0x0 / 8 bytes (delta +0x0, may; constant address; context C16: (true && register:16:4 == const:1:4)) | s1_4_child_return_caller O9 -> s1_4_choose_next_or_self O9 | C6 / s1_4_child_return_caller / `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F2 | - | B1 | e2 | `==` | O54 (32) | O55 (32) | O40 | may |
| C3 | 0 | yes | F0 | O37 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F0 | O11 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F0 | O12 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F0 | O57 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F0 | O14 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F0 | O14 | - | - | No typed atoms | - | - | - | - |
| C12 | 0 | yes | F2 | - | B1 | e2 | `==` | O54 (32) | O55 (32) | O40 | may |
| C13 | 0 | yes | F2 | - | B1 | e2 | `==` | O54 (32) | O55 (32) | O40 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C14 | C8 | s1_4_child_return_caller / F0 | `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` |
| C14 | C12 | s1_4_choose_next_or_self / F2 | `(true && register:16:4 == const:1:4)` |
| C15 | C1 | s1_4_get_next / F1 | `true` |
| C15 | C3 | s1_4_child_return_caller / F0 | `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=3) && (true)` |
| C16 | C2 | s1_4_choose_next_or_self / F2 | `(true && register:16:4 == const:1:4)` |
| C16 | C6 | s1_4_child_return_caller / F0 | `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O11["F0 / V1"]
  O12["F0 / V2"]
  O13["F0 / V3"]
  O14["F0 / V4"]
  O15["F0 / V5"]
  O16["F0 / V6"]
  O17["F0 / V7"]
  O18["F0 / V8"]
  O19["F0 / V9"]
  O20["F0 / V10"]
  O21["F0 / V11"]
  O22["F0 / V12"]
  O23["F0 / V13"]
  O24["F0 / V14"]
  O26["F0 / V16"]
  O27["F0 / V17"]
  O34["F1 / V1"]
  O35["F1 / V2"]
  O36["F1 / V3"]
  O37["F1 / V4"]
  O38["F1 / V5"]
  O39["F1 / V6"]
  O49["F2 / V1"]
  O50["F2 / V2"]
  O51["F2 / V3"]
  O52["F2 / V4"]
  O53["F2 / V5"]
  O54["F2 / V6"]
  O55["F2 / V7"]
  O57["F2 / V9"]
  O59["F2 / V11"]
  O60["F2 / V12"]
  O11 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O17
  O14 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O21
  O37 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O34
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O45| O51
  O23 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O15
  O24 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O16
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O17
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O17
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O18
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O18
  O12 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O5| O19
  O13 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O6| O20
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O21
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O21
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O22
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O22
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O34
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O34
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O35
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O35
  O35 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O32| O36
  O54 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O49
  O55 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O49
  O57 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O42| O50
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O51
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O51
  O60 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O52
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O52
  O52 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O46| O53
  O23 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O37
  O23 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O37
  O36 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O2| O11
  O36 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O2| O11
  O15 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O2| O12
  O15 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O2| O12
  O19 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O7| O57
  O19 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O7| O57
  O20 -.->|call argument / call argument transfer / 0..32 to 0..32 / c6 / boundary O7| O54
  O20 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c6 / boundary O7| O54
  O53 -.->|call return / call return transfer / 0..64 to 0..64 / c7 / boundary O7| O14
  O53 -.->|exact bits / call return transfer / 0..64 to 0..64 / c7 / boundary O7| O14
  O50 -.->|call return / call return transfer / 0..64 to 0..64 / c8 / boundary O7| O14
  O50 -.->|exact bits / call return transfer / 0..64 to 0..64 / c8 / boundary O7| O14
  O23 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O15
  O12 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O5| O19
  O35 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O32| O36
  O57 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O42| O50
  O52 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O46| O53
  O23 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O37
  O36 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O2| O11
  O15 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O2| O12
  O19 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O7| O57
  O53 -.->|same object / call return transfer / 0..64 to 0..64 / c7 / boundary O7| O14
  O50 -.->|same object / call return transfer / 0..64 to 0..64 / c8 / boundary O7| O14
  O11 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O17
  O14 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O21
  O11 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O17
  O14 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O21
  O14 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O8| O21
  O37 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O34
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c13 / boundary O44| O51
  O57 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c14 / boundary O44| O51
  O11 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O17
  O14 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O21
  O14 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O8| O21
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O11 | unspecified | O17 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +8 bytes | address calculation | O14 | unspecified | O21 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +0 bytes | address calculation | O37 | unspecified | O34 | unspecified | 1 | `true` | must | 31 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O51 | unspecified | 2 | `(true && register:16:4 == const:1:4)` | must | 45 |
| exact bits | exact identity | O23 | [0,64) | O15 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O24 | [0,64) | O16 | [0,64) | - | `true` | must | 1 |
| computed dependency | address calculation | O11 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O26 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O27 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O17 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| exact bits | exact identity | O12 | [0,64) | O19 | [0,64) | - | `true` | must | 5 |
| exact bits | exact identity | O13 | [0,32) | O20 | [0,32) | - | `true` | must | 6 |
| computed dependency | address calculation | O14 | unspecified | O21 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O26 | unspecified | O21 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O27 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O21 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O37 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O38 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O39 | unspecified | O35 | unspecified | - | `true` | may | 31 |
| computed dependency | memory load | O34 | unspecified | O35 | unspecified | - | `true` | may | 31 |
| exact bits | exact identity | O35 | [0,64) | O36 | [0,64) | - | `true` | must | 32 |
| computed dependency | computed | O54 | unspecified | O49 | unspecified | - | `true` | may | 40 |
| computed dependency | computed | O55 | unspecified | O49 | unspecified | - | `true` | may | 40 |
| exact bits | exact identity | O57 | [0,64) | O50 | [0,64) | - | `true` | must | 42 |
| computed dependency | address calculation | O57 | unspecified | O51 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O59 | unspecified | O51 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O60 | unspecified | O52 | unspecified | - | `true` | may | 45 |
| computed dependency | memory load | O51 | unspecified | O52 | unspecified | - | `true` | may | 45 |
| exact bits | exact identity | O52 | [0,64) | O53 | [0,64) | - | `true` | must | 46 |
| call argument | call argument transfer | O23 | [0,64) | O37 | [0,64) | 3 | `true` | may | 2 |
| exact bits | call argument transfer | O23 | [0,64) | O37 | [0,64) | 3 | `true` | may | 2 |
| call return | call return transfer | O36 | [0,64) | O11 | [0,64) | 4 | `target(s1_4_get_next@ram:9961728)` | may | 2 |
| exact bits | call return transfer | O36 | [0,64) | O11 | [0,64) | 4 | `target(s1_4_get_next@ram:9961728)` | may | 2 |
| call return | call return transfer | O15 | [0,64) | O12 | [0,64) | 5 | `target(s1_4_get_next@ram:9961728) && true` | may | 2 |
| exact bits | call return transfer | O15 | [0,64) | O12 | [0,64) | 5 | `target(s1_4_get_next@ram:9961728) && true` | may | 2 |
| call argument | call argument transfer | O19 | [0,64) | O57 | [0,64) | 6 | `true` | may | 7 |
| exact bits | call argument transfer | O19 | [0,64) | O57 | [0,64) | 6 | `true` | may | 7 |
| call argument | call argument transfer | O20 | [0,32) | O54 | [0,32) | 6 | `true` | may | 7 |
| exact bits | call argument transfer | O20 | [0,32) | O54 | [0,32) | 6 | `true` | may | 7 |
| call return | call return transfer | O53 | [0,64) | O14 | [0,64) | 7 | `(target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4))` | may | 7 |
| exact bits | call return transfer | O53 | [0,64) | O14 | [0,64) | 7 | `(target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4))` | may | 7 |
| call return | call return transfer | O50 | [0,64) | O14 | [0,64) | 8 | `(target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4))` | may | 7 |
| exact bits | call return transfer | O50 | [0,64) | O14 | [0,64) | 8 | `(target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4))` | may | 7 |
| same object | exact identity | O23 | [0,64) | O15 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O12 | [0,64) | O19 | [0,64) | - | `true` | must | 5 |
| same object | exact identity | O35 | [0,64) | O36 | [0,64) | - | `true` | must | 32 |
| same object | exact identity | O57 | [0,64) | O50 | [0,64) | - | `true` | must | 42 |
| same object | exact identity | O52 | [0,64) | O53 | [0,64) | - | `true` | must | 46 |
| same object | call argument transfer | O23 | [0,64) | O37 | [0,64) | 3 | `true` | may | 2 |
| same object | call return transfer | O36 | [0,64) | O11 | [0,64) | 4 | `target(s1_4_get_next@ram:9961728)` | may | 2 |
| same object | call return transfer | O15 | [0,64) | O12 | [0,64) | 5 | `target(s1_4_get_next@ram:9961728) && true` | may | 2 |
| same object | call argument transfer | O19 | [0,64) | O57 | [0,64) | 6 | `true` | may | 7 |
| same object | call return transfer | O53 | [0,64) | O14 | [0,64) | 7 | `(target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 == const:1:4))` | may | 7 |
| same object | call return transfer | O50 | [0,64) | O14 | [0,64) | 8 | `(target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4))` | may | 7 |
| subobject / delta +8 bytes | address calculation | O11 | unspecified | O17 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O14 | unspecified | O21 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O11 | unspecified | O17 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O14 | unspecified | O21 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +8 bytes | address calculation | O14 | unspecified | O21 | unspecified | 8 | `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | may | 8 |
| address expression / delta +0 bytes | address calculation | O37 | unspecified | O34 | unspecified | 1 | `true` | must | 30 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O51 | unspecified | 13 | `(true && register:16:4 == const:1:4)` | must | 44 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O51 | unspecified | 14 | `(callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))) && ((true && register:16:4 == const:1:4))` | may | 44 |
| subobject / delta +8 bytes | address calculation | O11 | unspecified | O17 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O14 | unspecified | O21 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +8 bytes | address calculation | O14 | unspecified | O21 | unspecified | 8 | `callsite(psm-function-sha256-v1-9d569973a9446225416b53f5de40beaa36d7e18bf4f2a11a273c14ba0a6098ff,op=8) && ((target(s1_4_choose_next_or_self@ram:9961984) && (true && register:16:4 != const:1:4)))` | may | 8 |

## Independent machine oracle

### MUST

- The `next` pointer slot is a field of the parent view at +0x00.
- The returned pointee's four-byte field read remains at +0x08 in a separate view.
- The conditional RAX result has two guarded source alternatives.

### MAY

- The two possible return owners have compatible observed +0x08 field use.

### MUST NOT

- The returned child is the same object as the parent on every path.
- The conditional return alternatives are an unconditional ExactBits or SameObject fact.

## Unresolved frontiers

- **call_return_incomplete** at `s1_4_child_return_caller/V3` / context C6 / bits [0,32): Callee return binding includes an unresolved target, clobber, or execution path.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `s1_4_choose_next_or_self/V4` / G9 / bits [0,64): An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: guard route did not match a field of the receiver object.
