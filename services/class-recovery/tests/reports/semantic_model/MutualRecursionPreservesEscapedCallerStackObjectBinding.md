# MutualRecursionPreservesEscapedCallerStackObjectBinding

The caller passes an exact stack-local object into function A. A calls B after decrementing depth; B calls A with the same pointer. The A base case writes object+8 while both functions write a same-offset local relative to their own RSP. Check that the original caller object remains bound through the mutual cycle, the concrete write retains all callsite provenance, and the unresolved recursive frontier stays explicit.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `mutual-recursive-stack-object-binding-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 23 / 39 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 1 |
| Call input / return queries | 6 / 1 |
| Relations / fields / type uses / frontiers | 81 / 6 / 93 / 4 |
| Source instructions / exact encodings / observed bytes | 23 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `mutual_stack_writer_A` | 0 / 10 | 0 B | partial | `unavailable` | 0 |
| `mutual_stack_object_owner` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `mutual_stack_writer_B` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `mutual_stack_writer_A` at `ram:0xa22000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `mutual_stack_object_owner` at `ram:0xa21f00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `mutual_stack_writer_B` at `ram:0xa22100` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function mutual_stack_object_owner

Entry: `ram:0xa21f00`; graph revision: 1; operations: 9; values: 15.

### Independent source-model oracle

```c
unsigned int mutual_stack_object_owner(void) {
    unsigned char local_object[0x20];
    mutual_stack_writer_A(local_object, 2);
    return *(unsigned int *)(local_object + 8);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21f00 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21f01 | 0 | INT_ADD | unique:0xa22000:8 | register:0x20:8, const:0x18:8 |
| ram:0xa21f02 | 0 | COPY | register:0x8:8 | unique:0xa22000:8 |
| ram:0xa21f03 | 0 | COPY | register:0x10:8 | const:0x2:8 |
| ram:0xa21f04 | 0 | CALL | - | const:0xa22000:8, register:0x8:8, register:0x10:8 |
| ram:0xa21f05 | 0 | INT_ADD | unique:0xa22008:8 | unique:0xa22000:8, const:0x8:8 |
| ram:0xa21f06 | 0 | LOAD | unique:0xa22010:4 | const:0x1:8, unique:0xa22008:8 |
| ram:0xa21f07 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21f08 | 0 | RETURN | - | unique:0xa22010:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 7 | 4 bytes | read | -24 | yes |

## Function mutual_stack_writer_A

Entry: `ram:0xa22000`; graph revision: 2; operations: 10; values: 15.

### Independent source-model oracle

```c
void mutual_stack_writer_A(unsigned char *object, unsigned int depth) {
    if (depth == 0) {
        unsigned int activation_local = 0xe1; // A RSP - 0x18
        (void)activation_local;
        *(unsigned int *)(object + 8) = 0x5a;
        return;
    }
    mutual_stack_writer_B(object, depth - 1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa22000 | 0 | INT_EQUAL | unique:0xa22100:1 | register:0x10:8, const:0x0:8 |
| ram:0xa22001 | 0 | CBRANCH | - | const:0xa22020:8, unique:0xa22100:1 |
| ram:0xa22002 | 0 | INT_SUB | unique:0xa22108:8 | register:0x10:8, const:0x1:8 |
| ram:0xa22003 | 0 | CALL | - | const:0xa22100:8, register:0x8:8, unique:0xa22108:8 |
| ram:0xa22004 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa22020 | 0 | INT_SUB | unique:0xa22110:8 | register:0x20:8, const:0x18:8 |
| ram:0xa22021 | 0 | STORE | - | const:0x1:8, unique:0xa22110:8, const:0xe1:4 |
| ram:0xa22022 | 0 | INT_ADD | unique:0xa22118:8 | register:0x8:8, const:0x8:8 |
| ram:0xa22023 | 0 | STORE | - | const:0x1:8, unique:0xa22118:8, const:0x5a:4 |
| ram:0xa22024 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  B_F1_4["block 4"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_4
  B_F1_1 -->|e3 / guarded| B_F1_2
  B_F1_2 -->|e4 / unconditional| B_F1_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `register:16:8 == const:0:8` | no |
| 3 | 1 | 2 | `register:16:8 != const:0:8` | no |
| 4 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 7 | 4 bytes | write | -24 | yes |
| 2 | 9 | 4 bytes | write | 8 | yes |

## Function mutual_stack_writer_B

Entry: `ram:0xa22100`; graph revision: 3; operations: 4; values: 9.

### Independent source-model oracle

```c
void mutual_stack_writer_B(unsigned char *object, unsigned int depth) {
    unsigned int activation_local = 0xe2; // B RSP - 0x18
    (void)activation_local;
    mutual_stack_writer_A(object, depth);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa22100 | 0 | INT_SUB | unique:0xa22200:8 | register:0x20:8, const:0x18:8 |
| ram:0xa22101 | 0 | STORE | - | const:0x1:8, unique:0xa22200:8, const:0xe2:4 |
| ram:0xa22102 | 0 | CALL | - | const:0xa22000:8, register:0x8:8, register:0x10:8 |
| ram:0xa22103 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | -24 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O36 (F1/V3), O37 (F1/V4) |
| 1 | O38 (F1/V5), O45 (F1/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O14 | `integer.constant.quantity_update.v1` |
| 1 | O34, O41 | `integer.constant.quantity_update.v1` |
| 2 | O36, O37 | `copy.same-width.bits.v1` |
| 3 | O38, O45 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:0:8)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:0:8)` | must | machine observation |
| G2 | -24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:0:8)` | may | prior row #1 / original machine field #1 / source guard context C0 `(true && register:16:8 == const:0:8)` via call O5 / actual O4 / delta -32 |
| G3 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G12 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:0:8)` | may | prior row #1 / original machine field #1 / source guard context C0 `(true && register:16:8 == const:0:8)` via call O3 / actual O7 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G3 | 1 | no | -0x18/4B / W | F0, F3 |
| S1 | G1, G12 | 1 | yes | +0x8/4B / W | F1, F5 |
| S2 | G2 | 1 | yes | -0x18/4B / RW | F2, F4 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | stack frame activation | - | F0 / mutual_stack_writer_A | must |
| G1 | unknown origin | - | - | unknown |
| G2 | stack frame activation | - | F1 / mutual_stack_object_owner | must |
| G3 | stack frame activation | - | F2 / mutual_stack_writer_B | must |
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

## Recursive stack activation uncertainty

A function-relative stack view in a recursive call component does not identify one runtime frame. Its observed fields remain useful layout evidence, but equal relative offsets across accesses do not prove exact alias or disjointness without an activation identity.

| Object view | Function scope | Observed fields | Alias certainty |
|---:|---|---:|---|
| G0 | F0 / mutual_stack_writer_A | 1 | MAY / activation unresolved |
| G3 | F2 / mutual_stack_writer_B | 1 | MAY / activation unresolved |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G2 | -0x18 / 4 bytes | `O31 (mutual_stack_object_owner / op7)` | partial alternatives | `O8 (mutual_stack_writer_A / op9)` = `O24 (mutual_stack_writer_A / V15)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x5a`) / may / guard `target(mutual_stack_writer_A@ram:10625024) && ((true && register:16:8 != const:0:8) && (target(mutual_stack_writer_B@ram:10625280) && target(mutual_stack_writer_A@ram:10625024) && register:16:8 == const:0:8 && register:16:8 != const:0:8))`<br>`O8 (mutual_stack_writer_A / op9)` = `O24 (mutual_stack_writer_A / V15)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x5a`) / may / guard `target(mutual_stack_writer_A@ram:10625024) && (true && register:16:8 == const:0:8)` | C1 / `true` | no |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O31 (mutual_stack_object_owner / op7)` | `O8 (mutual_stack_writer_A / op9)` | `O29 (mutual_stack_object_owner / op5)` | `true` | C18 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R34: `O37 (mutual_stack_object_owner / V4)` &rarr; `O19 (mutual_stack_writer_A / V10)` / may | yes | yes |
| `O31 (mutual_stack_object_owner / op7)` | `O8 (mutual_stack_writer_A / op9)` | `O3 (mutual_stack_writer_A / op4)` | `(true && register:16:8 != const:0:8)` | C19 / `callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (true)` | - | memory base `register:0x8:8` +0x8 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R30: `O19 (mutual_stack_writer_A / V10)` &rarr; `O59 (mutual_stack_writer_B / V7)` / may | yes | yes |
| `O31 (mutual_stack_object_owner / op7)` | `O8 (mutual_stack_writer_A / op9)` | `O51 (mutual_stack_writer_B / op3)` | `true` | C20 / `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` | - | memory base `register:0x8:8` +0x8 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R42: `O59 (mutual_stack_writer_B / V7)` &rarr; `O19 (mutual_stack_writer_A / V10)` / may | yes | yes |
| `O31 (mutual_stack_object_owner / op7)` | `O8 (mutual_stack_writer_A / op9)` | `O29 (mutual_stack_object_owner / op5)` | `true` | C18 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R34: `O37 (mutual_stack_object_owner / V4)` &rarr; `O19 (mutual_stack_writer_A / V10)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O20 (mutual_stack_writer_A / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (mutual_stack_writer_A / op7)` |
| `O20 (mutual_stack_writer_A / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (mutual_stack_writer_A / op7)` |
| `O12 (mutual_stack_writer_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (mutual_stack_writer_A / op7)` |
| `O12 (mutual_stack_writer_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (mutual_stack_writer_A / op7)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O8 (mutual_stack_writer_A / op9)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O8 (mutual_stack_writer_A / op9)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O8 (mutual_stack_writer_A / op9)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O8 (mutual_stack_writer_A / op9)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O39 (mutual_stack_object_owner / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O39 (mutual_stack_object_owner / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O54 (mutual_stack_writer_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O50 (mutual_stack_writer_B / op2)` |
| `O54 (mutual_stack_writer_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O50 (mutual_stack_writer_B / op2)` |
| `O53 (mutual_stack_writer_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O50 (mutual_stack_writer_B / op2)` |
| `O53 (mutual_stack_writer_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O50 (mutual_stack_writer_B / op2)` |
| `O10 (mutual_stack_writer_A / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O0 (mutual_stack_writer_A / op1)` |
| `O14 (mutual_stack_writer_A / V5)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O0 (mutual_stack_writer_A / op1)` |
| `O10 (mutual_stack_writer_A / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O1 (mutual_stack_writer_A / op2)` |
| `O11 (mutual_stack_writer_A / V2)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O2 (mutual_stack_writer_A / op3)` |
| `O14 (mutual_stack_writer_A / V5)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O2 (mutual_stack_writer_A / op3)` |
| `O41 (mutual_stack_object_owner / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O32 (mutual_stack_object_owner / op8)` |
| `O34 (mutual_stack_object_owner / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O32 (mutual_stack_object_owner / op8)` |
| `O12 (mutual_stack_writer_A / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (mutual_stack_writer_A / op7)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `(true && register:16:8 == const:0:8)` | `O8 (mutual_stack_writer_A / op9)` |
| `O18 (mutual_stack_writer_A / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O3 (mutual_stack_writer_A / op4)` |
| `O39 (mutual_stack_object_owner / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O46 (mutual_stack_object_owner / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O29 (mutual_stack_object_owner / op5)` |
| `O53 (mutual_stack_writer_B / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O50 (mutual_stack_writer_B / op2)` |
| `O58 (mutual_stack_writer_B / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O51 (mutual_stack_writer_B / op3)` |
| `O59 (mutual_stack_writer_B / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)` | `O3 (mutual_stack_writer_A / op4)` |
| `O37 (mutual_stack_object_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O59 (mutual_stack_writer_B / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` | `O51 (mutual_stack_writer_B / op3)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O20 (mutual_stack_writer_A / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (mutual_stack_writer_A / op7)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `(true && register:16:8 == const:0:8)` | `O8 (mutual_stack_writer_A / op9)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O54 (mutual_stack_writer_B / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O50 (mutual_stack_writer_B / op2)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` | `O51 (mutual_stack_writer_B / op3)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O27 (mutual_stack_object_owner / op3)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)` | `O3 (mutual_stack_writer_A / op4)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O34 (mutual_stack_object_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (target(mutual_stack_writer_A@ram:10625024) && true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O37 (mutual_stack_object_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O59 (mutual_stack_writer_B / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` | `O51 (mutual_stack_writer_B / op3)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `(true && register:16:8 == const:0:8)` | `O8 (mutual_stack_writer_A / op9)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O37 (mutual_stack_object_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O27 (mutual_stack_object_owner / op3)` |
| `O39 (mutual_stack_object_owner / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O37 (mutual_stack_object_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O27 (mutual_stack_object_owner / op3)` |
| `O37 (mutual_stack_object_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O27 (mutual_stack_object_owner / op3)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O27 (mutual_stack_object_owner / op3)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)` | `O3 (mutual_stack_writer_A / op4)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |
| `O42 (mutual_stack_object_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O38 (mutual_stack_object_owner / V5)` | integer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O60 (mutual_stack_writer_B / V8)` | integer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` | `O51 (mutual_stack_writer_B / op3)` |
| `O35 (mutual_stack_object_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (target(mutual_stack_writer_A@ram:10625024) && true)` | `O29 (mutual_stack_object_owner / op5)` |
| `O45 (mutual_stack_object_owner / V12)` | integer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O28 (mutual_stack_object_owner / op4)` |
| `O14 (mutual_stack_writer_A / V5)` | integer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)` | `O3 (mutual_stack_writer_A / op4)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `(true && register:16:8 == const:0:8)` | `O7 (mutual_stack_writer_A / op8)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `(callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `(callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C11 / `(callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `(true && register:16:8 == const:0:8)` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9 / `(callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `(callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C11 / `(callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C8 / `(true && register:16:8 == const:0:8)` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C9 / `(callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C10 / `(callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O19 (mutual_stack_writer_A / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C11 / `(callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)) && ((true && register:16:8 == const:0:8))` | `O7 (mutual_stack_writer_A / op8)` |
| `O36 (mutual_stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O30 (mutual_stack_object_owner / op6)` |
| `O13 (mutual_stack_writer_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `(true && register:16:8 == const:0:8)` | `O7 (mutual_stack_writer_A / op8)` |
| `O39 (mutual_stack_object_owner / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | `O30 (mutual_stack_object_owner / op6)` |
| `O41 (mutual_stack_object_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (target(mutual_stack_writer_A@ram:10625024) && true)` | `O32 (mutual_stack_object_owner / op8)` |
| `O35 (mutual_stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O31 (mutual_stack_object_owner / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / mutual_stack_writer_A / G1 +0x8 / 4 bytes / operation mutual_stack_writer_A O9 / constant address / original guard C0 `(true && register:16:8 == const:0:8)` | field #4 / mutual_stack_object_owner / G2 -0x18 / 4 bytes (delta -0x20, may; constant address; context C16: (true && register:16:8 == const:0:8)) | mutual_stack_object_owner O4 -> mutual_stack_writer_A O10 | C4 / mutual_stack_object_owner / `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` |
| field #1 / local observation / mutual_stack_writer_A / G1 +0x8 / 4 bytes / operation mutual_stack_writer_A O9 / constant address / original guard C0 `(true && register:16:8 == const:0:8)` | field #5 / mutual_stack_writer_B / G12 +0x8 / 4 bytes (delta +0x0, may; constant address; context C17: (true && register:16:8 == const:0:8)) | mutual_stack_writer_B O7 -> mutual_stack_writer_A O10 | C6 / mutual_stack_writer_B / `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` |
| field #5 / immediate parent #1 / mutual_stack_writer_B / G12 +0x8 / 4 bytes / operation mutual_stack_writer_A O9 / constant address / original guard C0 `(true && register:16:8 == const:0:8)` | — | mutual_stack_writer_A O10 -> mutual_stack_writer_B O7 | C3 / mutual_stack_writer_A / `callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (64) | O15 (64) | O0 | may |
| C3 | 0 | yes | F0 | O14 | B1 | e3 | `!=` | O14 (64) | O15 (64) | O0 | may |
| C4 | 0 | yes | F1 | O19 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O34 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F2 | O19 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (64) | O15 (64) | O0 | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (64) | O15 (64) | O0 | may |
| C9 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (64) | O15 (64) | O0 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (64) | O15 (64) | O0 | may |
| C18 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |
| C19 | 0 | yes | F0 | O14 | B1 | e3 | `!=` | O14 (64) | O15 (64) | O0 | may |
| C20 | 0 | yes | F2 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C4 | mutual_stack_object_owner / F1 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` |
| C10 | C7 | mutual_stack_writer_A / F0 | `(true && register:16:8 == const:0:8)` |
| C11 | C6 | mutual_stack_writer_B / F2 | `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` |
| C11 | C7 | mutual_stack_writer_A / F0 | `(true && register:16:8 == const:0:8)` |
| C16 | C0 | mutual_stack_writer_A / F0 | `(true && register:16:8 == const:0:8)` |
| C16 | C4 | mutual_stack_object_owner / F1 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` |
| C17 | C0 | mutual_stack_writer_A / F0 | `(true && register:16:8 == const:0:8)` |
| C17 | C6 | mutual_stack_writer_B / F2 | `callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)` |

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
  O19["F0 / V10"]
  O20["F0 / V11"]
  O21["F0 / V12"]
  O23["F0 / V14"]
  O34["F1 / V1"]
  O35["F1 / V2"]
  O36["F1 / V3"]
  O37["F1 / V4"]
  O38["F1 / V5"]
  O39["F1 / V6"]
  O40["F1 / V7"]
  O41["F1 / V8"]
  O42["F1 / V9"]
  O43["F1 / V10"]
  O44["F1 / V11"]
  O45["F1 / V12"]
  O47["F1 / V14"]
  O48["F1 / V15"]
  O53["F2 / V1"]
  O54["F2 / V2"]
  O55["F2 / V3"]
  O59["F2 / V7"]
  O60["F2 / V8"]
  O20 -->|address expression / delta -24 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O12
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O13
  O42 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O35
  O35 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O36
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O39
  O54 -->|address expression / delta -24 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O53
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O10
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O10
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O11
  O14 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O2| O11
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O11
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O12
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O12
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O13
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O13
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O35
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O35
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O36
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O36
  O36 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27| O37
  O45 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O28| O38
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O39
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O39
  O48 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O40
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O40
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O41
  O34 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O32| O41
  O43 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O41
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O53
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O53
  O19 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O3| O59
  O19 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O3| O59
  O14 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O3| O60
  O14 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O3| O60
  O37 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O29| O19
  O37 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O29| O19
  O42 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c4 / boundary O29| O35
  O35 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O29| O36
  O38 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O29| O14
  O38 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O29| O14
  O35 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O29| O34
  O35 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O29| O34
  O59 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O51| O19
  O59 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O51| O19
  O60 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O51| O14
  O60 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O51| O14
  O36 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O27| O37
  O19 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O3| O59
  O37 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O29| O19
  O35 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O29| O34
  O59 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O51| O19
  O12 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O20
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O13
  O35 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O42
  O35 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O36
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O31| O39
  O53 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O54
  O35 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O29| O42
  O35 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O29| O36
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O7| O13
  O19 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O7| O13
  O19 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O7| O13
  O19 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O7| O13
  O42 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O35
  O42 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O35
  O35 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O36
  O35 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O26| O36
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O39
  O36 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O30| O39
  O34 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O32| O41
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O7| O13
  O19 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O7| O13
  O19 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O7| O13
  O19 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O7| O13
  O35 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O42
  O35 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O42
  O35 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O36
  O35 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O26| O36
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O39
  O36 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O30| O39
  O34 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O32| O41
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -24 bytes | address calculation | O20 | unspecified | O12 | unspecified | 0 | `(true && register:16:8 == const:0:8)` | must | 6 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `(true && register:16:8 == const:0:8)` | must | 8 |
| address expression / delta -56 bytes | address calculation | O42 | unspecified | O35 | unspecified | 1 | `true` | must | 31 |
| address expression / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 1 | `true` | must | 31 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O39 | unspecified | 1 | `true` | must | 31 |
| address expression / delta -24 bytes | address calculation | O54 | unspecified | O53 | unspecified | 2 | `true` | must | 50 |
| computed dependency | computed | O14 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O15 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O14 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| semantic quantity | computed | O14 | unspecified | O11 | unspecified | - | `true` | hypothesis | 2 |
| computed dependency | computed | O17 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O20 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O21 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O19 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O23 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O42 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O43 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O35 | unspecified | O36 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O44 | unspecified | O36 | unspecified | - | `true` | may | 26 |
| exact bits | exact identity | O36 | [0,64) | O37 | [0,64) | - | `true` | must | 27 |
| exact bits | exact identity | O45 | [0,64) | O38 | [0,64) | - | `true` | must | 28 |
| computed dependency | address calculation | O36 | unspecified | O39 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O47 | unspecified | O39 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O48 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| computed dependency | memory load | O39 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| computed dependency | computed | O34 | unspecified | O41 | unspecified | - | `true` | may | 32 |
| semantic quantity | computed | O34 | unspecified | O41 | unspecified | - | `true` | hypothesis | 32 |
| computed dependency | computed | O43 | unspecified | O41 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O54 | unspecified | O53 | unspecified | - | `true` | may | 49 |
| computed dependency | address calculation | O55 | unspecified | O53 | unspecified | - | `true` | may | 49 |
| call argument | call argument transfer | O19 | [0,64) | O59 | [0,64) | 3 | `register:16:8 != const:0:8` | may | 3 |
| exact bits | call argument transfer | O19 | [0,64) | O59 | [0,64) | 3 | `register:16:8 != const:0:8` | may | 3 |
| call argument | call argument transfer | O14 | [0,64) | O60 | [0,64) | 3 | `register:16:8 != const:0:8` | may | 3 |
| exact bits | call argument transfer | O14 | [0,64) | O60 | [0,64) | 3 | `register:16:8 != const:0:8` | may | 3 |
| call argument | call argument transfer | O37 | [0,64) | O19 | [0,64) | 4 | `true` | may | 29 |
| exact bits | call argument transfer | O37 | [0,64) | O19 | [0,64) | 4 | `true` | may | 29 |
| address expression / delta -56 bytes | address calculation | O42 | unspecified | O35 | unspecified | 4 | `true` | may | 29 |
| address expression / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 4 | `true` | may | 29 |
| call argument | call argument transfer | O38 | [0,64) | O14 | [0,64) | 4 | `true` | may | 29 |
| exact bits | call argument transfer | O38 | [0,64) | O14 | [0,64) | 4 | `true` | may | 29 |
| call return | call return transfer | O35 | [0,64) | O34 | [0,64) | 5 | `target(mutual_stack_writer_A@ram:10625024) && true` | may | 29 |
| exact bits | call return transfer | O35 | [0,64) | O34 | [0,64) | 5 | `target(mutual_stack_writer_A@ram:10625024) && true` | may | 29 |
| call argument | call argument transfer | O59 | [0,64) | O19 | [0,64) | 6 | `true` | may | 51 |
| exact bits | call argument transfer | O59 | [0,64) | O19 | [0,64) | 6 | `true` | may | 51 |
| call argument | call argument transfer | O60 | [0,64) | O14 | [0,64) | 6 | `true` | may | 51 |
| exact bits | call argument transfer | O60 | [0,64) | O14 | [0,64) | 6 | `true` | may | 51 |
| same object | exact identity | O36 | [0,64) | O37 | [0,64) | - | `true` | must | 27 |
| same object | call argument transfer | O19 | [0,64) | O59 | [0,64) | 3 | `register:16:8 != const:0:8` | may | 3 |
| same object | call argument transfer | O37 | [0,64) | O19 | [0,64) | 4 | `true` | may | 29 |
| same object | call return transfer | O35 | [0,64) | O34 | [0,64) | 5 | `target(mutual_stack_writer_A@ram:10625024) && true` | may | 29 |
| same object | call argument transfer | O59 | [0,64) | O19 | [0,64) | 6 | `true` | may | 51 |
| subobject / delta +24 bytes | address calculation | O12 | unspecified | O20 | unspecified | 0 | `(true && register:16:8 == const:0:8)` | must | 6 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `(true && register:16:8 == const:0:8)` | must | 8 |
| subobject / delta +56 bytes | address calculation | O35 | unspecified | O42 | unspecified | 1 | `true` | must | 31 |
| subobject / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 1 | `true` | must | 31 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O39 | unspecified | 1 | `true` | must | 31 |
| subobject / delta +24 bytes | address calculation | O53 | unspecified | O54 | unspecified | 2 | `true` | must | 50 |
| subobject / delta +56 bytes | address calculation | O35 | unspecified | O42 | unspecified | 4 | `true` | may | 29 |
| subobject / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 4 | `true` | may | 29 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 8 | `(true && register:16:8 == const:0:8)` | must | 7 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 9 | `(callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | may | 7 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 10 | `(callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | may | 7 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 11 | `(callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)) && ((true && register:16:8 == const:0:8))` | may | 7 |
| address expression / delta -56 bytes | address calculation | O42 | unspecified | O35 | unspecified | 1 | `true` | must | 25 |
| address expression / delta -56 bytes | address calculation | O42 | unspecified | O35 | unspecified | 4 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | may | 25 |
| address expression / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 4 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | may | 26 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O39 | unspecified | 1 | `true` | must | 30 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O39 | unspecified | 4 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | may | 30 |
| address expression / delta +56 bytes | address calculation | O34 | unspecified | O41 | unspecified | 5 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (target(mutual_stack_writer_A@ram:10625024) && true)` | may | 32 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 8 | `(true && register:16:8 == const:0:8)` | must | 7 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 9 | `(callsite(psm-function-sha256-v1-138b1b4f2a9a88a7f34fd8bd93b8e27e46a8361866ee2a3a61fa44a5eaa90c65,op=4) && (register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | may | 7 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 10 | `(callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | may | 7 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 11 | `(callsite(psm-function-sha256-v1-cefb8df689753cd32eb27b12e9e2135f74950ae748ecd06f03716a410e0e3787,op=3) && (true)) && ((true && register:16:8 == const:0:8))` | may | 7 |
| subobject / delta +56 bytes | address calculation | O35 | unspecified | O42 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +56 bytes | address calculation | O35 | unspecified | O42 | unspecified | 4 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | may | 25 |
| subobject / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 1 | `true` | must | 26 |
| subobject / delta +24 bytes | address calculation | O35 | unspecified | O36 | unspecified | 4 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | may | 26 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O39 | unspecified | 1 | `true` | must | 30 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O39 | unspecified | 4 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (true)` | may | 30 |
| subobject / delta +56 bytes | address calculation | O34 | unspecified | O41 | unspecified | 5 | `callsite(psm-function-sha256-v1-926cf75d83d4353e8a30149f9d1431b9af1bdc496d2f428331341dc29ee87b79,op=5) && (target(mutual_stack_writer_A@ram:10625024) && true)` | may | 32 |

## Independent machine oracle

### MUST

- The caller LOAD retains an exact stack-owned object coordinate.
- The A base-case STORE is reachable through the caller -> A -> B -> A call cycle.
- A's and B's RSP-relative local STOREs are excluded from the escaped caller object.
- The concrete route retains each distinct callsite and the base STORE provenance.

### MAY

- The recursive call cycle does not make the complete memory result exact.
- The unresolved recursive memory-history frontier remains visible.

### MUST NOT

- Equal numeric stack displacements identify the same object across caller and callee activations.

## Unresolved frontiers

- **recursive_stack_activation_identity_unknown** at `mutual_stack_writer_A/O7` / G0 / context C0: This stack view belongs to a recursive call-graph component. Its function-relative frame coordinates are reusable evidence, but the model does not identify one dynamic activation.
- **recursive_stack_activation_identity_unknown** at `mutual_stack_writer_B/O2` / G3 / context C2: This stack view belongs to a recursive call-graph component. Its function-relative frame coordinates are reusable evidence, but the model does not identify one dynamic activation.
- **discriminator_context_incomplete** at `mutual_stack_writer_B/V2` / G3 / context C2: Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_call_or_memory_history** at `mutual_stack_object_owner/O7` / G2 / context C1: Some memory paths or STORE-to-container mappings remain unresolved; retained routes are exact only for the listed source bit intervals.


## Mutual-recursion stack-object binding

The caller passes its stack object in RCX with depth 2. Function A decrements depth and calls B; B calls A with the same pointer. The A base-case STORE writes `0x5a` to object+8. Both A and B also write `0xe1`/`0xe2` to their own RSP-0x18 locals, which share the caller field's static displacement but not its object identity. The resolver reports **partial** with reason `unknown_call_or_memory_history`; the concrete candidate retains all three callsites and the whole result remains partial.

```mermaid
flowchart LR
  caller_object["Caller stack object<br/>entry RSP - 0x20"] -->|RCX pointer| a0{"Function A<br/>depth == 0?"}
  depth["RDX depth = 2"] --> a0
  a0 -->|no: depth - 1| ab["A calls B"] --> b0["Function B activation"]
  b0 -->|same RCX pointer and depth| ba["B calls A"] --> a0
  a0 -->|yes: base case| store["A STORE through RCX + 8<br/>0x5a"]
  store -. "concrete candidate; cycle frontier remains" .-> load["Caller LOAD<br/>object + 8"]
  a0 -. "own RSP - 0x18 = 0xe1" .-> separate["Distinct activation-local object"]
  b0 -. "own RSP - 0x18 = 0xe2" .-> separate
  ba -. "recursive memory history unresolved" .-> unknown["Unknown frontier"] --> load
```
