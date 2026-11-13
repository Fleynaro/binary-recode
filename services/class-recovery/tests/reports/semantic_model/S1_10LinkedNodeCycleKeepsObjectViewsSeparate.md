# S1_10LinkedNodeCycleKeepsObjectViewsSeparate

This machine-only program walks nullable World head/last pointers through a bounded loop, reads a guarded nested next->value path and recursive Link fields, stores reciprocal next/previous links, and invokes splice once with the same actual pointer in both argument positions. The report must keep pointer-slot storage, loaded pointee views, loop recurrence, and call-boundary aliasing inspectable without treating every node as one runtime object.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-10-nullable-recursive-links-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 39 / 52 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 8 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 91 / 10 / 77 / 7 |
| Source instructions / exact encodings / observed bytes | 19 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_10_link_splice` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `s1_10_link_self_splice` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `s1_10_link_world_walk` | 0 / 9 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `s1_10_link_splice` at `ram:0x9b1000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_10_link_self_splice` at `ram:0x9b2000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_10_link_world_walk` at `ram:0x9b0000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_10_link_world_walk

Entry: `ram:0x9b0000`; graph revision: 1; operations: 29; values: 39.

### Independent source-model oracle

```c
struct FxLink { FxLink *next; FxLink *previous; unsigned long long value; };
struct FxWorld { FxLink *head; FxLink *last; };
void fx_link_walk(FxWorld *world) {
    FxLink *node = world->head;
    for (unsigned int k = 0; node != nullptr && k != 64; ++k) {
        (void)node->value;
        FxLink *next = node->next;
        if (next != nullptr) (void)next->value;
        node = next;
    }
    if (world->last != nullptr) (void)world->last->value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b0000 | 0 | INT_ADD | unique:0x9b0100:8 | register:0x8:8, const:0x0:8 |
| ram:0x9b0000 | 1 | LOAD | unique:0x9b0108:8 | const:0x1:8, unique:0x9b0100:8 |
| ram:0x9b0000 | 2 | INT_ADD | unique:0x9b0110:8 | register:0x8:8, const:0x8:8 |
| ram:0x9b0000 | 3 | LOAD | unique:0x9b0118:8 | const:0x1:8, unique:0x9b0110:8 |
| ram:0x9b0000 | 4 | COPY | register:0x40:8 | unique:0x9b0108:8 |
| ram:0x9b0000 | 5 | COPY | unique:0x9b0128:4 | const:0x0:4 |
| ram:0x9b0000 | 6 | BRANCH | - | const:0x9b0010:8 |
| ram:0x9b0010 | 0 | INT_EQUAL | unique:0x9b0120:1 | register:0x40:8, const:0x0:8 |
| ram:0x9b0010 | 1 | CBRANCH | - | const:0x9b0015:8, unique:0x9b0120:1 |
| ram:0x9b0011 | 0 | INT_EQUAL | unique:0x9b0130:1 | unique:0x9b0128:4, const:0x40:4 |
| ram:0x9b0011 | 1 | CBRANCH | - | const:0x9b0015:8, unique:0x9b0130:1 |
| ram:0x9b0012 | 0 | INT_ADD | unique:0x9b0138:8 | register:0x40:8, const:0x10:8 |
| ram:0x9b0012 | 1 | LOAD | unique:0x9b0140:8 | const:0x1:8, unique:0x9b0138:8 |
| ram:0x9b0012 | 2 | INT_ADD | unique:0x9b0148:8 | register:0x40:8, const:0x0:8 |
| ram:0x9b0012 | 3 | LOAD | unique:0x9b0150:8 | const:0x1:8, unique:0x9b0148:8 |
| ram:0x9b0012 | 4 | INT_EQUAL | unique:0x9b0158:1 | unique:0x9b0150:8, const:0x0:8 |
| ram:0x9b0012 | 5 | CBRANCH | - | const:0x9b0014:8, unique:0x9b0158:1 |
| ram:0x9b0013 | 0 | INT_ADD | unique:0x9b0160:8 | unique:0x9b0150:8, const:0x10:8 |
| ram:0x9b0013 | 1 | LOAD | unique:0x9b0168:8 | const:0x1:8, unique:0x9b0160:8 |
| ram:0x9b0013 | 2 | BRANCH | - | const:0x9b0014:8 |
| ram:0x9b0014 | 0 | COPY | register:0x40:8 | unique:0x9b0150:8 |
| ram:0x9b0014 | 1 | INT_ADD | unique:0x9b0128:4 | unique:0x9b0128:4, const:0x1:4 |
| ram:0x9b0014 | 2 | BRANCH | - | const:0x9b0010:8 |
| ram:0x9b0015 | 0 | INT_EQUAL | unique:0x9b0170:1 | unique:0x9b0118:8, const:0x0:8 |
| ram:0x9b0015 | 1 | CBRANCH | - | const:0x9b0018:8, unique:0x9b0170:1 |
| ram:0x9b0016 | 0 | INT_ADD | unique:0x9b0178:8 | unique:0x9b0118:8, const:0x10:8 |
| ram:0x9b0016 | 1 | LOAD | unique:0x9b0180:8 | const:0x1:8, unique:0x9b0178:8 |
| ram:0x9b0016 | 2 | BRANCH | - | const:0x9b0018:8 |
| ram:0x9b0018 | 0 | RETURN | - | const:0x0:8 |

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
  B_F0_7["block 7"]
  B_F0_8["block 8"]
  B_F0_9["block 9"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / guarded| B_F0_7
  B_F0_2 -->|e4 / guarded| B_F0_3
  B_F0_3 -->|e5 / guarded| B_F0_7
  B_F0_3 -->|e6 / guarded| B_F0_4
  B_F0_4 -->|e7 / guarded| B_F0_6
  B_F0_4 -->|e8 / guarded| B_F0_5
  B_F0_5 -->|e9 / unconditional| B_F0_6
  B_F0_6 -->|e10 / unconditional| B_F0_2
  B_F0_7 -->|e11 / guarded| B_F0_9
  B_F0_7 -->|e12 / guarded| B_F0_8
  B_F0_8 -->|e13 / unconditional| B_F0_9
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 7 | `value:v27[register:64:8] == const:0:8` | no |
| 4 | 2 | 3 | `value:v27[register:64:8] != const:0:8` | no |
| 5 | 3 | 7 | `value:v29[unique:10158376:4] == const:64:4` | no |
| 6 | 3 | 4 | `value:v29[unique:10158376:4] != const:64:4` | no |
| 7 | 4 | 6 | `value:v12[unique:10158416:8] == const:0:8` | no |
| 8 | 4 | 5 | `value:v12[unique:10158416:8] != const:0:8` | no |
| 9 | 5 | 6 | `true` | no |
| 10 | 6 | 2 | `true` | yes |
| 11 | 7 | 9 | `value:v36[unique:10158360:8] == const:0:8` | no |
| 12 | 7 | 8 | `value:v36[unique:10158360:8] != const:0:8` | no |
| 13 | 8 | 9 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 0 | no |
| 2 | 4 | 8 bytes | read | 8 | no |
| 3 | 13 | 8 bytes | read | 16 | no |
| 4 | 15 | 8 bytes | read | 0 | no |
| 5 | 19 | 8 bytes | read | 16 | no |
| 6 | 27 | 8 bytes | read | 16 | no |

## Function s1_10_link_splice

Entry: `ram:0x9b1000`; graph revision: 2; operations: 5; values: 7.

### Independent source-model oracle

```c
struct FxLink { FxLink *next; FxLink *previous; unsigned long long value; };
void fx_link_splice(FxLink *a, FxLink *b) {
    a->next = b;
    b->previous = a;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b1000 | 0 | INT_ADD | unique:0x9b1100:8 | register:0x8:8, const:0x0:8 |
| ram:0x9b1001 | 0 | STORE | - | const:0x1:8, unique:0x9b1100:8, register:0x10:8 |
| ram:0x9b1002 | 0 | INT_ADD | unique:0x9b1108:8 | register:0x10:8, const:0x8:8 |
| ram:0x9b1003 | 0 | STORE | - | const:0x1:8, unique:0x9b1108:8, register:0x8:8 |
| ram:0x9b1004 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | write | 0 | no |
| 2 | 4 | 8 bytes | write | 8 | no |

## Function s1_10_link_self_splice

Entry: `ram:0x9b2000`; graph revision: 3; operations: 5; values: 6.

### Independent source-model oracle

```c
void fx_link_self_splice(FxLink *node) {
    fx_link_splice(node, node);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b2000 | 0 | COPY | register:0x18:8 | register:0x8:8 |
| ram:0x9b2001 | 0 | COPY | register:0x8:8 | register:0x18:8 |
| ram:0x9b2002 | 0 | COPY | register:0x10:8 | register:0x18:8 |
| ram:0x9b2003 | 0 | CALL | - | const:0x9b1000:8 |
| ram:0x9b2004 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O17 (F1/V1), O18 (F1/V2), O19 (F1/V3), O20 (F1/V4) |
| 1 | O53 (F2/V2), O56 (F2/V5) |
| 2 | O57 (F2/V6), O76 (F2/V25) |
| 3 | O67 (F2/V16), O84 (F2/V33) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O17, O18, O19, O20 | `copy.same-width.bits.v1` |
| 1 | O53, O56 | `copy.same-width.bits.v1` |
| 2 | O57, O76 | `copy.same-width.bits.v1` |
| 3 | O67, O84 | `copy.same-width.bits.v1` |
| 4 | O68, O85 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, unknown, C3: unknown(cfg_path))<br/>data pointer (unspecified width, unknown, C2: unknown(cfg_path)) | `unknown(cfg_path)` | unknown | machine observation |
| G3 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |
| G4 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |
| G5 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |
| G11 | 0 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O4 / actual O2 / delta 0 |
| G11 | 8 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | may | prior row #1 / original machine field #1 / source guard context C0 `true` via call O4 / actual O3 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/8B / W / data pointer | F0 |
| S1 | G1 | 1 | yes | +0x8/8B / W / data pointer | F1 |
| S2 | G2 | 2 | yes | +0x0/8B / R<br>+0x8/8B / R | F2, F3 |
| S3 | G3 | 2 | yes | +0x0/8B / R / data pointer<br>+0x10/8B / R | F4, F5 |
| S4 | G4, G5 | 1 | yes | +0x10/8B / R | F6, F7 |
| S5 | G11 | 2 | yes | +0x0/8B / W / data pointer<br>+0x8/8B / W / data pointer | F8, F9 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (s1_10_link_splice / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O7 (s1_10_link_splice / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O5 (s1_10_link_splice / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O5 (s1_10_link_splice / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O10 (s1_10_link_splice / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O10 (s1_10_link_splice / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O6 (s1_10_link_splice / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O6 (s1_10_link_splice / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O72 (s1_10_link_world_walk / V21)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (s1_10_link_world_walk / op2)` |
| `O72 (s1_10_link_world_walk / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (s1_10_link_world_walk / op2)` |
| `O52 (s1_10_link_world_walk / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (s1_10_link_world_walk / op2)` |
| `O52 (s1_10_link_world_walk / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (s1_10_link_world_walk / op2)` |
| `O72 (s1_10_link_world_walk / V21)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (s1_10_link_world_walk / op4)` |
| `O72 (s1_10_link_world_walk / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (s1_10_link_world_walk / op4)` |
| `O54 (s1_10_link_world_walk / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (s1_10_link_world_walk / op4)` |
| `O54 (s1_10_link_world_walk / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (s1_10_link_world_walk / op4)` |
| `O78 (s1_10_link_world_walk / V27)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C2 / `unknown(cfg_path)` | `O35 (s1_10_link_world_walk / op13)` |
| `O78 (s1_10_link_world_walk / V27)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C2 / `unknown(cfg_path)` | `O35 (s1_10_link_world_walk / op13)` |
| `O60 (s1_10_link_world_walk / V9)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C2 / `unknown(cfg_path)` | `O35 (s1_10_link_world_walk / op13)` |
| `O60 (s1_10_link_world_walk / V9)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C2 / `unknown(cfg_path)` | `O35 (s1_10_link_world_walk / op13)` |
| `O78 (s1_10_link_world_walk / V27)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C2 / `unknown(cfg_path)` | `O37 (s1_10_link_world_walk / op15)` |
| `O78 (s1_10_link_world_walk / V27)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C2 / `unknown(cfg_path)` | `O37 (s1_10_link_world_walk / op15)` |
| `O62 (s1_10_link_world_walk / V11)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C2 / `unknown(cfg_path)` | `O37 (s1_10_link_world_walk / op15)` |
| `O62 (s1_10_link_world_walk / V11)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C2 / `unknown(cfg_path)` | `O37 (s1_10_link_world_walk / op15)` |
| `O63 (s1_10_link_world_walk / V12)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C3 / `unknown(cfg_path)` | `O41 (s1_10_link_world_walk / op19)` |
| `O63 (s1_10_link_world_walk / V12)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C3 / `unknown(cfg_path)` | `O41 (s1_10_link_world_walk / op19)` |
| `O65 (s1_10_link_world_walk / V14)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C3 / `unknown(cfg_path)` | `O41 (s1_10_link_world_walk / op19)` |
| `O65 (s1_10_link_world_walk / V14)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C3 / `unknown(cfg_path)` | `O41 (s1_10_link_world_walk / op19)` |
| `O87 (s1_10_link_world_walk / V36)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C4 / `unknown(cfg_path)` | `O49 (s1_10_link_world_walk / op27)` |
| `O87 (s1_10_link_world_walk / V36)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C4 / `unknown(cfg_path)` | `O49 (s1_10_link_world_walk / op27)` |
| `O70 (s1_10_link_world_walk / V19)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C4 / `unknown(cfg_path)` | `O49 (s1_10_link_world_walk / op27)` |
| `O70 (s1_10_link_world_walk / V19)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C4 / `unknown(cfg_path)` | `O49 (s1_10_link_world_walk / op27)` |
| `O58 (s1_10_link_world_walk / V7)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O30 (s1_10_link_world_walk / op8)` |
| `O58 (s1_10_link_world_walk / V7)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O31 (s1_10_link_world_walk / op9)` |
| `O59 (s1_10_link_world_walk / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O32 (s1_10_link_world_walk / op10)` |
| `O80 (s1_10_link_world_walk / V29)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O32 (s1_10_link_world_walk / op10)` |
| `O59 (s1_10_link_world_walk / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O33 (s1_10_link_world_walk / op11)` |
| `O64 (s1_10_link_world_walk / V13)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O38 (s1_10_link_world_walk / op16)` |
| `O64 (s1_10_link_world_walk / V13)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O39 (s1_10_link_world_walk / op17)` |
| `O68 (s1_10_link_world_walk / V17)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O44 (s1_10_link_world_walk / op22)` |
| `O85 (s1_10_link_world_walk / V34)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O44 (s1_10_link_world_walk / op22)` |
| `O69 (s1_10_link_world_walk / V18)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O46 (s1_10_link_world_walk / op24)` |
| `O69 (s1_10_link_world_walk / V18)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O47 (s1_10_link_world_walk / op25)` |
| `O5 (s1_10_link_splice / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O6 (s1_10_link_splice / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O21 (s1_10_link_self_splice / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O15 (s1_10_link_self_splice / op4)` |
| `O52 (s1_10_link_world_walk / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (s1_10_link_world_walk / op2)` |
| `O54 (s1_10_link_world_walk / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (s1_10_link_world_walk / op4)` |
| `O60 (s1_10_link_world_walk / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C2 / `unknown(cfg_path)` | `O35 (s1_10_link_world_walk / op13)` |
| `O62 (s1_10_link_world_walk / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C2 / `unknown(cfg_path)` | `O37 (s1_10_link_world_walk / op15)` |
| `O65 (s1_10_link_world_walk / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C3 / `unknown(cfg_path)` | `O41 (s1_10_link_world_walk / op19)` |
| `O70 (s1_10_link_world_walk / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C4 / `unknown(cfg_path)` | `O49 (s1_10_link_world_walk / op27)` |
| `O18 (s1_10_link_self_splice / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O18 (s1_10_link_self_splice / V2)` |
| `O18 (s1_10_link_self_splice / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O15 (s1_10_link_self_splice / op4)` |
| `O19 (s1_10_link_self_splice / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O19 (s1_10_link_self_splice / V3)` |
| `O19 (s1_10_link_self_splice / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O15 (s1_10_link_self_splice / op4)` |
| `O7 (s1_10_link_splice / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O10 (s1_10_link_splice / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O72 (s1_10_link_world_walk / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (s1_10_link_world_walk / op2)` |
| `O17 (s1_10_link_self_splice / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O13 (s1_10_link_self_splice / op2)` |
| `O17 (s1_10_link_self_splice / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O13 (s1_10_link_self_splice / op2)` |
| `O18 (s1_10_link_self_splice / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C0 / `true` | `O18 (s1_10_link_self_splice / V2)` |
| `O18 (s1_10_link_self_splice / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O15 (s1_10_link_self_splice / op4)` |
| `O19 (s1_10_link_self_splice / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C0 / `true` | `O19 (s1_10_link_self_splice / V3)` |
| `O19 (s1_10_link_self_splice / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O15 (s1_10_link_self_splice / op4)` |
| `O20 (s1_10_link_self_splice / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O12 (s1_10_link_self_splice / op1)` |
| `O20 (s1_10_link_self_splice / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O12 (s1_10_link_self_splice / op1)` |
| `O17 (s1_10_link_self_splice / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C0 / `true` | `O13 (s1_10_link_self_splice / op2)` |
| `O17 (s1_10_link_self_splice / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O13 (s1_10_link_self_splice / op2)` |
| `O20 (s1_10_link_self_splice / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C0 / `true` | `O12 (s1_10_link_self_splice / op1)` |
| `O20 (s1_10_link_self_splice / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C19 / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` | `O12 (s1_10_link_self_splice / op1)` |
| `O10 (s1_10_link_splice / V6)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O10 (s1_10_link_splice / V6)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_10_link_splice / op2)` |
| `O7 (s1_10_link_splice / V3)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O7 (s1_10_link_splice / V3)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O3 (s1_10_link_splice / op4)` |
| `O63 (s1_10_link_world_walk / V12)` | data pointer | unspecified | whole value | lower alternative | none | unknown | C2 / `unknown(cfg_path)` | `O37 (s1_10_link_world_walk / op15)` |
| `O63 (s1_10_link_world_walk / V12)` | data pointer | unspecified | whole value | upper requirement | none | unknown | C2 / `unknown(cfg_path)` | `O37 (s1_10_link_world_walk / op15)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / s1_10_link_splice / G0 +0x0 / 8 bytes / operation s1_10_link_splice O2 / constant address / original guard C0 `true` | field #8 / s1_10_link_self_splice / G11 +0x0 / 8 bytes (delta +0x0, may; constant address; context C24: true) | s1_10_link_self_splice O2 -> s1_10_link_splice O3 | C19 / s1_10_link_self_splice / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` |
| field #1 / local observation / s1_10_link_splice / G1 +0x8 / 8 bytes / operation s1_10_link_splice O4 / constant address / original guard C0 `true` | field #9 / s1_10_link_self_splice / G11 +0x8 / 8 bytes (delta +0x0, may; constant address; context C24: true) | s1_10_link_self_splice O3 -> s1_10_link_splice O6 | C19 / s1_10_link_self_splice / `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | partial | F2 | - | B2 | e4 | `!=` | O78 (64) | O73 (64) | O30 | unknown |
| C2 | 0 | partial | F2 | - | B3 | e6 | `!=` | O80 (32) | O81 (32) | O32 | unknown |
| C3 | 0 | partial | F2 | - | B2 | e4 | `!=` | O78 (64) | O73 (64) | O30 | unknown |
| C3 | 0 | partial | F2 | - | B3 | e6 | `!=` | O80 (32) | O81 (32) | O32 | unknown |
| C3 | 0 | partial | F2 | - | B4 | e8 | `!=` | O63 (64) | O73 (64) | O38 | unknown |
| C4 | 0 | partial | F2 | - | B2 | e3 | `==` | O78 (64) | O73 (64) | O30 | unknown |
| C4 | 0 | partial | F2 | - | B7 | e12 | `!=` | O87 (64) | O73 (64) | O46 | unknown |
| C4 | 1 | partial | F2 | - | B2 | e4 | `!=` | O78 (64) | O73 (64) | O30 | unknown |
| C4 | 1 | partial | F2 | - | B3 | e5 | `==` | O80 (32) | O81 (32) | O32 | unknown |
| C4 | 1 | partial | F2 | - | B7 | e12 | `!=` | O87 (64) | O73 (64) | O46 | unknown |
| C5 | 0 | partial | F2 | O78 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | partial | F2 | O78 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | partial | F2 | O80 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | partial | F2 | O80 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | partial | F2 | O84 | B4 | e7 | `==` | O63 (64) | O73 (64) | O38 | unknown |
| C10 | 0 | partial | F2 | O84 | - | - | No typed atoms | - | - | - | - |
| C11 | 0 | partial | F2 | O85 | B4 | e7 | `==` | O63 (64) | O73 (64) | O38 | unknown |
| C12 | 0 | partial | F2 | O85 | - | - | No typed atoms | - | - | - | - |
| C13 | 0 | partial | F2 | O87 | B2 | e3 | `==` | O78 (64) | O73 (64) | O30 | unknown |
| C14 | 0 | partial | F2 | O87 | B3 | e5 | `==` | O80 (32) | O81 (32) | O32 | unknown |
| C15 | 0 | partial | F2 | O88 | - | - | No typed atoms | - | - | - | - |
| C16 | 0 | partial | F2 | O88 | - | - | No typed atoms | - | - | - | - |
| C17 | 0 | partial | F2 | O89 | B4 | e7 | `==` | O63 (64) | O73 (64) | O38 | unknown |
| C18 | 0 | partial | F2 | O89 | - | - | No typed atoms | - | - | - | - |
| C19 | 0 | yes | F1 | O7 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C24 | C0 | s1_10_link_splice / F0 | `true` |
| C24 | C19 | s1_10_link_self_splice / F1 | `callsite(psm-function-sha256-v1-1600d79d0b33ade3d095e57e8719e85e2be3b608f67fbb76d133110ae7c3f371,op=4) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O5["F0 / V1"]
  O6["F0 / V2"]
  O7["F0 / V3"]
  O8["F0 / V4"]
  O10["F0 / V6"]
  O11["F0 / V7"]
  O17["F1 / V1"]
  O18["F1 / V2"]
  O19["F1 / V3"]
  O20["F1 / V4"]
  O52["F2 / V1"]
  O53["F2 / V2"]
  O54["F2 / V3"]
  O55["F2 / V4"]
  O56["F2 / V5"]
  O57["F2 / V6"]
  O58["F2 / V7"]
  O59["F2 / V8"]
  O60["F2 / V9"]
  O61["F2 / V10"]
  O62["F2 / V11"]
  O63["F2 / V12"]
  O64["F2 / V13"]
  O65["F2 / V14"]
  O66["F2 / V15"]
  O67["F2 / V16"]
  O68["F2 / V17"]
  O69["F2 / V18"]
  O70["F2 / V19"]
  O71["F2 / V20"]
  O72["F2 / V21"]
  O73["F2 / V22"]
  O74["F2 / V23"]
  O75["F2 / V24"]
  O76["F2 / V25"]
  O78["F2 / V27"]
  O80["F2 / V29"]
  O81["F2 / V30"]
  O82["F2 / V31"]
  O84["F2 / V33"]
  O85["F2 / V34"]
  O86["F2 / V35"]
  O87["F2 / V36"]
  O88["F2 / V37"]
  O89["F2 / V38"]
  O7 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O6
  O72 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O52
  O72 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O54
  O78 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O60
  O78 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O62
  O63 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O41| O65
  O87 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O49| O70
  O17 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O14| O19
  O19 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary none| O10
  O20 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O17
  O17 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O18
  O18 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary none| O7
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O6
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O17
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O18
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O14| O19
  O72 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O52
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O52
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O53
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O53
  O72 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O54
  O75 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O54
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O55
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O55
  O53 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27| O56
  O76 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O28| O57
  O78 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O30| O58
  O73 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O30| O58
  O80 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O59
  O81 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O59
  O78 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O60
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O60
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O61
  O60 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O61
  O78 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O62
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O62
  O74 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O63
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O63
  O63 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O64
  O73 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O64
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O65
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O65
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O66
  O65 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O66
  O84 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O43| O67
  O85 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O44| O68
  O85 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O44| O68
  O86 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O44| O68
  O87 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O46| O69
  O73 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O46| O69
  O87 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O70
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O70
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O49| O71
  O70 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O49| O71
  O56 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c5 / boundary O78| O78
  O67 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c6 / boundary O78| O78
  O57 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c7 / boundary O80| O80
  O68 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c8 / boundary O80| O80
  O63 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c9 / boundary O84| O84
  O63 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c10 / boundary O84| O84
  O80 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c11 / boundary O85| O85
  O80 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c12 / boundary O85| O85
  O88 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c13 / boundary O87| O87
  O88 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c14 / boundary O87| O87
  O55 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c15 / boundary O88| O88
  O89 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c16 / boundary O88| O88
  O88 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c17 / boundary O89| O89
  O88 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c18 / boundary O89| O89
  O18 -.->|call argument / call argument transfer / 0..64 to 0..64 / c19 / boundary O15| O7
  O18 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c19 / boundary O15| O7
  O19 -.->|call argument / call argument transfer / 0..64 to 0..64 / c19 / boundary O15| O10
  O19 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c19 / boundary O15| O10
  O17 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O14| O19
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary none| O10
  O20 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O12| O17
  O17 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O13| O18
  O18 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary none| O7
  O18 -.->|same object / call argument transfer / 0..64 to 0..64 / c19 / boundary O15| O7
  O19 -.->|same object / call argument transfer / 0..64 to 0..64 / c19 / boundary O15| O10
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O6
  O72 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O54
  O7 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O6
  O72 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O52
  O72 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O54
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O6
  O72 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O54
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O7 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +0 bytes | address calculation | O72 | unspecified | O52 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +8 bytes | address calculation | O72 | unspecified | O54 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +16 bytes | address calculation | O78 | unspecified | O60 | unspecified | 2 | `unknown(cfg_path)` | unknown | 35 |
| address expression / delta +0 bytes | address calculation | O78 | unspecified | O62 | unspecified | 2 | `unknown(cfg_path)` | unknown | 37 |
| address expression / delta +16 bytes | address calculation | O63 | unspecified | O65 | unspecified | 3 | `unknown(cfg_path)` | unknown | 41 |
| address expression / delta +16 bytes | address calculation | O87 | unspecified | O70 | unspecified | 4 | `unknown(cfg_path)` | unknown | 49 |
| exact bits | exact identity | O17 | [0,64) | O19 | [0,64) | - | `true` | may | 14 |
| exact bits | exact identity | O19 | [0,64) | O10 | [0,64) | - | `true` | may | - |
| exact bits | exact identity | O20 | [0,64) | O17 | [0,64) | - | `true` | may | 12 |
| exact bits | exact identity | O17 | [0,64) | O18 | [0,64) | - | `true` | may | 13 |
| exact bits | exact identity | O18 | [0,64) | O7 | [0,64) | - | `true` | may | - |
| computed dependency | address calculation | O7 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O20 | [0,64) | O17 | [0,64) | - | `true` | must | 12 |
| exact bits | exact identity | O17 | [0,64) | O18 | [0,64) | - | `true` | must | 13 |
| exact bits | exact identity | O17 | [0,64) | O19 | [0,64) | - | `true` | must | 14 |
| computed dependency | address calculation | O72 | unspecified | O52 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O73 | unspecified | O52 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O74 | unspecified | O53 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O52 | unspecified | O53 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O72 | unspecified | O54 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O75 | unspecified | O54 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O74 | unspecified | O55 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O54 | unspecified | O55 | unspecified | - | `true` | may | 26 |
| exact bits | exact identity | O53 | [0,64) | O56 | [0,64) | - | `true` | must | 27 |
| exact bits | exact identity | O76 | [0,32) | O57 | [0,32) | - | `true` | must | 28 |
| computed dependency | computed | O78 | unspecified | O58 | unspecified | - | `true` | may | 30 |
| computed dependency | computed | O73 | unspecified | O58 | unspecified | - | `true` | may | 30 |
| computed dependency | computed | O80 | unspecified | O59 | unspecified | - | `true` | may | 32 |
| computed dependency | computed | O81 | unspecified | O59 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O78 | unspecified | O60 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O82 | unspecified | O60 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O74 | unspecified | O61 | unspecified | - | `true` | may | 35 |
| computed dependency | memory load | O60 | unspecified | O61 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O78 | unspecified | O62 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O73 | unspecified | O62 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O74 | unspecified | O63 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O62 | unspecified | O63 | unspecified | - | `true` | may | 37 |
| computed dependency | computed | O63 | unspecified | O64 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O73 | unspecified | O64 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O63 | unspecified | O65 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O82 | unspecified | O65 | unspecified | - | `true` | may | 40 |
| computed dependency | memory load | O74 | unspecified | O66 | unspecified | - | `true` | may | 41 |
| computed dependency | memory load | O65 | unspecified | O66 | unspecified | - | `true` | may | 41 |
| exact bits | exact identity | O84 | [0,64) | O67 | [0,64) | - | `true` | must | 43 |
| computed dependency | computed | O85 | unspecified | O68 | unspecified | - | `true` | may | 44 |
| semantic quantity | computed | O85 | unspecified | O68 | unspecified | - | `true` | hypothesis | 44 |
| computed dependency | computed | O86 | unspecified | O68 | unspecified | - | `true` | may | 44 |
| computed dependency | computed | O87 | unspecified | O69 | unspecified | - | `true` | may | 46 |
| computed dependency | computed | O73 | unspecified | O69 | unspecified | - | `true` | may | 46 |
| computed dependency | address calculation | O87 | unspecified | O70 | unspecified | - | `true` | may | 48 |
| computed dependency | address calculation | O82 | unspecified | O70 | unspecified | - | `true` | may | 48 |
| computed dependency | memory load | O74 | unspecified | O71 | unspecified | - | `true` | may | 49 |
| computed dependency | memory load | O70 | unspecified | O71 | unspecified | - | `true` | may | 49 |
| PHI alternative | PHI alternative | O56 | unspecified | O78 | unspecified | 5 | `true` | may | 78 |
| PHI alternative | PHI alternative | O67 | unspecified | O78 | unspecified | 6 | `true` | may | 78 |
| PHI alternative | PHI alternative | O57 | unspecified | O80 | unspecified | 7 | `true` | may | 80 |
| PHI alternative | PHI alternative | O68 | unspecified | O80 | unspecified | 8 | `true` | may | 80 |
| PHI alternative | PHI alternative | O63 | unspecified | O84 | unspecified | 9 | `value:v12[unique:slot10:8] == const:0:8` | may | 84 |
| PHI alternative | PHI alternative | O63 | unspecified | O84 | unspecified | 10 | `true` | may | 84 |
| PHI alternative | PHI alternative | O80 | unspecified | O85 | unspecified | 11 | `value:v12[unique:slot10:8] == const:0:8` | may | 85 |
| PHI alternative | PHI alternative | O80 | unspecified | O85 | unspecified | 12 | `true` | may | 85 |
| PHI alternative | PHI alternative | O88 | unspecified | O87 | unspecified | 13 | `value:v27[register:64:8] == const:0:8` | may | 87 |
| PHI alternative | PHI alternative | O88 | unspecified | O87 | unspecified | 14 | `value:v29[unique:slot4:4] == const:64:4` | may | 87 |
| PHI alternative | PHI alternative | O55 | unspecified | O88 | unspecified | 15 | `true` | may | 88 |
| PHI alternative | PHI alternative | O89 | unspecified | O88 | unspecified | 16 | `true` | may | 88 |
| PHI alternative | PHI alternative | O88 | unspecified | O89 | unspecified | 17 | `value:v12[unique:slot10:8] == const:0:8` | may | 89 |
| PHI alternative | PHI alternative | O88 | unspecified | O89 | unspecified | 18 | `true` | may | 89 |
| call argument | call argument transfer | O18 | [0,64) | O7 | [0,64) | 19 | `true` | may | 15 |
| exact bits | call argument transfer | O18 | [0,64) | O7 | [0,64) | 19 | `true` | may | 15 |
| call argument | call argument transfer | O19 | [0,64) | O10 | [0,64) | 19 | `true` | may | 15 |
| exact bits | call argument transfer | O19 | [0,64) | O10 | [0,64) | 19 | `true` | may | 15 |
| same object | exact identity | O17 | [0,64) | O19 | [0,64) | - | `true` | may | 14 |
| same object | exact identity | O19 | [0,64) | O10 | [0,64) | - | `true` | may | - |
| same object | exact identity | O20 | [0,64) | O17 | [0,64) | - | `true` | may | 12 |
| same object | exact identity | O17 | [0,64) | O18 | [0,64) | - | `true` | may | 13 |
| same object | exact identity | O18 | [0,64) | O7 | [0,64) | - | `true` | may | - |
| same object | call argument transfer | O18 | [0,64) | O7 | [0,64) | 19 | `true` | may | 15 |
| same object | call argument transfer | O19 | [0,64) | O10 | [0,64) | 19 | `true` | may | 15 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O72 | unspecified | O54 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +0 bytes | address calculation | O7 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +0 bytes | address calculation | O72 | unspecified | O52 | unspecified | 1 | `true` | must | 23 |
| address expression / delta +8 bytes | address calculation | O72 | unspecified | O54 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +8 bytes | address calculation | O72 | unspecified | O54 | unspecified | 1 | `true` | must | 25 |

## Independent machine oracle

### MUST

- World head and last are pointer slots at +0x00 and +0x08; Link next and value are observed at +0x00 and +0x10. The nested next->value read is dominated by next != null, and the loop is bounded at 64 visits.
- The loop's next LOAD is an exact back-edge PHI alternative; a separate null-guarded next->value read proves that the loaded pointer reaches a pointee view distinct from the pointer slot's owner.
- The self-splice resolver binds both callee argument positions to bit-identical caller values at its one callsite; the generic Link layout remains only a candidate shape.

### MAY

- A reusable recursive Link layout candidate is compatible with repeated next-pointer observations.

### MUST NOT

- The linked node, its next pointee, and the World containing head/last are one proven runtime object.
- The splice function's two formal pointers are globally equal or disjoint independent of invocation.
- The static loop body is duplicated into one semantic object group per dynamic iteration.

## Unresolved frontiers

- **field_guard_unresolved** at `s1_10_link_world_walk/O13` / G3 / context C2: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **field_guard_unresolved** at `s1_10_link_world_walk/O15` / G3 / context C2: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **field_guard_unresolved** at `s1_10_link_world_walk/O19` / G4 / context C3: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **field_guard_unresolved** at `s1_10_link_world_walk/O27` / G5 / context C4: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **no_caller_for_implicit_entry** at `s1_10_link_splice/O2`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `s1_10_link_splice/O4`: Backward transparent value flow could not reach a complete source for the stored value.
- **unclassified_local_discriminator_guard** at `s1_10_link_world_walk/V27` / G3: Same-object discriminator and caller-context analysis returned an open frontier.
