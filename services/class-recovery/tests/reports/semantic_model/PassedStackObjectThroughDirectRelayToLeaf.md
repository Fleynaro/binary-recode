# PassedStackObjectThroughDirectRelayToLeaf

A caller passes an exact stack-local object through a direct pointer-only relay to a leaf. The relay forwards RCX unchanged to a second direct call, and the leaf stores at object+8 before the caller LOAD. Both call hops must preserve exact pointer identity while retaining uncertainty at unsupported boundaries.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `passed-stack-object-through-direct-relay-to-leaf-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 13 / 22 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 55 / 4 / 58 / 0 |
| Source instructions / exact encodings / observed bytes | 13 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `stack_relay_leaf_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `stack_pointer_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `stack_object_relay_owner` | 0 / 8 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `stack_relay_leaf_writer` at `ram:0xa20d00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_pointer_relay` at `ram:0xa20c00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_object_relay_owner` at `ram:0xa20b00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function stack_object_relay_owner

Entry: `ram:0xa20b00`; graph revision: 1; operations: 8; values: 13.

### Independent source-model oracle

```c
unsigned int stack_object_relay_owner(void) {
    unsigned char local_object[0x20];
    stack_pointer_relay(local_object);
    return *(unsigned int *)(local_object + 8);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20b00 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20b01 | 0 | INT_ADD | unique:0xa20c00:8 | register:0x20:8, const:0x18:8 |
| ram:0xa20b02 | 0 | COPY | register:0x8:8 | unique:0xa20c00:8 |
| ram:0xa20b03 | 0 | CALL | - | const:0xa20c00:8, register:0x8:8 |
| ram:0xa20b04 | 0 | INT_ADD | unique:0xa20c08:8 | unique:0xa20c00:8, const:0x8:8 |
| ram:0xa20b05 | 0 | LOAD | unique:0xa20c10:4 | const:0x1:8, unique:0xa20c08:8 |
| ram:0xa20b06 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20b07 | 0 | RETURN | - | unique:0xa20c10:4 |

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
| 1 | 6 | 4 bytes | read | -24 | yes |

## Function stack_pointer_relay

Entry: `ram:0xa20c00`; graph revision: 2; operations: 2; values: 3.

### Independent source-model oracle

```c
void stack_pointer_relay(unsigned char *object) {
    stack_relay_leaf_writer(object);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20c00 | 0 | CALL | - | const:0xa20d00:8, register:0x8:8 |
| ram:0xa20c01 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / unconditional| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function stack_relay_leaf_writer

Entry: `ram:0xa20d00`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void stack_relay_leaf_writer(unsigned char *object) {
    *(unsigned int *)(object + 8) = 0x6b;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20d00 | 0 | INT_ADD | unique:0xa20e00:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20d01 | 0 | STORE | - | const:0x1:8, unique:0xa20e00:8, const:0x6b:4 |
| ram:0xa20d02 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  ENTRY_F2 -->|entry e1| B_F2_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | write | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O24 (F2/V3), O25 (F2/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O22, O28 | `integer.constant.quantity_update.v1` |
| 1 | O24, O25 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | -24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #2 / original machine field #0 / source guard context C0 `true` via call O4 / actual O4 / delta -32 |
| G3 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O1 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G3 | 1 | yes | +0x8/4B / W | F0, F2 |
| S1 | G1 | 1 | yes | -0x18/4B / RW | F1, F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | stack frame activation | - | F2 / stack_object_relay_owner | must |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G1 | -0x18 / 4 bytes | `O19 (stack_object_relay_owner / op6)` | must value `0x6b` | `O1 (stack_relay_leaf_writer / op2)` = `O7 (stack_relay_leaf_writer / V5)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x6b`) / must / guard `target(stack_pointer_relay@ram:10619904) && target(stack_relay_leaf_writer@ram:10620160) && true` | C1 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O19 (stack_object_relay_owner / op6)` | `O1 (stack_relay_leaf_writer / op2)` | `O17 (stack_object_relay_owner / op4)` | `true` | C12 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R20: `O25 (stack_object_relay_owner / V4)` &rarr; `O12 (stack_pointer_relay / V2)` / may | yes | yes |
| `O19 (stack_object_relay_owner / op6)` | `O1 (stack_relay_leaf_writer / op2)` | `O9 (stack_pointer_relay / op1)` | `true` | C13 / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | - | memory base `register:0x8:8` +0x8 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R18: `O12 (stack_pointer_relay / V2)` &rarr; `O4 (stack_relay_leaf_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (stack_relay_leaf_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stack_relay_leaf_writer / op2)` |
| `O4 (stack_relay_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stack_relay_leaf_writer / op2)` |
| `O3 (stack_relay_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stack_relay_leaf_writer / op2)` |
| `O3 (stack_relay_leaf_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stack_relay_leaf_writer / op2)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O26 (stack_object_relay_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O26 (stack_object_relay_owner / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O28 (stack_object_relay_owner / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O20 (stack_object_relay_owner / op7)` |
| `O22 (stack_object_relay_owner / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O20 (stack_object_relay_owner / op7)` |
| `O3 (stack_relay_leaf_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (stack_relay_leaf_writer / op2)` |
| `O11 (stack_pointer_relay / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O9 (stack_pointer_relay / op1)` |
| `O26 (stack_object_relay_owner / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O32 (stack_object_relay_owner / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17 (stack_object_relay_owner / op4)` |
| `O12 (stack_pointer_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | `O9 (stack_pointer_relay / op1)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O4 (stack_relay_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (stack_relay_leaf_writer / op2)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O25 (stack_object_relay_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O22 (stack_object_relay_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (target(stack_pointer_relay@ram:10619904) && true)` | `O17 (stack_object_relay_owner / op4)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O12 (stack_pointer_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | `O9 (stack_pointer_relay / op1)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O16 (stack_object_relay_owner / op3)` |
| `O25 (stack_object_relay_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (stack_object_relay_owner / op3)` |
| `O26 (stack_object_relay_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O25 (stack_object_relay_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O16 (stack_object_relay_owner / op3)` |
| `O25 (stack_object_relay_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O16 (stack_object_relay_owner / op3)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O25 (stack_object_relay_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O12 (stack_pointer_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O16 (stack_object_relay_owner / op3)` |
| `O4 (stack_relay_leaf_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | `O9 (stack_pointer_relay / op1)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O3 (stack_relay_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (stack_relay_leaf_writer / op2)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |
| `O29 (stack_object_relay_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O17 (stack_object_relay_owner / op4)` |
| `O23 (stack_object_relay_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (target(stack_pointer_relay@ram:10619904) && true)` | `O17 (stack_object_relay_owner / op4)` |
| `O3 (stack_relay_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | `O0 (stack_relay_leaf_writer / op1)` |
| `O4 (stack_relay_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | `O0 (stack_relay_leaf_writer / op1)` |
| `O4 (stack_relay_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | `O0 (stack_relay_leaf_writer / op1)` |
| `O24 (stack_object_relay_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O18 (stack_object_relay_owner / op5)` |
| `O26 (stack_object_relay_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | `O18 (stack_object_relay_owner / op5)` |
| `O28 (stack_object_relay_owner / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (target(stack_pointer_relay@ram:10619904) && true)` | `O20 (stack_object_relay_owner / op7)` |
| `O23 (stack_object_relay_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O19 (stack_object_relay_owner / op6)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / stack_relay_leaf_writer / G0 +0x8 / 4 bytes / operation stack_relay_leaf_writer O2 / constant address / original guard C0 `true` | field #2 / stack_pointer_relay / G3 +0x8 / 4 bytes (delta +0x0, may; constant address; context C10: true) | stack_pointer_relay O2 -> stack_relay_leaf_writer O2 | C2 / stack_pointer_relay / `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` |
| field #2 / immediate parent #0 / stack_pointer_relay / G3 +0x8 / 4 bytes / operation stack_relay_leaf_writer O2 / constant address / original guard C0 `true` | field #3 / stack_object_relay_owner / G1 -0x18 / 4 bytes (delta -0x20, may; constant address; context C11: true) | stack_object_relay_owner O4 -> stack_pointer_relay O2 | C3 / stack_object_relay_owner / `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O4 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F2 | O12 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O22 | - | - | No typed atoms | - | - | - | - |
| C12 | 0 | yes | F2 | - | - | - | No typed atoms | - | - | - | - |
| C13 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C0 | stack_relay_leaf_writer / F0 | `true` |
| C10 | C2 | stack_pointer_relay / F1 | `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` |
| C11 | C3 | stack_object_relay_owner / F2 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` |
| C11 | C10 | function-neutral | `projected F1 AND(context#2, context#0)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O7["F0 / V5"]
  O12["F1 / V2"]
  O22["F2 / V1"]
  O23["F2 / V2"]
  O24["F2 / V3"]
  O25["F2 / V4"]
  O26["F2 / V5"]
  O27["F2 / V6"]
  O28["F2 / V7"]
  O29["F2 / V8"]
  O30["F2 / V9"]
  O31["F2 / V10"]
  O33["F2 / V12"]
  O34["F2 / V13"]
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O29 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O23
  O23 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O24
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O26
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O23
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O23
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O24
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O24
  O24 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O16| O25
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O26
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O26
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O19| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O19| O27
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O20| O28
  O22 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O20| O28
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O20| O28
  O12 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O9| O4
  O12 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O9| O4
  O25 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O12
  O25 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O12
  O29 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O23
  O23 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O24
  O23 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O17| O22
  O23 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O17| O22
  O24 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O16| O25
  O12 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O9| O4
  O25 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O12
  O23 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O17| O22
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O23 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O29
  O23 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O24
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O26
  O23 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O29
  O23 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O24
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O3
  O29 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O23
  O29 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O14| O23
  O23 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O24
  O23 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O24
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O26
  O24 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O26
  O22 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O20| O28
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O3
  O23 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O29
  O23 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O14| O29
  O23 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O24
  O23 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O24
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O26
  O24 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O26
  O22 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O20| O28
  O7 -.->|exact bits / memory load / 0..32 to 0..32 / c3 / boundary O19| O27
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta -56 bytes | address calculation | O29 | unspecified | O23 | unspecified | 1 | `true` | must | 19 |
| address expression / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 1 | `true` | must | 19 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O26 | unspecified | 1 | `true` | must | 19 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O29 | unspecified | O23 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O30 | unspecified | O23 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O23 | unspecified | O24 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O31 | unspecified | O24 | unspecified | - | `true` | may | 15 |
| exact bits | exact identity | O24 | [0,64) | O25 | [0,64) | - | `true` | must | 16 |
| computed dependency | address calculation | O24 | unspecified | O26 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O33 | unspecified | O26 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O34 | unspecified | O27 | unspecified | - | `true` | may | 19 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 19 |
| computed dependency | computed | O22 | unspecified | O28 | unspecified | - | `true` | may | 20 |
| semantic quantity | computed | O22 | unspecified | O28 | unspecified | - | `true` | hypothesis | 20 |
| computed dependency | computed | O30 | unspecified | O28 | unspecified | - | `true` | may | 20 |
| call argument | call argument transfer | O12 | [0,64) | O4 | [0,64) | 2 | `true` | may | 9 |
| exact bits | call argument transfer | O12 | [0,64) | O4 | [0,64) | 2 | `true` | may | 9 |
| call argument | call argument transfer | O25 | [0,64) | O12 | [0,64) | 3 | `true` | may | 17 |
| exact bits | call argument transfer | O25 | [0,64) | O12 | [0,64) | 3 | `true` | may | 17 |
| address expression / delta -56 bytes | address calculation | O29 | unspecified | O23 | unspecified | 3 | `true` | may | 17 |
| address expression / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 3 | `true` | may | 17 |
| call return | call return transfer | O23 | [0,64) | O22 | [0,64) | 4 | `target(stack_pointer_relay@ram:10619904) && true` | may | 17 |
| exact bits | call return transfer | O23 | [0,64) | O22 | [0,64) | 4 | `target(stack_pointer_relay@ram:10619904) && true` | may | 17 |
| same object | exact identity | O24 | [0,64) | O25 | [0,64) | - | `true` | must | 16 |
| same object | call argument transfer | O12 | [0,64) | O4 | [0,64) | 2 | `true` | may | 9 |
| same object | call argument transfer | O25 | [0,64) | O12 | [0,64) | 3 | `true` | may | 17 |
| same object | call return transfer | O23 | [0,64) | O22 | [0,64) | 4 | `target(stack_pointer_relay@ram:10619904) && true` | may | 17 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +56 bytes | address calculation | O23 | unspecified | O29 | unspecified | 1 | `true` | must | 19 |
| subobject / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 1 | `true` | must | 19 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O26 | unspecified | 1 | `true` | must | 19 |
| subobject / delta +56 bytes | address calculation | O23 | unspecified | O29 | unspecified | 3 | `true` | may | 17 |
| subobject / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 3 | `true` | may | 17 |
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 2 | `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | may | 0 |
| address expression / delta -56 bytes | address calculation | O29 | unspecified | O23 | unspecified | 1 | `true` | must | 14 |
| address expression / delta -56 bytes | address calculation | O29 | unspecified | O23 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | may | 14 |
| address expression / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | may | 15 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O26 | unspecified | 1 | `true` | must | 18 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O26 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | may | 18 |
| address expression / delta +56 bytes | address calculation | O22 | unspecified | O28 | unspecified | 4 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (target(stack_pointer_relay@ram:10619904) && true)` | may | 20 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 2 | `callsite(psm-function-sha256-v1-9d12fb1cc34c35009c1b32be7c8d9db99d7c6fe4d8374ebd166f595d5787753c,op=1) && (true)` | may | 0 |
| subobject / delta +56 bytes | address calculation | O23 | unspecified | O29 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +56 bytes | address calculation | O23 | unspecified | O29 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | may | 14 |
| subobject / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 1 | `true` | must | 15 |
| subobject / delta +24 bytes | address calculation | O23 | unspecified | O24 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | may | 15 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O26 | unspecified | 1 | `true` | must | 18 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O26 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (true)` | may | 18 |
| subobject / delta +56 bytes | address calculation | O22 | unspecified | O28 | unspecified | 4 | `callsite(psm-function-sha256-v1-ed1c9bb3cffcc9899a35e6f36ce4c6ec573692e4b0d2a3beef8c35f88397fd19,op=4) && (target(stack_pointer_relay@ram:10619904) && true)` | may | 20 |
| exact bits | memory load | O7 | [0,32) | O27 | [0,32) | 3 | `target(stack_pointer_relay@ram:10619904) && target(stack_relay_leaf_writer@ram:10620160) && true` | may | 19 |

## Independent machine oracle

### MUST

- The caller LOAD remains an exact four-byte stack field observation.
- The owner call binds the caller's stack object to the relay RCX input although the relay is not a leaf.
- The relay's direct child call independently maps the pointer to the leaf RCX memory base.
- The resolved MUST value retains provenance for both calls and the leaf STORE.

### MAY

- The owner transfer is logged and spanned as an exact binding into a callee that has a nested call.

### MUST NOT

- A function-relative stack offset alone identifies a different function's or activation's stack frame.

## Unresolved frontiers

No unresolved frontiers were returned.


## Caller-stack object resolution through a relay

The caller LOAD at operation `6` resolves to `0x6b` from the leaf STORE at operation `2` through two exact direct-call pointer bindings. The route is **MUST**, has no unresolved remainder, and retains the owner call, relay call, and STORE provenance. The relay has no local memory instruction: it forwards the pointer to the leaf.
