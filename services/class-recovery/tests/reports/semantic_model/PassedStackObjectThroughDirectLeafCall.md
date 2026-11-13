# PassedStackObjectThroughDirectLeafCall

A caller passes the address of an exact stack-local object through the Microsoft x64 RCX argument to a direct leaf helper. The helper stores at object+8 and the caller reads that field after the call. The semantic region remains activation-owned; Global DFG translates it only through the exact invocation.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `passed-stack-object-through-direct-leaf-call-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 11 / 19 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 52 / 3 / 54 / 0 |
| Source instructions / exact encodings / observed bytes | 11 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `stack_leaf_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `stack_object_owner` | 0 / 8 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `stack_leaf_writer` at `ram:0xa20a00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_object_owner` at `ram:0xa20900` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function stack_object_owner

Entry: `ram:0xa20900`; graph revision: 1; operations: 8; values: 13.

### Independent source-model oracle

```c
unsigned int stack_object_owner(void) {
    unsigned char local_object[0x20];
    stack_leaf_writer(local_object);
    return *(unsigned int *)(local_object + 8);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20900 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20901 | 0 | INT_ADD | unique:0xa20a00:8 | register:0x20:8, const:0x18:8 |
| ram:0xa20902 | 0 | COPY | register:0x8:8 | unique:0xa20a00:8 |
| ram:0xa20903 | 0 | CALL | - | const:0xa20a00:8, register:0x8:8 |
| ram:0xa20904 | 0 | INT_ADD | unique:0xa20a08:8 | unique:0xa20a00:8, const:0x8:8 |
| ram:0xa20905 | 0 | LOAD | unique:0xa20a10:4 | const:0x1:8, unique:0xa20a08:8 |
| ram:0xa20906 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20907 | 0 | RETURN | - | unique:0xa20a10:4 |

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

## Function stack_leaf_writer

Entry: `ram:0xa20a00`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void stack_leaf_writer(unsigned char *object) {
    *(unsigned int *)(object + 8) = 0x5a;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20a00 | 0 | INT_ADD | unique:0xa20b00:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20a01 | 0 | STORE | - | const:0x1:8, unique:0xa20b00:8, const:0x5a:4 |
| ram:0xa20a02 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O19 (F1/V3), O20 (F1/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O17, O23 | `integer.constant.quantity_update.v1` |
| 1 | O19, O20 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | -24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O4 / actual O4 / delta -32 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / W | F0 |
| S1 | G1 | 1 | yes | -0x18/4B / RW | F1, F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | stack frame activation | - | F1 / stack_object_owner | must |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G1 | -0x18 / 4 bytes | `O14 (stack_object_owner / op6)` | must value `0x5a` | `O1 (stack_leaf_writer / op2)` = `O7 (stack_leaf_writer / V5)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x5a`) / must / guard `target(stack_leaf_writer@ram:10619392) && true` | C1 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O14 (stack_object_owner / op6)` | `O1 (stack_leaf_writer / op2)` | `O12 (stack_object_owner / op4)` | `true` | C10 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R18: `O20 (stack_object_owner / V4)` &rarr; `O4 (stack_leaf_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (stack_leaf_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stack_leaf_writer / op2)` |
| `O4 (stack_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stack_leaf_writer / op2)` |
| `O3 (stack_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stack_leaf_writer / op2)` |
| `O3 (stack_leaf_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stack_leaf_writer / op2)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O21 (stack_object_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O21 (stack_object_owner / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O23 (stack_object_owner / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O15 (stack_object_owner / op7)` |
| `O17 (stack_object_owner / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O15 (stack_object_owner / op7)` |
| `O3 (stack_leaf_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (stack_leaf_writer / op2)` |
| `O21 (stack_object_owner / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O27 (stack_object_owner / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O12 (stack_object_owner / op4)` |
| `O20 (stack_object_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O4 (stack_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (stack_leaf_writer / op2)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O11 (stack_object_owner / op3)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O17 (stack_object_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (target(stack_leaf_writer@ram:10619392) && true)` | `O12 (stack_object_owner / op4)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O20 (stack_object_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O20 (stack_object_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O11 (stack_object_owner / op3)` |
| `O21 (stack_object_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O20 (stack_object_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O11 (stack_object_owner / op3)` |
| `O20 (stack_object_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O11 (stack_object_owner / op3)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O11 (stack_object_owner / op3)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O4 (stack_leaf_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O3 (stack_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (stack_leaf_writer / op2)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O14 (stack_object_owner / op6)` |
| `O24 (stack_object_owner / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O12 (stack_object_owner / op4)` |
| `O18 (stack_object_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (target(stack_leaf_writer@ram:10619392) && true)` | `O12 (stack_object_owner / op4)` |
| `O3 (stack_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O0 (stack_leaf_writer / op1)` |
| `O4 (stack_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O0 (stack_leaf_writer / op1)` |
| `O4 (stack_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O0 (stack_leaf_writer / op1)` |
| `O19 (stack_object_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O13 (stack_object_owner / op5)` |
| `O21 (stack_object_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | `O13 (stack_object_owner / op5)` |
| `O23 (stack_object_owner / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (target(stack_leaf_writer@ram:10619392) && true)` | `O15 (stack_object_owner / op7)` |
| `O18 (stack_object_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O14 (stack_object_owner / op6)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / stack_leaf_writer / G0 +0x8 / 4 bytes / operation stack_leaf_writer O2 / constant address / original guard C0 `true` | field #2 / stack_object_owner / G1 -0x18 / 4 bytes (delta -0x20, may; constant address; context C9: true) | stack_object_owner O4 -> stack_leaf_writer O2 | C2 / stack_object_owner / `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O4 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O17 | - | - | No typed atoms | - | - | - | - |
| C10 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C0 | stack_leaf_writer / F0 | `true` |
| C9 | C2 | stack_object_owner / F1 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O7["F0 / V5"]
  O17["F1 / V1"]
  O18["F1 / V2"]
  O19["F1 / V3"]
  O20["F1 / V4"]
  O21["F1 / V5"]
  O22["F1 / V6"]
  O23["F1 / V7"]
  O24["F1 / V8"]
  O25["F1 / V9"]
  O26["F1 / V10"]
  O28["F1 / V12"]
  O29["F1 / V13"]
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O24 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O18
  O18 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O19
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O21
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O18
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O18
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O19
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O19
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11| O20
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O21
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O21
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O22
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O22
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O15| O23
  O17 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O15| O23
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O15| O23
  O20 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O12| O4
  O20 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O12| O4
  O24 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O12| O18
  O18 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O12| O19
  O18 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O12| O17
  O18 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O12| O17
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O11| O20
  O20 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O12| O4
  O18 -.->|same object / call return transfer / 0..64 to 0..64 / c3 / boundary O12| O17
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O18 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O24
  O18 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O19
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O21
  O18 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O12| O24
  O18 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O12| O19
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O3
  O24 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O18
  O24 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O9| O18
  O18 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O19
  O18 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O10| O19
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O21
  O19 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O13| O21
  O17 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O23
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O3
  O18 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O24
  O18 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O9| O24
  O18 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O19
  O18 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O10| O19
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O21
  O19 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O13| O21
  O17 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O23
  O7 -.->|exact bits / memory load / 0..32 to 0..32 / c2 / boundary O14| O22
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta -56 bytes | address calculation | O24 | unspecified | O18 | unspecified | 1 | `true` | must | 14 |
| address expression / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 14 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O21 | unspecified | 1 | `true` | must | 14 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O24 | unspecified | O18 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O25 | unspecified | O18 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O18 | unspecified | O19 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O26 | unspecified | O19 | unspecified | - | `true` | may | 10 |
| exact bits | exact identity | O19 | [0,64) | O20 | [0,64) | - | `true` | must | 11 |
| computed dependency | address calculation | O19 | unspecified | O21 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O28 | unspecified | O21 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O29 | unspecified | O22 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O21 | unspecified | O22 | unspecified | - | `true` | may | 14 |
| computed dependency | computed | O17 | unspecified | O23 | unspecified | - | `true` | may | 15 |
| semantic quantity | computed | O17 | unspecified | O23 | unspecified | - | `true` | hypothesis | 15 |
| computed dependency | computed | O25 | unspecified | O23 | unspecified | - | `true` | may | 15 |
| call argument | call argument transfer | O20 | [0,64) | O4 | [0,64) | 2 | `true` | may | 12 |
| exact bits | call argument transfer | O20 | [0,64) | O4 | [0,64) | 2 | `true` | may | 12 |
| address expression / delta -56 bytes | address calculation | O24 | unspecified | O18 | unspecified | 2 | `true` | may | 12 |
| address expression / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 2 | `true` | may | 12 |
| call return | call return transfer | O18 | [0,64) | O17 | [0,64) | 3 | `target(stack_leaf_writer@ram:10619392) && true` | may | 12 |
| exact bits | call return transfer | O18 | [0,64) | O17 | [0,64) | 3 | `target(stack_leaf_writer@ram:10619392) && true` | may | 12 |
| same object | exact identity | O19 | [0,64) | O20 | [0,64) | - | `true` | must | 11 |
| same object | call argument transfer | O20 | [0,64) | O4 | [0,64) | 2 | `true` | may | 12 |
| same object | call return transfer | O18 | [0,64) | O17 | [0,64) | 3 | `target(stack_leaf_writer@ram:10619392) && true` | may | 12 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +56 bytes | address calculation | O18 | unspecified | O24 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O21 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +56 bytes | address calculation | O18 | unspecified | O24 | unspecified | 2 | `true` | may | 12 |
| subobject / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 2 | `true` | may | 12 |
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 0 |
| address expression / delta -56 bytes | address calculation | O24 | unspecified | O18 | unspecified | 1 | `true` | must | 9 |
| address expression / delta -56 bytes | address calculation | O24 | unspecified | O18 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 9 |
| address expression / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 10 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O21 | unspecified | 1 | `true` | must | 13 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O21 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 13 |
| address expression / delta +56 bytes | address calculation | O17 | unspecified | O23 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (target(stack_leaf_writer@ram:10619392) && true)` | may | 15 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 0 |
| subobject / delta +56 bytes | address calculation | O18 | unspecified | O24 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +56 bytes | address calculation | O18 | unspecified | O24 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 9 |
| subobject / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +24 bytes | address calculation | O18 | unspecified | O19 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 10 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O21 | unspecified | 1 | `true` | must | 13 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O21 | unspecified | 2 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (true)` | may | 13 |
| subobject / delta +56 bytes | address calculation | O17 | unspecified | O23 | unspecified | 3 | `callsite(psm-function-sha256-v1-ed084608c5f0c4be6b74d262e390f0beedca6c94460b6746b9679358c78f2702,op=4) && (target(stack_leaf_writer@ram:10619392) && true)` | may | 15 |
| exact bits | memory load | O7 | [0,32) | O22 | [0,32) | 2 | `target(stack_leaf_writer@ram:10619392) && true` | may | 14 |

## Independent machine oracle

### MUST

- The caller-frame LOAD is preserved as an exact four-byte field observation.
- The direct leaf call maps the caller stack address to callee RCX+8 and resolves the constant STORE.
- The result retains both callee STORE and caller CALL provenance.

### MAY

- The call-effect result retains its reported certainty and exact invocation guard.

### MUST NOT

- A function-relative stack offset alone is a process-global or cross-activation identity.

## Unresolved frontiers

No unresolved frontiers were returned.


## Caller-stack object resolution

The caller LOAD at operation `6` resolved as constant `0x5a` from the leaf callee STORE at operation `2`. The returned route is **MUST**, has no unresolved remainder, and retains both the call boundary and STORE provenance. The semantic region remains owned by the caller frame; only this query-local callee binding discharges that owner after proving the RCX actual and callee access use the same stack object.
