# ClosedIndirectPolymorphicStackWritesRemainSeparate

The CALLIND target snapshot exhaustively contains two installed leaf writers. Both receive the exact same caller-owned stack object in RCX and write a different constant to object+8. The memory query must preserve two target-guarded MUST alternatives, each with its own STORE provenance, rather than joining them into one unconditional value or leaving an unnecessary residual.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `passed-stack-object-through-exhaustive-indirect-targets-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 15 / 26 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 70 / 5 / 69 / 0 |
| Source instructions / exact encodings / observed bytes | 15 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `stack_indirect_alternative_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `stack_indirect_leaf_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `stack_object_closed_indirect_owner` | 0 / 9 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `stack_indirect_alternative_writer` at `ram:0xa21000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_indirect_leaf_writer` at `ram:0xa20f00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_object_closed_indirect_owner` at `ram:0xa20e00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O5 | stack_indirect_alternative_writer, stack_indirect_leaf_writer | `ram:0xa20f00`, `ram:0xa21000` | 1 | no | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O5"])
  STATIC_FLOW_0_21["stack_object_closed_indirect_owner/O4 / COPY"]
  STATIC_FLOW_0_22["stack_object_closed_indirect_owner/O5 / CALLIND"]
  STATIC_FLOW_0_21 -->|indirect target / must| STATIC_FLOW_0_22
  STATIC_TARGET_0_0(["ram:0xa20f00"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_TARGET_0_1(["ram:0xa21000"])
  STATIC_TARGET_0_1 --> STATIC_CALL_0
```

## Function stack_object_closed_indirect_owner

Entry: `ram:0xa20e00`; graph revision: 1; operations: 9; values: 14.

### Independent source-model oracle

```c
void stack_object_closed_indirect_owner(void) {
    unsigned char local_object[0x20];
    void (*writer)(unsigned char *) = stack_indirect_leaf_writer;
    writer(local_object); // The analysis target set is a closed singleton.
    consume(*(unsigned int *)(local_object + 8));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20e00 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20e01 | 0 | INT_ADD | unique:0xa20f00:8 | register:0x20:8, const:0x18:8 |
| ram:0xa20e02 | 0 | COPY | register:0x8:8 | unique:0xa20f00:8 |
| ram:0xa20e03 | 0 | COPY | register:0x0:8 | const:0xa20f00:8 |
| ram:0xa20e04 | 0 | CALLIND | - | register:0x0:8, register:0x8:8 |
| ram:0xa20e05 | 0 | INT_ADD | unique:0xa20f08:8 | unique:0xa20f00:8, const:0x8:8 |
| ram:0xa20e06 | 0 | LOAD | unique:0xa20f10:4 | const:0x1:8, unique:0xa20f08:8 |
| ram:0xa20e07 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20e08 | 0 | RETURN | - | unique:0xa20f10:4 |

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

## Function stack_indirect_leaf_writer

Entry: `ram:0xa20f00`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void stack_indirect_leaf_writer(unsigned char *object) {
    *(unsigned int *)(object + 8) = 0x7c;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20f00 | 0 | INT_ADD | unique:0xa21000:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20f01 | 0 | STORE | - | const:0x1:8, unique:0xa21000:8, const:0x7c:4 |
| ram:0xa20f02 | 0 | RETURN | - | const:0x0:8 |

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

## Function stack_indirect_alternative_writer

Entry: `ram:0xa21000`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void stack_indirect_alternative_writer(unsigned char *object) {
    *(unsigned int *)(object + 8) = 0x9d;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21000 | 0 | INT_ADD | unique:0xa21100:8 | register:0x8:8, const:0x8:8 |
| ram:0xa21001 | 0 | STORE | - | const:0x1:8, unique:0xa21100:8, const:0x9d:4 |
| ram:0xa21002 | 0 | RETURN | - | const:0x0:8 |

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
| 0 | O29 (F2/V3), O30 (F2/V4) |
| 1 | O31 (F2/V5), O38 (F2/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O27, O34 | `integer.constant.quantity_update.v1` |
| 1 | O29, O30 | `copy.same-width.bits.v1` |
| 2 | O31, O38 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | -24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O4 / delta -32 |
| G2 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O5 / actual O4 / delta -32 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 1 | yes | +0x8/4B / W | F0, F1 |
| S1 | G2 | 1 | yes | -0x18/4B / RW | F2, F3, F4 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | stack frame activation | - | F2 / stack_object_closed_indirect_owner | must |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G2 | -0x18 / 4 bytes | `O24 (stack_object_closed_indirect_owner / op7)` | complete alternatives | `O1 (stack_indirect_alternative_writer / op2)` = `O7 (stack_indirect_alternative_writer / V5)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x9d`) / must / guard `target(stack_indirect_alternative_writer@ram:10620928) && true`<br>`O10 (stack_indirect_leaf_writer / op2)` = `O16 (stack_indirect_leaf_writer / V5)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) (`0x7c`) / must / guard `target(stack_indirect_leaf_writer@ram:10620672) && true` | C2 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O24 (stack_object_closed_indirect_owner / op7)` | `O1 (stack_indirect_alternative_writer / op2)` | `O22 (stack_object_closed_indirect_owner / op5)` | `true` | C14 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R22: `O30 (stack_object_closed_indirect_owner / V4)` &rarr; `O4 (stack_indirect_alternative_writer / V2)` / may | yes | yes |
| `O24 (stack_object_closed_indirect_owner / op7)` | `O10 (stack_indirect_leaf_writer / op2)` | `O22 (stack_object_closed_indirect_owner / op5)` | `true` | C14 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R26: `O30 (stack_object_closed_indirect_owner / V4)` &rarr; `O13 (stack_indirect_leaf_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (stack_indirect_alternative_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stack_indirect_alternative_writer / op2)` |
| `O4 (stack_indirect_alternative_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stack_indirect_alternative_writer / op2)` |
| `O3 (stack_indirect_alternative_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stack_indirect_alternative_writer / op2)` |
| `O3 (stack_indirect_alternative_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stack_indirect_alternative_writer / op2)` |
| `O13 (stack_indirect_leaf_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (stack_indirect_leaf_writer / op2)` |
| `O13 (stack_indirect_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (stack_indirect_leaf_writer / op2)` |
| `O12 (stack_indirect_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (stack_indirect_leaf_writer / op2)` |
| `O12 (stack_indirect_leaf_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (stack_indirect_leaf_writer / op2)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O32 (stack_object_closed_indirect_owner / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O32 (stack_object_closed_indirect_owner / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O34 (stack_object_closed_indirect_owner / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O25 (stack_object_closed_indirect_owner / op8)` |
| `O27 (stack_object_closed_indirect_owner / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O25 (stack_object_closed_indirect_owner / op8)` |
| `O3 (stack_indirect_alternative_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (stack_indirect_alternative_writer / op2)` |
| `O12 (stack_indirect_leaf_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (stack_indirect_leaf_writer / op2)` |
| `O32 (stack_object_closed_indirect_owner / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O31 (stack_object_closed_indirect_owner / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O30 (stack_object_closed_indirect_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O4 (stack_indirect_alternative_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (stack_indirect_alternative_writer / op2)` |
| `O13 (stack_indirect_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (stack_indirect_leaf_writer / op2)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O20 (stack_object_closed_indirect_owner / op3)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O27 (stack_object_closed_indirect_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_alternative_writer@ram:10620928) && true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O27 (stack_object_closed_indirect_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_leaf_writer@ram:10620672) && true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O30 (stack_object_closed_indirect_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O30 (stack_object_closed_indirect_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O20 (stack_object_closed_indirect_owner / op3)` |
| `O32 (stack_object_closed_indirect_owner / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O30 (stack_object_closed_indirect_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O20 (stack_object_closed_indirect_owner / op3)` |
| `O30 (stack_object_closed_indirect_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O20 (stack_object_closed_indirect_owner / op3)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O20 (stack_object_closed_indirect_owner / op3)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O4 (stack_indirect_alternative_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O13 (stack_indirect_leaf_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O3 (stack_indirect_alternative_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (stack_indirect_alternative_writer / op2)` |
| `O12 (stack_indirect_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O10 (stack_indirect_leaf_writer / op2)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |
| `O35 (stack_object_closed_indirect_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_alternative_writer@ram:10620928) && true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_leaf_writer@ram:10620672) && true)` | `O22 (stack_object_closed_indirect_owner / op5)` |
| `O38 (stack_object_closed_indirect_owner / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O21 (stack_object_closed_indirect_owner / op4)` |
| `O3 (stack_indirect_alternative_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O0 (stack_indirect_alternative_writer / op1)` |
| `O4 (stack_indirect_alternative_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O0 (stack_indirect_alternative_writer / op1)` |
| `O12 (stack_indirect_leaf_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O9 (stack_indirect_leaf_writer / op1)` |
| `O13 (stack_indirect_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O9 (stack_indirect_leaf_writer / op1)` |
| `O4 (stack_indirect_alternative_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O0 (stack_indirect_alternative_writer / op1)` |
| `O13 (stack_indirect_leaf_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O9 (stack_indirect_leaf_writer / op1)` |
| `O29 (stack_object_closed_indirect_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O23 (stack_object_closed_indirect_owner / op6)` |
| `O32 (stack_object_closed_indirect_owner / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | `O23 (stack_object_closed_indirect_owner / op6)` |
| `O34 (stack_object_closed_indirect_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_alternative_writer@ram:10620928) && true)` | `O25 (stack_object_closed_indirect_owner / op8)` |
| `O34 (stack_object_closed_indirect_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_leaf_writer@ram:10620672) && true)` | `O25 (stack_object_closed_indirect_owner / op8)` |
| `O28 (stack_object_closed_indirect_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `true` | `O24 (stack_object_closed_indirect_owner / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / stack_indirect_alternative_writer / G0 +0x8 / 4 bytes / operation stack_indirect_alternative_writer O2 / constant address / original guard C0 `true` | field #3 / stack_object_closed_indirect_owner / G2 -0x18 / 4 bytes (delta -0x20, may; constant address; context C12: true) | stack_object_closed_indirect_owner O4 -> stack_indirect_alternative_writer O2 | C3 / stack_object_closed_indirect_owner / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` |
| field #1 / local observation / stack_indirect_leaf_writer / G1 +0x8 / 4 bytes / operation stack_indirect_leaf_writer O2 / constant address / original guard C1 `true` | field #4 / stack_object_closed_indirect_owner / G2 -0x18 / 4 bytes (delta -0x20, may; constant address; context C13: true) | stack_object_closed_indirect_owner O4 -> stack_indirect_leaf_writer O2 | C3 / stack_object_closed_indirect_owner / `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | O4 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O27 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O27 | - | - | No typed atoms | - | - | - | - |
| C14 | 0 | yes | F2 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C12 | C0 | stack_indirect_alternative_writer / F0 | `true` |
| C12 | C3 | stack_object_closed_indirect_owner / F2 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` |
| C13 | C1 | stack_indirect_leaf_writer / F1 | `true` |
| C13 | C3 | stack_object_closed_indirect_owner / F2 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O7["F0 / V5"]
  O12["F1 / V1"]
  O13["F1 / V2"]
  O14["F1 / V3"]
  O16["F1 / V5"]
  O27["F2 / V1"]
  O28["F2 / V2"]
  O29["F2 / V3"]
  O30["F2 / V4"]
  O31["F2 / V5"]
  O32["F2 / V6"]
  O33["F2 / V7"]
  O34["F2 / V8"]
  O35["F2 / V9"]
  O36["F2 / V10"]
  O37["F2 / V11"]
  O38["F2 / V12"]
  O39["F2 / V13"]
  O40["F2 / V14"]
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O13 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O35 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O28
  O28 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O29
  O29 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O32
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O28
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O28
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O29
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O29
  O29 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O30
  O38 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O21| O31
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O32
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O32
  O40 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O33
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O33
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O34
  O27 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O25| O34
  O36 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O34
  O30 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O22| O4
  O30 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O22| O4
  O35 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O28
  O28 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O29
  O30 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O22| O13
  O30 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O22| O13
  O28 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O22| O27
  O28 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O22| O27
  O28 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O22| O27
  O28 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O22| O27
  O29 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O20| O30
  O30 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O22| O4
  O30 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O22| O13
  O28 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O22| O27
  O28 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O22| O27
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O13 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O28 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O35
  O28 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O29
  O29 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O32
  O28 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O35
  O28 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O29
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O13 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O13 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O9| O12
  O35 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O18| O28
  O35 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O28
  O28 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O29
  O28 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O19| O29
  O29 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O32
  O29 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O23| O32
  O27 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O34
  O27 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O25| O34
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O13 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O13 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O9| O12
  O28 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O18| O35
  O28 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O35
  O28 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O29
  O28 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O19| O29
  O29 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O32
  O29 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O23| O32
  O27 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O34
  O27 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O25| O34
  O7 -.->|exact bits / memory load / 0..32 to 0..32 / c3 / boundary O24| O33
  O16 -.->|exact bits / memory load / 0..32 to 0..32 / c3 / boundary O24| O33
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| address expression / delta -56 bytes | address calculation | O35 | unspecified | O28 | unspecified | 2 | `true` | must | 24 |
| address expression / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `true` | must | 24 |
| address expression / delta +8 bytes | address calculation | O29 | unspecified | O32 | unspecified | 2 | `true` | must | 24 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O13 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O14 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O35 | unspecified | O28 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O36 | unspecified | O28 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O28 | unspecified | O29 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O37 | unspecified | O29 | unspecified | - | `true` | may | 19 |
| exact bits | exact identity | O29 | [0,64) | O30 | [0,64) | - | `true` | must | 20 |
| exact bits | exact identity | O38 | [0,64) | O31 | [0,64) | - | `true` | must | 21 |
| computed dependency | address calculation | O29 | unspecified | O32 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O39 | unspecified | O32 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O40 | unspecified | O33 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O32 | unspecified | O33 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O27 | unspecified | O34 | unspecified | - | `true` | may | 25 |
| semantic quantity | computed | O27 | unspecified | O34 | unspecified | - | `true` | hypothesis | 25 |
| computed dependency | computed | O36 | unspecified | O34 | unspecified | - | `true` | may | 25 |
| call argument | call argument transfer | O30 | [0,64) | O4 | [0,64) | 3 | `true` | may | 22 |
| exact bits | call argument transfer | O30 | [0,64) | O4 | [0,64) | 3 | `true` | may | 22 |
| address expression / delta -56 bytes | address calculation | O35 | unspecified | O28 | unspecified | 3 | `true` | may | 22 |
| address expression / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 3 | `true` | may | 22 |
| call argument | call argument transfer | O30 | [0,64) | O13 | [0,64) | 3 | `true` | may | 22 |
| exact bits | call argument transfer | O30 | [0,64) | O13 | [0,64) | 3 | `true` | may | 22 |
| call return | call return transfer | O28 | [0,64) | O27 | [0,64) | 4 | `target(stack_indirect_alternative_writer@ram:10620928) && true` | may | 22 |
| exact bits | call return transfer | O28 | [0,64) | O27 | [0,64) | 4 | `target(stack_indirect_alternative_writer@ram:10620928) && true` | may | 22 |
| call return | call return transfer | O28 | [0,64) | O27 | [0,64) | 5 | `target(stack_indirect_leaf_writer@ram:10620672) && true` | may | 22 |
| exact bits | call return transfer | O28 | [0,64) | O27 | [0,64) | 5 | `target(stack_indirect_leaf_writer@ram:10620672) && true` | may | 22 |
| same object | exact identity | O29 | [0,64) | O30 | [0,64) | - | `true` | must | 20 |
| same object | call argument transfer | O30 | [0,64) | O4 | [0,64) | 3 | `true` | may | 22 |
| same object | call argument transfer | O30 | [0,64) | O13 | [0,64) | 3 | `true` | may | 22 |
| same object | call return transfer | O28 | [0,64) | O27 | [0,64) | 4 | `target(stack_indirect_alternative_writer@ram:10620928) && true` | may | 22 |
| same object | call return transfer | O28 | [0,64) | O27 | [0,64) | 5 | `target(stack_indirect_leaf_writer@ram:10620672) && true` | may | 22 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O35 | unspecified | 2 | `true` | must | 24 |
| subobject / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `true` | must | 24 |
| subobject / delta +8 bytes | address calculation | O29 | unspecified | O32 | unspecified | 2 | `true` | must | 24 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O35 | unspecified | 3 | `true` | may | 22 |
| subobject / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 3 | `true` | may | 22 |
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O13 | unspecified | O12 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 9 |
| address expression / delta -56 bytes | address calculation | O35 | unspecified | O28 | unspecified | 2 | `true` | must | 18 |
| address expression / delta -56 bytes | address calculation | O35 | unspecified | O28 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 18 |
| address expression / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `true` | must | 19 |
| address expression / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 19 |
| address expression / delta +8 bytes | address calculation | O29 | unspecified | O32 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +8 bytes | address calculation | O29 | unspecified | O32 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 23 |
| address expression / delta +56 bytes | address calculation | O27 | unspecified | O34 | unspecified | 4 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_alternative_writer@ram:10620928) && true)` | may | 25 |
| address expression / delta +56 bytes | address calculation | O27 | unspecified | O34 | unspecified | 5 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_leaf_writer@ram:10620672) && true)` | may | 25 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O13 | unspecified | O12 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 9 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O35 | unspecified | 2 | `true` | must | 18 |
| subobject / delta +56 bytes | address calculation | O28 | unspecified | O35 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 18 |
| subobject / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 2 | `true` | must | 19 |
| subobject / delta +24 bytes | address calculation | O28 | unspecified | O29 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 19 |
| subobject / delta +8 bytes | address calculation | O29 | unspecified | O32 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +8 bytes | address calculation | O29 | unspecified | O32 | unspecified | 3 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (true)` | may | 23 |
| subobject / delta +56 bytes | address calculation | O27 | unspecified | O34 | unspecified | 4 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_alternative_writer@ram:10620928) && true)` | may | 25 |
| subobject / delta +56 bytes | address calculation | O27 | unspecified | O34 | unspecified | 5 | `callsite(psm-function-sha256-v1-e28a586981bcf70a38b2f263498a253f042a199f66b174a11866ac85d5cd90b3,op=5) && (target(stack_indirect_leaf_writer@ram:10620672) && true)` | may | 25 |
| exact bits | memory load | O7 | [0,32) | O33 | [0,32) | 3 | `target(stack_indirect_alternative_writer@ram:10620928) && true` | may | 24 |
| exact bits | memory load | O16 | [0,32) | O33 | [0,32) | 3 | `target(stack_indirect_leaf_writer@ram:10620672) && true` | may | 24 |

## Independent machine oracle

### MUST

- The exhaustive target view contains exactly the two installed writer bodies.
- Each target's RCX formal independently maps to the caller's exact stack object and field offset.
- Both candidate-specific constants retain their own target guard and STORE provenance.

### MAY

- The two conditional MUST alternatives jointly describe the complete target set.

### MUST NOT

- One candidate's STORE is reused for the other target, or the two target values are collapsed unconditionally.

## Unresolved frontiers

No unresolved frontiers were returned.


## Candidate-specific writes through an exhaustive indirect call

The caller LOAD retains two distinct MUST values: `0x7c` under the first writer's target guard and `0x9d` under the alternative writer's target guard. Both exact RCX mappings reach the same caller-owned field; candidate stores and guards remain separate, and no residual target remains.
