# SharedCalleeKeepsDistinctCallerStackObjectsAndValues

Two caller functions pass distinct stack-local objects and distinct values to the same helper. The helper writes its second argument through RCX+8. This fixture checks that interprocedural memory resolution retains each callsite's own stack activation and scalar argument instead of cross-merging equal offsets.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `shared-callee-distinct-stack-objects-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 27 / 42 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 3 |
| Call input / return queries | 6 / 2 |
| Relations / fields / type uses / frontiers | 150 / 7 / 152 / 0 |
| Source instructions / exact encodings / observed bytes | 27 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `stack_object_owner_A` | 0 / 15 | 0 B | partial | `unavailable` | 0 |
| `stack_object_owner_B` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `shared_stack_object_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `stack_object_owner_A` at `ram:0xa21a00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_object_owner_B` at `ram:0xa21b00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `shared_stack_object_writer` at `ram:0xa21c00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function stack_object_owner_A

Entry: `ram:0xa21a00`; graph revision: 1; operations: 15; values: 21.

### Independent source-model oracle

```c
void shared_stack_object_writer(unsigned char *, unsigned int);
unsigned int stack_object_owner_A(void) {
    unsigned char local_object[0x20];
    shared_stack_object_writer(local_object, 0xa1);
    unsigned int first = *(unsigned int *)(local_object + 8);
    shared_stack_object_writer(local_object, 0xc3);
    unsigned int second = *(unsigned int *)(local_object + 8);
    return first + second;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21a00 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21a01 | 0 | INT_ADD | unique:0xa21b00:8 | register:0x20:8, const:0x18:8 |
| ram:0xa21a02 | 0 | COPY | register:0x8:8 | unique:0xa21b00:8 |
| ram:0xa21a03 | 0 | COPY | register:0x10:8 | const:0xa1:8 |
| ram:0xa21a04 | 0 | CALL | - | const:0xa21c00:8, register:0x8:8, register:0x10:8 |
| ram:0xa21a05 | 0 | INT_ADD | unique:0xa21b08:8 | unique:0xa21b00:8, const:0x8:8 |
| ram:0xa21a06 | 0 | LOAD | unique:0xa21b10:4 | const:0x1:8, unique:0xa21b08:8 |
| ram:0xa21a07 | 0 | COPY | register:0x8:8 | unique:0xa21b00:8 |
| ram:0xa21a08 | 0 | COPY | register:0x10:8 | const:0xc3:8 |
| ram:0xa21a09 | 0 | CALL | - | const:0xa21c00:8, register:0x8:8, register:0x10:8 |
| ram:0xa21a0a | 0 | INT_ADD | unique:0xa21b08:8 | unique:0xa21b00:8, const:0x8:8 |
| ram:0xa21a0b | 0 | LOAD | unique:0xa21b18:4 | const:0x1:8, unique:0xa21b08:8 |
| ram:0xa21a0c | 0 | INT_ADD | unique:0xa21b20:4 | unique:0xa21b10:4, unique:0xa21b18:4 |
| ram:0xa21a0d | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21a0e | 0 | RETURN | - | unique:0xa21b20:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 7 | 4 bytes | read | -24 | yes |
| 2 | 12 | 4 bytes | read | -24 | yes |

## Function stack_object_owner_B

Entry: `ram:0xa21b00`; graph revision: 2; operations: 9; values: 15.

### Independent source-model oracle

```c
void shared_stack_object_writer(unsigned char *, unsigned int);
unsigned int stack_object_owner_B(void) {
    unsigned char local_object[0x20];
    shared_stack_object_writer(local_object, 0xb2);
    return *(unsigned int *)(local_object + 8);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21b00 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21b01 | 0 | INT_ADD | unique:0xa21c00:8 | register:0x20:8, const:0x18:8 |
| ram:0xa21b02 | 0 | COPY | register:0x8:8 | unique:0xa21c00:8 |
| ram:0xa21b03 | 0 | COPY | register:0x10:8 | const:0xb2:8 |
| ram:0xa21b04 | 0 | CALL | - | const:0xa21c00:8, register:0x8:8, register:0x10:8 |
| ram:0xa21b05 | 0 | INT_ADD | unique:0xa21c08:8 | unique:0xa21c00:8, const:0x8:8 |
| ram:0xa21b06 | 0 | LOAD | unique:0xa21c10:4 | const:0x1:8, unique:0xa21c08:8 |
| ram:0xa21b07 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21b08 | 0 | RETURN | - | unique:0xa21c10:4 |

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
| 1 | 7 | 4 bytes | read | -24 | yes |

## Function shared_stack_object_writer

Entry: `ram:0xa21c00`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void shared_stack_object_writer(unsigned char *object, unsigned int value) {
    *(unsigned int *)(object + 8) = value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21c00 | 0 | INT_ADD | unique:0xa21d00:8 | register:0x8:8, const:0x8:8 |
| ram:0xa21c01 | 0 | STORE | - | const:0x1:8, unique:0xa21d00:8, register:0x10:8 |
| ram:0xa21c02 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | write | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O17 (F0/V3), O18 (F0/V4), O22 (F0/V8) |
| 1 | O19 (F0/V5), O31 (F0/V17) |
| 2 | O23 (F0/V9), O35 (F0/V21) |
| 3 | O47 (F1/V3), O48 (F1/V4) |
| 4 | O49 (F1/V5), O56 (F1/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O15, O27 | `integer.constant.quantity_update.v1` |
| 1 | O17, O18, O22 | `copy.same-width.bits.v1` |
| 2 | O19, O31 | `copy.same-width.bits.v1` |
| 3 | O23, O35 | `copy.same-width.bits.v1` |
| 4 | O45, O52 | `integer.constant.quantity_update.v1` |
| 5 | O47, O48 | `copy.same-width.bits.v1` |
| 6 | O49, O56 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | -24 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | -24 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | -24 | 8 bytes | whole access |  | write | integer (subject bits [0,32), 32 bits, may, C3: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true))<br/>integer (subject bits [0,32), 32 bits, may, C4: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)) | `true` | may | prior row #3 / original machine field #3 / source guard context C2 `true` via call O5 / actual O4 / delta -32 |
| G0 | -24 | 8 bytes | whole access |  | write | integer (subject bits [0,32), 32 bits, may, C3: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true))<br/>integer (subject bits [0,32), 32 bits, may, C4: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)) | `true` | may | prior row #3 / original machine field #3 / source guard context C2 `true` via call O10 / actual O8 / delta -32 |
| G1 | -24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | -24 | 8 bytes | whole access |  | write | integer (subject bits [0,32), 32 bits, may, C3: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true))<br/>integer (subject bits [0,32), 32 bits, may, C4: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)) | `true` | may | prior row #3 / original machine field #3 / source guard context C2 `true` via call O5 / actual O4 / delta -32 |
| G2 | 8 | 8 bytes | whole access |  | write | integer (subject bits [0,32), 32 bits, may, C3: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true))<br/>integer (subject bits [0,32), 32 bits, may, C4: callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | -0x18/4B / R / integer<br>-0x18/8B / W | F0, F1, F4, F5 |
| S1 | G1 | 2 | yes | -0x18/4B / R<br>-0x18/8B / W | F2, F6 |
| S2 | G2 | 1 | yes | +0x8/8B / W | F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | stack frame activation | - | F0 / stack_object_owner_A | must |
| G1 | stack frame activation | - | F1 / stack_object_owner_B | must |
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
| G17 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | -0x18 / 4 bytes | `O6 (stack_object_owner_A / op7)` | complete alternatives | `O61 (shared_stack_object_writer / op2)` = `O67 (shared_stack_object_writer / V5)` / contexts C2 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `target(shared_stack_object_writer@ram:10624000) && true` | C0 / `true` | yes |
| G0 | -0x18 / 4 bytes | `O11 (stack_object_owner_A / op12)` | complete alternatives | `O61 (shared_stack_object_writer / op2)` = `O67 (shared_stack_object_writer / V5)` / contexts C2 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `target(shared_stack_object_writer@ram:10624000) && true` | C0 / `true` | yes |
| G1 | -0x18 / 4 bytes | `O42 (stack_object_owner_B / op7)` | complete alternatives | `O61 (shared_stack_object_writer / op2)` = `O67 (shared_stack_object_writer / V5)` / contexts C2 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `target(shared_stack_object_writer@ram:10624000) && true` | C1 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O6 (stack_object_owner_A / op7)` | `O61 (shared_stack_object_writer / op2)` | `O4 (stack_object_owner_A / op5)` | `true` | C21 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R52: `O18 (stack_object_owner_A / V4)` &rarr; `O64 (shared_stack_object_writer / V2)` / may | yes | yes |
| `O11 (stack_object_owner_A / op12)` | `O61 (shared_stack_object_writer / op2)` | `O9 (stack_object_owner_A / op10)` | `true` | C22 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R58: `O22 (stack_object_owner_A / V8)` &rarr; `O64 (shared_stack_object_writer / V2)` / may | yes | yes |
| `O42 (stack_object_owner_B / op7)` | `O61 (shared_stack_object_writer / op2)` | `O40 (stack_object_owner_B / op5)` | `true` | C23 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R66: `O48 (stack_object_owner_B / V4)` &rarr; `O64 (shared_stack_object_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O20 (stack_object_owner_A / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O20 (stack_object_owner_A / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (stack_object_owner_A / op12)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (stack_object_owner_A / op12)` |
| `O24 (stack_object_owner_A / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (stack_object_owner_A / op12)` |
| `O24 (stack_object_owner_A / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (stack_object_owner_A / op12)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O50 (stack_object_owner_B / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O50 (stack_object_owner_B / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O61 (shared_stack_object_writer / op2)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O61 (shared_stack_object_writer / op2)` |
| `O63 (shared_stack_object_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O61 (shared_stack_object_writer / op2)` |
| `O63 (shared_stack_object_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O61 (shared_stack_object_writer / op2)` |
| `O26 (stack_object_owner_A / V12)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O12 (stack_object_owner_A / op13)` |
| `O21 (stack_object_owner_A / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O12 (stack_object_owner_A / op13)` |
| `O25 (stack_object_owner_A / V11)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O12 (stack_object_owner_A / op13)` |
| `O27 (stack_object_owner_A / V13)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O13 (stack_object_owner_A / op14)` |
| `O15 (stack_object_owner_A / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O13 (stack_object_owner_A / op14)` |
| `O52 (stack_object_owner_B / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O43 (stack_object_owner_B / op8)` |
| `O45 (stack_object_owner_B / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O43 (stack_object_owner_B / op8)` |
| `O20 (stack_object_owner_A / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O24 (stack_object_owner_A / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (stack_object_owner_A / op12)` |
| `O32 (stack_object_owner_A / V18)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (stack_object_owner_A / op5)` |
| `O32 (stack_object_owner_A / V18)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O9 (stack_object_owner_A / op10)` |
| `O50 (stack_object_owner_B / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O57 (stack_object_owner_B / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O40 (stack_object_owner_B / op5)` |
| `O63 (shared_stack_object_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O61 (shared_stack_object_writer / op2)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O18 (stack_object_owner_A / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O22 (stack_object_owner_A / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O48 (stack_object_owner_B / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O61 (shared_stack_object_writer / op2)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O15 (stack_object_owner_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true)` | `O9 (stack_object_owner_A / op10)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O45 (stack_object_owner_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (target(shared_stack_object_writer@ram:10624000) && true)` | `O40 (stack_object_owner_B / op5)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O2 (stack_object_owner_A / op3)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O7 (stack_object_owner_A / op8)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O38 (stack_object_owner_B / op3)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O18 (stack_object_owner_A / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O22 (stack_object_owner_A / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O48 (stack_object_owner_B / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O18 (stack_object_owner_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (stack_object_owner_A / op3)` |
| `O22 (stack_object_owner_A / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (stack_object_owner_A / op8)` |
| `O20 (stack_object_owner_A / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O24 (stack_object_owner_A / V10)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O11 (stack_object_owner_A / op12)` |
| `O18 (stack_object_owner_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O2 (stack_object_owner_A / op3)` |
| `O22 (stack_object_owner_A / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O7 (stack_object_owner_A / op8)` |
| `O18 (stack_object_owner_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O2 (stack_object_owner_A / op3)` |
| `O22 (stack_object_owner_A / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O7 (stack_object_owner_A / op8)` |
| `O18 (stack_object_owner_A / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O2 (stack_object_owner_A / op3)` |
| `O22 (stack_object_owner_A / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O7 (stack_object_owner_A / op8)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O48 (stack_object_owner_B / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O38 (stack_object_owner_B / op3)` |
| `O50 (stack_object_owner_B / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O48 (stack_object_owner_B / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O38 (stack_object_owner_B / op3)` |
| `O48 (stack_object_owner_B / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O38 (stack_object_owner_B / op3)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O2 (stack_object_owner_A / op3)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O7 (stack_object_owner_A / op8)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O38 (stack_object_owner_B / op3)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O63 (shared_stack_object_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O61 (shared_stack_object_writer / op2)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O4 (stack_object_owner_A / op5)` |
| `O28 (stack_object_owner_A / V14)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O53 (stack_object_owner_B / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O16 (stack_object_owner_A / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true)` | `O9 (stack_object_owner_A / op10)` |
| `O46 (stack_object_owner_B / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (target(shared_stack_object_writer@ram:10624000) && true)` | `O40 (stack_object_owner_B / op5)` |
| `O63 (shared_stack_object_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O63 (shared_stack_object_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O63 (shared_stack_object_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O5 (stack_object_owner_A / op6)` |
| `O17 (stack_object_owner_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O5 (stack_object_owner_A / op6)` |
| `O47 (stack_object_owner_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O41 (stack_object_owner_B / op6)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O64 (shared_stack_object_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O60 (shared_stack_object_writer / op1)` |
| `O20 (stack_object_owner_A / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O5 (stack_object_owner_A / op6)` |
| `O20 (stack_object_owner_A / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O5 (stack_object_owner_A / op6)` |
| `O24 (stack_object_owner_A / V10)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O10 (stack_object_owner_A / op11)` |
| `O24 (stack_object_owner_A / V10)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O10 (stack_object_owner_A / op11)` |
| `O27 (stack_object_owner_A / V13)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true)` | `O13 (stack_object_owner_A / op14)` |
| `O50 (stack_object_owner_B / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O41 (stack_object_owner_B / op6)` |
| `O52 (stack_object_owner_B / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (target(shared_stack_object_writer@ram:10624000) && true)` | `O43 (stack_object_owner_B / op8)` |
| `O16 (stack_object_owner_A / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O6 (stack_object_owner_A / op7)` |
| `O46 (stack_object_owner_B / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O42 (stack_object_owner_B / op7)` |
| `O67 (shared_stack_object_writer / V5)` | integer | 32 bits | [0,32) | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O6 (stack_object_owner_A / op7)` |
| `O67 (shared_stack_object_writer / V5)` | integer | 32 bits | [0,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O11 (stack_object_owner_A / op12)` |
| `O19 (stack_object_owner_A / V5)` | integer | 32 bits | [0,32) | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O19 (stack_object_owner_A / V5)` |
| `O23 (stack_object_owner_A / V9)` | integer | 32 bits | [0,32) | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O23 (stack_object_owner_A / V9)` |
| `O49 (stack_object_owner_B / V5)` | integer | 32 bits | [0,32) | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O49 (stack_object_owner_B / V5)` |
| `O23 (stack_object_owner_A / V9)` | integer | 32 bits | [0,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O9 (stack_object_owner_A / op10)` |
| `O49 (stack_object_owner_B / V5)` | integer | 32 bits | [0,32) | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O40 (stack_object_owner_B / op5)` |
| `O19 (stack_object_owner_A / V5)` | integer | 32 bits | [0,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O19 (stack_object_owner_A / V5)` |
| `O49 (stack_object_owner_B / V5)` | integer | 32 bits | [0,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O49 (stack_object_owner_B / V5)` |
| `O31 (stack_object_owner_A / V17)` | integer | 32 bits | [0,32) | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O3 (stack_object_owner_A / op4)` |
| `O35 (stack_object_owner_A / V21)` | integer | 32 bits | [0,32) | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O8 (stack_object_owner_A / op9)` |
| `O56 (stack_object_owner_B / V12)` | integer | 32 bits | [0,32) | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | `O39 (stack_object_owner_B / op4)` |
| `O35 (stack_object_owner_A / V21)` | integer | 32 bits | [0,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O8 (stack_object_owner_A / op9)` |
| `O56 (stack_object_owner_B / V12)` | integer | 32 bits | [0,32) | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | `O39 (stack_object_owner_B / op4)` |
| `O31 (stack_object_owner_A / V17)` | integer | 32 bits | [0,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O3 (stack_object_owner_A / op4)` |
| `O56 (stack_object_owner_B / V12)` | integer | 32 bits | [0,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | `O39 (stack_object_owner_B / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #3 / local observation / shared_stack_object_writer / G2 +0x8 / 8 bytes / operation shared_stack_object_writer O2 / constant address / original guard C2 `true` | field #4 / stack_object_owner_A / G0 -0x18 / 8 bytes (delta -0x20, may; constant address; context C18: true) | stack_object_owner_A O4 -> shared_stack_object_writer O2 | C3 / stack_object_owner_A / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` |
| field #3 / local observation / shared_stack_object_writer / G2 +0x8 / 8 bytes / operation shared_stack_object_writer O2 / constant address / original guard C2 `true` | field #5 / stack_object_owner_A / G0 -0x18 / 8 bytes (delta -0x20, may; constant address; context C19: true) | stack_object_owner_A O8 -> shared_stack_object_writer O2 | C4 / stack_object_owner_A / `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` |
| field #3 / local observation / shared_stack_object_writer / G2 +0x8 / 8 bytes / operation shared_stack_object_writer O2 / constant address / original guard C2 `true` | field #6 / stack_object_owner_B / G1 -0x18 / 8 bytes (delta -0x20, may; constant address; context C20: true) | stack_object_owner_B O4 -> shared_stack_object_writer O2 | C6 / stack_object_owner_B / `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O64 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F0 | O64 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F0 | O15 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F1 | O64 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F1 | O45 | - | - | No typed atoms | - | - | - | - |
| C21 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |
| C22 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |
| C23 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C18 | C2 | shared_stack_object_writer / F2 | `true` |
| C18 | C3 | stack_object_owner_A / F0 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` |
| C19 | C2 | shared_stack_object_writer / F2 | `true` |
| C19 | C4 | stack_object_owner_A / F0 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` |
| C20 | C2 | shared_stack_object_writer / F2 | `true` |
| C20 | C6 | stack_object_owner_B / F1 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O15["F0 / V1"]
  O16["F0 / V2"]
  O17["F0 / V3"]
  O18["F0 / V4"]
  O19["F0 / V5"]
  O20["F0 / V6"]
  O21["F0 / V7"]
  O22["F0 / V8"]
  O23["F0 / V9"]
  O24["F0 / V10"]
  O25["F0 / V11"]
  O26["F0 / V12"]
  O27["F0 / V13"]
  O28["F0 / V14"]
  O29["F0 / V15"]
  O30["F0 / V16"]
  O31["F0 / V17"]
  O33["F0 / V19"]
  O34["F0 / V20"]
  O35["F0 / V21"]
  O45["F1 / V1"]
  O46["F1 / V2"]
  O47["F1 / V3"]
  O48["F1 / V4"]
  O49["F1 / V5"]
  O50["F1 / V6"]
  O51["F1 / V7"]
  O52["F1 / V8"]
  O53["F1 / V9"]
  O54["F1 / V10"]
  O55["F1 / V11"]
  O56["F1 / V12"]
  O58["F1 / V14"]
  O59["F1 / V15"]
  O63["F2 / V1"]
  O64["F2 / V2"]
  O65["F2 / V3"]
  O67["F2 / V5"]
  O28 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O16
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O17
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O20
  O28 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O16
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O17
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O24
  O53 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O42| O46
  O46 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O42| O47
  O47 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O42| O50
  O64 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O61| O63
  O19 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary none| O67
  O23 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary none| O67
  O31 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O19
  O35 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O23
  O49 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary none| O67
  O56 -.->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O39| O49
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O16
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O16
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O17
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O17
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O18
  O31 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O19
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O20
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O20
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O21
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O22
  O35 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O23
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O24
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O24
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O25
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O25
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O26
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O26
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O27
  O15 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O13| O27
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O27
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O46
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O46
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O47
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O47
  O47 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O38| O48
  O56 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O39| O49
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O50
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O50
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O42| O51
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O42| O51
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O43| O52
  O45 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O43| O52
  O54 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O43| O52
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O60| O63
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O60| O63
  O18 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O64
  O18 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O64
  O28 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O16
  O16 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O17
  O19 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O67
  O19 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O67
  O22 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O64
  O22 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O64
  O28 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c4 / boundary O9| O16
  O16 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O9| O17
  O23 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O67
  O23 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O67
  O16 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O9| O15
  O16 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O9| O15
  O48 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O40| O64
  O48 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O40| O64
  O53 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c6 / boundary O40| O46
  O46 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c6 / boundary O40| O47
  O49 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O40| O67
  O49 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O40| O67
  O46 -.->|call return / call return transfer / 0..64 to 0..64 / c7 / boundary O40| O45
  O46 -.->|exact bits / call return transfer / 0..64 to 0..64 / c7 / boundary O40| O45
  O17 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2| O18
  O17 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O7| O22
  O47 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O38| O48
  O18 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O64
  O22 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O64
  O16 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O9| O15
  O48 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O40| O64
  O46 -.->|same object / call return transfer / 0..64 to 0..64 / c7 / boundary O40| O45
  O16 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O28
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O17
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O20
  O16 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O28
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O17
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O24
  O46 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O42| O53
  O46 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O42| O47
  O47 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O42| O50
  O64 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O61| O63
  O16 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O28
  O16 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O17
  O16 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O9| O28
  O16 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O9| O17
  O46 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c6 / boundary O40| O53
  O46 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c6 / boundary O40| O47
  O28 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O16
  O28 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O16
  O28 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O16
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O17
  O16 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O17
  O16 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O1| O17
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O20
  O17 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O5| O20
  O17 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O5| O20
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O24
  O17 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O10| O24
  O17 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O10| O24
  O15 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O13| O27
  O53 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O36| O46
  O53 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c6 / boundary O36| O46
  O46 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O37| O47
  O46 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c6 / boundary O37| O47
  O47 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O41| O50
  O47 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O41| O50
  O45 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c7 / boundary O43| O52
  O64 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O60| O63
  O64 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O60| O63
  O64 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O60| O63
  O64 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O60| O63
  O16 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O28
  O16 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O28
  O16 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O28
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O17
  O16 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O17
  O16 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O1| O17
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O20
  O17 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O5| O20
  O17 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O5| O20
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O24
  O17 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O10| O24
  O17 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O10| O24
  O15 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O13| O27
  O46 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O36| O53
  O46 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c6 / boundary O36| O53
  O46 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O37| O47
  O46 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c6 / boundary O37| O47
  O47 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O41| O50
  O47 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O41| O50
  O45 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c7 / boundary O43| O52
  O64 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O60| O63
  O64 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O60| O63
  O64 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O60| O63
  O64 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O60| O63
  O21 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O25
  O67 -.->|exact bits / memory load / 0..32 to 0..32 / c3 / boundary O6| O21
  O67 -.->|exact bits / memory load / 0..32 to 0..32 / c4 / boundary O11| O25
  O67 -.->|exact bits / memory load / 0..32 to 0..32 / c6 / boundary O42| O51
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -56 bytes | address calculation | O28 | unspecified | O16 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 0 | `true` | must | 6 |
| address expression / delta -56 bytes | address calculation | O28 | unspecified | O16 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 0 | `true` | must | 11 |
| address expression / delta -56 bytes | address calculation | O53 | unspecified | O46 | unspecified | 1 | `true` | must | 42 |
| address expression / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 1 | `true` | must | 42 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O50 | unspecified | 1 | `true` | must | 42 |
| address expression / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 2 | `true` | must | 61 |
| exact bits | exact identity | O19 | [0,64) | O67 | [0,64) | - | `true` | may | - |
| exact bits | exact identity | O23 | [0,64) | O67 | [0,64) | - | `true` | may | - |
| exact bits | exact identity | O31 | [0,64) | O19 | [0,64) | - | `true` | may | 3 |
| exact bits | exact identity | O35 | [0,64) | O23 | [0,64) | - | `true` | may | 8 |
| exact bits | exact identity | O49 | [0,64) | O67 | [0,64) | - | `true` | may | - |
| exact bits | exact identity | O56 | [0,64) | O49 | [0,64) | - | `true` | may | 39 |
| computed dependency | address calculation | O28 | unspecified | O16 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O29 | unspecified | O16 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O17 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O30 | unspecified | O17 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O17 | [0,64) | O18 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O31 | [0,64) | O19 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O17 | unspecified | O20 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O33 | unspecified | O20 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O34 | unspecified | O21 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O17 | [0,64) | O22 | [0,64) | - | `true` | must | 7 |
| exact bits | exact identity | O35 | [0,64) | O23 | [0,64) | - | `true` | must | 8 |
| computed dependency | address calculation | O17 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O33 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O34 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O24 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| computed dependency | computed | O21 | unspecified | O26 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O25 | unspecified | O26 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O15 | unspecified | O27 | unspecified | - | `true` | may | 13 |
| semantic quantity | computed | O15 | unspecified | O27 | unspecified | - | `true` | hypothesis | 13 |
| computed dependency | computed | O29 | unspecified | O27 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O53 | unspecified | O46 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O54 | unspecified | O46 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O46 | unspecified | O47 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O55 | unspecified | O47 | unspecified | - | `true` | may | 37 |
| exact bits | exact identity | O47 | [0,64) | O48 | [0,64) | - | `true` | must | 38 |
| exact bits | exact identity | O56 | [0,64) | O49 | [0,64) | - | `true` | must | 39 |
| computed dependency | address calculation | O47 | unspecified | O50 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O58 | unspecified | O50 | unspecified | - | `true` | may | 41 |
| computed dependency | memory load | O59 | unspecified | O51 | unspecified | - | `true` | may | 42 |
| computed dependency | memory load | O50 | unspecified | O51 | unspecified | - | `true` | may | 42 |
| computed dependency | computed | O45 | unspecified | O52 | unspecified | - | `true` | may | 43 |
| semantic quantity | computed | O45 | unspecified | O52 | unspecified | - | `true` | hypothesis | 43 |
| computed dependency | computed | O54 | unspecified | O52 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O64 | unspecified | O63 | unspecified | - | `true` | may | 60 |
| computed dependency | address calculation | O65 | unspecified | O63 | unspecified | - | `true` | may | 60 |
| call argument | call argument transfer | O18 | [0,64) | O64 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O18 | [0,64) | O64 | [0,64) | 3 | `true` | may | 4 |
| address expression / delta -56 bytes | address calculation | O28 | unspecified | O16 | unspecified | 3 | `true` | may | 4 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 3 | `true` | may | 4 |
| call argument | call argument transfer | O19 | [0,64) | O67 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O19 | [0,64) | O67 | [0,64) | 3 | `true` | may | 4 |
| call argument | call argument transfer | O22 | [0,64) | O64 | [0,64) | 4 | `true` | may | 9 |
| exact bits | call argument transfer | O22 | [0,64) | O64 | [0,64) | 4 | `true` | may | 9 |
| address expression / delta -56 bytes | address calculation | O28 | unspecified | O16 | unspecified | 4 | `true` | may | 9 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 4 | `true` | may | 9 |
| call argument | call argument transfer | O23 | [0,64) | O67 | [0,64) | 4 | `true` | may | 9 |
| exact bits | call argument transfer | O23 | [0,64) | O67 | [0,64) | 4 | `true` | may | 9 |
| call return | call return transfer | O16 | [0,64) | O15 | [0,64) | 5 | `target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true` | may | 9 |
| exact bits | call return transfer | O16 | [0,64) | O15 | [0,64) | 5 | `target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true` | may | 9 |
| call argument | call argument transfer | O48 | [0,64) | O64 | [0,64) | 6 | `true` | may | 40 |
| exact bits | call argument transfer | O48 | [0,64) | O64 | [0,64) | 6 | `true` | may | 40 |
| address expression / delta -56 bytes | address calculation | O53 | unspecified | O46 | unspecified | 6 | `true` | may | 40 |
| address expression / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 6 | `true` | may | 40 |
| call argument | call argument transfer | O49 | [0,64) | O67 | [0,64) | 6 | `true` | may | 40 |
| exact bits | call argument transfer | O49 | [0,64) | O67 | [0,64) | 6 | `true` | may | 40 |
| call return | call return transfer | O46 | [0,64) | O45 | [0,64) | 7 | `target(shared_stack_object_writer@ram:10624000) && true` | may | 40 |
| exact bits | call return transfer | O46 | [0,64) | O45 | [0,64) | 7 | `target(shared_stack_object_writer@ram:10624000) && true` | may | 40 |
| same object | exact identity | O17 | [0,64) | O18 | [0,64) | - | `true` | must | 2 |
| same object | exact identity | O17 | [0,64) | O22 | [0,64) | - | `true` | must | 7 |
| same object | exact identity | O47 | [0,64) | O48 | [0,64) | - | `true` | must | 38 |
| same object | call argument transfer | O18 | [0,64) | O64 | [0,64) | 3 | `true` | may | 4 |
| same object | call argument transfer | O22 | [0,64) | O64 | [0,64) | 4 | `true` | may | 9 |
| same object | call return transfer | O16 | [0,64) | O15 | [0,64) | 5 | `target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true` | may | 9 |
| same object | call argument transfer | O48 | [0,64) | O64 | [0,64) | 6 | `true` | may | 40 |
| same object | call return transfer | O46 | [0,64) | O45 | [0,64) | 7 | `target(shared_stack_object_writer@ram:10624000) && true` | may | 40 |
| subobject / delta +56 bytes | address calculation | O16 | unspecified | O28 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +56 bytes | address calculation | O16 | unspecified | O28 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +56 bytes | address calculation | O46 | unspecified | O53 | unspecified | 1 | `true` | must | 42 |
| subobject / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 1 | `true` | must | 42 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O50 | unspecified | 1 | `true` | must | 42 |
| subobject / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 2 | `true` | must | 61 |
| subobject / delta +56 bytes | address calculation | O16 | unspecified | O28 | unspecified | 3 | `true` | may | 4 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 3 | `true` | may | 4 |
| subobject / delta +56 bytes | address calculation | O16 | unspecified | O28 | unspecified | 4 | `true` | may | 9 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 4 | `true` | may | 9 |
| subobject / delta +56 bytes | address calculation | O46 | unspecified | O53 | unspecified | 6 | `true` | may | 40 |
| subobject / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 6 | `true` | may | 40 |
| address expression / delta -56 bytes | address calculation | O28 | unspecified | O16 | unspecified | 0 | `true` | must | 0 |
| address expression / delta -56 bytes | address calculation | O28 | unspecified | O16 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 0 |
| address expression / delta -56 bytes | address calculation | O28 | unspecified | O16 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 0 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 1 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 1 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 5 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 5 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 10 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 10 |
| address expression / delta +56 bytes | address calculation | O15 | unspecified | O27 | unspecified | 5 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true)` | may | 13 |
| address expression / delta -56 bytes | address calculation | O53 | unspecified | O46 | unspecified | 1 | `true` | must | 36 |
| address expression / delta -56 bytes | address calculation | O53 | unspecified | O46 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 36 |
| address expression / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 1 | `true` | must | 37 |
| address expression / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 37 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O50 | unspecified | 1 | `true` | must | 41 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O50 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 41 |
| address expression / delta +56 bytes | address calculation | O45 | unspecified | O52 | unspecified | 7 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (target(shared_stack_object_writer@ram:10624000) && true)` | may | 43 |
| address expression / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 2 | `true` | must | 60 |
| address expression / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 60 |
| address expression / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 60 |
| address expression / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 60 |
| subobject / delta +56 bytes | address calculation | O16 | unspecified | O28 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +56 bytes | address calculation | O16 | unspecified | O28 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 0 |
| subobject / delta +56 bytes | address calculation | O16 | unspecified | O28 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 0 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 1 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O17 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 1 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 5 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O20 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 5 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 10 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O24 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 10 |
| subobject / delta +56 bytes | address calculation | O15 | unspecified | O27 | unspecified | 5 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (target(shared_stack_object_writer@ram:10624000) && target(shared_stack_object_writer@ram:10624000) && true)` | may | 13 |
| subobject / delta +56 bytes | address calculation | O46 | unspecified | O53 | unspecified | 1 | `true` | must | 36 |
| subobject / delta +56 bytes | address calculation | O46 | unspecified | O53 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 36 |
| subobject / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 1 | `true` | must | 37 |
| subobject / delta +24 bytes | address calculation | O46 | unspecified | O47 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 37 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O50 | unspecified | 1 | `true` | must | 41 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O50 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 41 |
| subobject / delta +56 bytes | address calculation | O45 | unspecified | O52 | unspecified | 7 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (target(shared_stack_object_writer@ram:10624000) && true)` | may | 43 |
| subobject / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 2 | `true` | must | 60 |
| subobject / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 3 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=5) && (true)` | may | 60 |
| subobject / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 4 | `callsite(psm-function-sha256-v1-0cf7b405020dab3f105303d775df58fecbb3eba2d535e5b0210918c32e331314,op=10) && (true)` | may | 60 |
| subobject / delta +8 bytes | address calculation | O64 | unspecified | O63 | unspecified | 6 | `callsite(psm-function-sha256-v1-4d89fb097956df166453eb50311f709cab2938e8b0082f160c4faa191d1713db,op=5) && (true)` | may | 60 |
| compatible type | unspecified | O21 | unspecified | O25 | unspecified | - | `true` | may | - |
| exact bits | memory load | O67 | [0,32) | O21 | [0,32) | 3 | `target(shared_stack_object_writer@ram:10624000) && true` | may | 6 |
| exact bits | memory load | O67 | [0,32) | O25 | [0,32) | 4 | `target(shared_stack_object_writer@ram:10624000) && true` | may | 11 |
| exact bits | memory load | O67 | [0,32) | O51 | [0,32) | 6 | `target(shared_stack_object_writer@ram:10624000) && true` | may | 42 |

## Independent machine oracle

### MUST

- Each caller has a complete exact coordinate owned by its own stack frame.
- Both A callsites and B's callsite reach the same callee STORE with their own scalar argument.
- A's second complete write supersedes its first memory epoch; B remains a distinct stack owner.

### MAY

- The stack binding is exact only on each proven caller-to-helper route.

### MUST NOT

- A's first call remains the current memory definition after A's second complete helper write.
- Equal RSP-relative offsets in different caller activations denote one shared object.

## Unresolved frontiers

No unresolved frontiers were returned.


## Callsite-specific stack memory epochs at a shared helper

The same static helper STORE is reached at three callsites: caller A writes `0xa1`, then writes `0xc3` to the same local field; caller B writes `0xb2` to a different stack object at the same frame-relative offset. Each post-call LOAD is a complete MUST memory route with the CALL for its current epoch and the shared STORE provenance. The second A call must supersede A's first value while B remains a separate owner. The objects begin at entry RSP-0x20 and their fields are at entry RSP-0x18.

```mermaid
flowchart LR
  subgraph A["Caller A activation"]
    AObject["stack object at RSP-0x20"]
    AValue1["RDX actual = 0xa1"]
    ACall1["CALL site A1"]
    ALoad1["LOAD after A1"]
    AValue2["RDX actual = 0xc3"]
    ACall2["CALL site A2"]
    ALoad2["LOAD after A2"]
    AObject -->|RCX pointer| ACall1
    AValue1 -->|RDX argument| ACall1
    AObject -->|same RCX pointer| ACall2
    AValue2 -->|RDX argument| ACall2
  end
  subgraph B["Caller B activation"]
    BObject["stack object at RSP-0x20"]
    BValue["RDX actual = 0xb2"]
    BCall["CALL site B"]
    BLoad["LOAD entry RSP-0x18 / object B + 8"]
    BObject -->|RCX pointer| BCall
    BValue -->|RDX argument| BCall
  end
  Shared["one shared helper function"]
  Store["one static STORE at RCX + 8"]
  ACall1 -->|direct invocation A1| Shared
  ACall2 -->|direct invocation A2| Shared
  BCall -->|direct invocation B| Shared
  Shared --> Store
  Store -->|A1 epoch: 0xa1| ALoad1
  Store -->|A2 epoch: 0xc3 supersedes A1| ALoad2
  Store -->|B call context: object B + 8| BLoad
```
