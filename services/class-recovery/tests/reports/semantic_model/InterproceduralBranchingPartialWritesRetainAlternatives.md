# InterproceduralBranchingPartialWritesRetainAlternatives

The caller stores `0x11223344`, then invokes a callee that writes `0x88` to byte 0 or `0x99` to byte 2. The post-call dword has two guarded values; every untouched byte comes from the caller's prior STORE.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `interprocedural-branch-memory-epochs-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 18 / 28 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 54 / 6 / 67 / 0 |
| Source instructions / exact encodings / observed bytes | 7 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `branching_partial_memory_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `branching_partial_memory_writer` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `branching_partial_memory_reader` at `ram:0x82b000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `branching_partial_memory_writer` at `ram:0x82b800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function branching_partial_memory_reader

Entry: `ram:0x82b000`; graph revision: 2; operations: 9; values: 15.

### Independent source-model oracle

```c
unsigned int read_after_branching_write(void) {
    Record local;
    Record *p = &local;
    *(unsigned int *)((unsigned char *)p + 4) = 0x11223344;
    branching_partial_write(p, selector);
    return *(unsigned int *)((unsigned char *)p + 4);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82b000 | 0 | INT_ADD | unique:0x82b120:8 | register:0x20:8, const:0x100:8 |
| ram:0x82b000 | 1 | INT_ADD | unique:0x82b100:8 | register:0x20:8, const:0x104:8 |
| ram:0x82b000 | 2 | STORE | - | const:0x1:8, unique:0x82b100:8, const:0x11223344:4 |
| ram:0x82b000 | 3 | COPY | register:0x8:8 | unique:0x82b120:8 |
| ram:0x82b001 | 0 | CALL | - | const:0x82b800:8, register:0x8:8, register:0x10:8 |
| ram:0x82b002 | 0 | INT_ADD | unique:0x82b108:8 | register:0x20:8, const:0x104:8 |
| ram:0x82b002 | 1 | LOAD | unique:0x82b110:4 | const:0x1:8, unique:0x82b108:8 |
| ram:0x82b002 | 2 | COPY | register:0x0:4 | unique:0x82b110:4 |
| ram:0x82b002 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 4 bytes | write | 260 | no |
| 2 | 7 | 4 bytes | read | 260 | yes |

## Function branching_partial_memory_writer

Entry: `ram:0x82b800`; graph revision: 1; operations: 9; values: 13.

### Independent source-model oracle

```c
void branching_partial_write(Record *p, unsigned long long selector) {
    if (selector != 0) {
        *((unsigned char *)p + 6) = 0x99;
    } else {
        *((unsigned char *)p + 4) = 0x88;
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82b800 | 0 | INT_NOTEQUAL | unique:0x82b900:1 | register:0x10:8, const:0x0:8 |
| ram:0x82b800 | 1 | CBRANCH | - | const:0x82b803:8, unique:0x82b900:1 |
| ram:0x82b801 | 0 | INT_ADD | unique:0x82b908:8 | register:0x8:8, const:0x4:8 |
| ram:0x82b801 | 1 | STORE | - | const:0x1:8, unique:0x82b908:8, const:0x88:1 |
| ram:0x82b801 | 2 | BRANCH | - | const:0x82b805:8 |
| ram:0x82b803 | 0 | INT_ADD | unique:0x82b910:8 | register:0x8:8, const:0x6:8 |
| ram:0x82b803 | 1 | STORE | - | const:0x1:8, unique:0x82b910:8, const:0x99:1 |
| ram:0x82b803 | 2 | BRANCH | - | const:0x82b805:8 |
| ram:0x82b805 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `register:16:8 != const:0:8` | no |
| 3 | 1 | 2 | `register:16:8 == const:0:8` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 4 | 1 bytes | write | 4 | no |
| 2 | 7 | 1 bytes | write | 6 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O10 (F0/V2), O12 (F0/V4) |
| 1 | O14 (F0/V6), O15 (F0/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O10, O12 | `copy.same-width.bits.v1` |
| 1 | O14, O15 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 260 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G0 | 260 | 1 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:0:8)` | may | prior row #2 / original machine field #2 / source guard context C1 `(true && register:16:8 == const:0:8)` via call O5 / actual O4 / delta 256 |
| G0 | 262 | 1 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 != const:0:8)` | may | prior row #3 / original machine field #3 / source guard context C2 `(true && register:16:8 != const:0:8)` via call O5 / actual O4 / delta 256 |
| G1 | 260 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 4 | 1 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 == const:0:8)` | must | machine observation |
| G2 | 6 | 1 bytes | whole access |  | write | unknown (no typed use) | `(true && register:16:8 != const:0:8)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 3 | yes | +0x104/1B / W<br>+0x104/4B / W<br>+0x106/1B / W | F0, F4, F5 |
| S1 | G1 | 1 | yes | +0x104/4B / R | F1 |
| S2 | G2 | 2 | yes | +0x4/1B / W<br>+0x6/1B / W | F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G1 | +0x104 / 4 bytes | `O6 (branching_partial_memory_reader / op7)` | complete alternatives | `O2 (branching_partial_memory_reader / op3)` = `O20 (branching_partial_memory_reader / V12)` / contexts C0 / source bits [0,16) &rarr; memory bits [0,16), source bits [24,32) &rarr; memory bits [24,32)<br>`O30 (branching_partial_memory_writer / op7)` = `O45 (branching_partial_memory_writer / V13)` / contexts C2 / source bits [0,8) &rarr; memory bits [16,24) (`0x11993344`) / may / guard `(target(branching_partial_memory_writer@ram:8566784) && register:16:8 != const:0:8)`<br>`O27 (branching_partial_memory_writer / op4)` = `O42 (branching_partial_memory_writer / V10)` / contexts C1 / source bits [0,8) &rarr; memory bits [0,8)<br>`O2 (branching_partial_memory_reader / op3)` = `O20 (branching_partial_memory_reader / V12)` / contexts C0 / source bits [8,32) &rarr; memory bits [8,32) (`0x11223388`) / may / guard `(target(branching_partial_memory_writer@ram:8566784) && register:16:8 == const:0:8)` | C0 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O6 (branching_partial_memory_reader / op7)` | `O2 (branching_partial_memory_reader / op3)<br>O30 (branching_partial_memory_writer / op7)` | `O4 (branching_partial_memory_reader / op5)` | `true` | C17 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | - | memory base `register:0x20:8` +0x104 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R20: `O12 (branching_partial_memory_reader / V4)` &rarr; `O39 (branching_partial_memory_writer / V7)` / may | yes | yes |
| `O6 (branching_partial_memory_reader / op7)` | `O27 (branching_partial_memory_writer / op4)<br>O2 (branching_partial_memory_reader / op3)` | `O4 (branching_partial_memory_reader / op5)` | `true` | C17 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | - | memory base `register:0x20:8` +0x104 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R20: `O12 (branching_partial_memory_reader / V4)` &rarr; `O39 (branching_partial_memory_writer / V7)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O16 (branching_partial_memory_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (branching_partial_memory_reader / op3)` |
| `O16 (branching_partial_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (branching_partial_memory_reader / op3)` |
| `O11 (branching_partial_memory_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (branching_partial_memory_reader / op3)` |
| `O11 (branching_partial_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (branching_partial_memory_reader / op3)` |
| `O9 (branching_partial_memory_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (branching_partial_memory_reader / op7)` |
| `O9 (branching_partial_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (branching_partial_memory_reader / op7)` |
| `O13 (branching_partial_memory_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (branching_partial_memory_reader / op7)` |
| `O13 (branching_partial_memory_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (branching_partial_memory_reader / op7)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O27 (branching_partial_memory_writer / op4)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O27 (branching_partial_memory_writer / op4)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O27 (branching_partial_memory_writer / op4)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O27 (branching_partial_memory_writer / op4)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O30 (branching_partial_memory_writer / op7)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O30 (branching_partial_memory_writer / op7)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O30 (branching_partial_memory_writer / op7)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O30 (branching_partial_memory_writer / op7)` |
| `O33 (branching_partial_memory_writer / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O24 (branching_partial_memory_writer / op1)` |
| `O36 (branching_partial_memory_writer / V4)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O24 (branching_partial_memory_writer / op1)` |
| `O33 (branching_partial_memory_writer / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O25 (branching_partial_memory_writer / op2)` |
| `O11 (branching_partial_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (branching_partial_memory_reader / op3)` |
| `O13 (branching_partial_memory_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (branching_partial_memory_reader / op7)` |
| `O21 (branching_partial_memory_reader / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (branching_partial_memory_reader / op5)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:16:8 == const:0:8)` | `O27 (branching_partial_memory_writer / op4)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `(true && register:16:8 != const:0:8)` | `O30 (branching_partial_memory_writer / op7)` |
| `O10 (branching_partial_memory_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O4 (branching_partial_memory_reader / op5)` |
| `O12 (branching_partial_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O4 (branching_partial_memory_reader / op5)` |
| `O16 (branching_partial_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (branching_partial_memory_reader / op3)` |
| `O9 (branching_partial_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (branching_partial_memory_reader / op7)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:16:8 == const:0:8)` | `O27 (branching_partial_memory_writer / op4)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `(true && register:16:8 != const:0:8)` | `O30 (branching_partial_memory_writer / op7)` |
| `O12 (branching_partial_memory_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O3 (branching_partial_memory_reader / op4)` |
| `O10 (branching_partial_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O3 (branching_partial_memory_reader / op4)` |
| `O12 (branching_partial_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O4 (branching_partial_memory_reader / op5)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O4 (branching_partial_memory_reader / op5)` |
| `O16 (branching_partial_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O4 (branching_partial_memory_reader / op5)` |
| `O10 (branching_partial_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O3 (branching_partial_memory_reader / op4)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `(true && register:16:8 == const:0:8)` | `O27 (branching_partial_memory_writer / op4)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `(true && register:16:8 != const:0:8)` | `O30 (branching_partial_memory_writer / op7)` |
| `O16 (branching_partial_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O4 (branching_partial_memory_reader / op5)` |
| `O22 (branching_partial_memory_reader / V14)` | integer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O4 (branching_partial_memory_reader / op5)` |
| `O10 (branching_partial_memory_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (branching_partial_memory_reader / op1)` |
| `O11 (branching_partial_memory_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | `O1 (branching_partial_memory_reader / op2)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `(true && register:16:8 == const:0:8)` | `O26 (branching_partial_memory_writer / op3)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O26 (branching_partial_memory_writer / op3)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | `O26 (branching_partial_memory_writer / op3)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | `O29 (branching_partial_memory_writer / op6)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `(true && register:16:8 != const:0:8)` | `O29 (branching_partial_memory_writer / op6)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C14 / `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 != const:0:8))` | `O29 (branching_partial_memory_writer / op6)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `(true && register:16:8 == const:0:8)` | `O26 (branching_partial_memory_writer / op3)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O26 (branching_partial_memory_writer / op3)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | `O26 (branching_partial_memory_writer / op3)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | `O29 (branching_partial_memory_writer / op6)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(true && register:16:8 != const:0:8)` | `O29 (branching_partial_memory_writer / op6)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C14 / `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 != const:0:8))` | `O29 (branching_partial_memory_writer / op6)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C8 / `(true && register:16:8 == const:0:8)` | `O26 (branching_partial_memory_writer / op3)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C9 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O26 (branching_partial_memory_writer / op3)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C10 / `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | `O26 (branching_partial_memory_writer / op3)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C12 / `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | `O29 (branching_partial_memory_writer / op6)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C13 / `(true && register:16:8 != const:0:8)` | `O29 (branching_partial_memory_writer / op6)` |
| `O39 (branching_partial_memory_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C14 / `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 != const:0:8))` | `O29 (branching_partial_memory_writer / op6)` |
| `O16 (branching_partial_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O0 (branching_partial_memory_reader / op1)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `(true && register:16:8 == const:0:8)` | `O26 (branching_partial_memory_writer / op3)` |
| `O34 (branching_partial_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O26 (branching_partial_memory_writer / op3)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C12 / `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | `O29 (branching_partial_memory_writer / op6)` |
| `O35 (branching_partial_memory_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `(true && register:16:8 != const:0:8)` | `O29 (branching_partial_memory_writer / op6)` |
| `O16 (branching_partial_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C0 / `true` | `O0 (branching_partial_memory_reader / op1)` |
| `O12 (branching_partial_memory_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (branching_partial_memory_reader / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / branching_partial_memory_writer / G2 +0x4 / 1 bytes / operation branching_partial_memory_writer O4 / constant address / original guard C1 `(true && register:16:8 == const:0:8)` | field #4 / branching_partial_memory_reader / G0 +0x104 / 1 bytes (delta +0x100, may; constant address; context C15: (true && register:16:8 == const:0:8)) | branching_partial_memory_reader O4 -> branching_partial_memory_writer O7 | C3 / branching_partial_memory_reader / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` |
| field #3 / local observation / branching_partial_memory_writer / G2 +0x6 / 1 bytes / operation branching_partial_memory_writer O7 / constant address / original guard C2 `(true && register:16:8 != const:0:8)` | field #5 / branching_partial_memory_reader / G0 +0x106 / 1 bytes (delta +0x100, may; constant address; context C16: (true && register:16:8 != const:0:8)) | branching_partial_memory_reader O4 -> branching_partial_memory_writer O7 | C3 / branching_partial_memory_reader / `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | - | B1 | e3 | `==` | O36 (64) | O37 (64) | O24 | may |
| C2 | 0 | yes | F1 | - | B1 | e2 | `!=` | O36 (64) | O37 (64) | O24 | may |
| C3 | 0 | yes | F0 | O39 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F1 | - | B1 | e3 | `==` | O36 (64) | O37 (64) | O24 | may |
| C8 | 0 | yes | F1 | - | B1 | e3 | `==` | O36 (64) | O37 (64) | O24 | may |
| C9 | 0 | yes | F1 | - | B1 | e2 | `!=` | O36 (64) | O37 (64) | O24 | may |
| C9 | 0 | yes | F1 | - | B1 | e3 | `==` | O36 (64) | O37 (64) | O24 | may |
| C11 | 0 | yes | F1 | - | B1 | e2 | `!=` | O36 (64) | O37 (64) | O24 | may |
| C12 | 0 | yes | F1 | - | B1 | e3 | `==` | O36 (64) | O37 (64) | O24 | may |
| C12 | 0 | yes | F1 | - | B1 | e2 | `!=` | O36 (64) | O37 (64) | O24 | may |
| C13 | 0 | yes | F1 | - | B1 | e2 | `!=` | O36 (64) | O37 (64) | O24 | may |
| C17 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C3 | branching_partial_memory_reader / F0 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` |
| C10 | C7 | branching_partial_memory_writer / F1 | `(true && register:16:8 == const:0:8)` |
| C14 | C3 | branching_partial_memory_reader / F0 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` |
| C14 | C11 | branching_partial_memory_writer / F1 | `(true && register:16:8 != const:0:8)` |
| C15 | C1 | branching_partial_memory_writer / F1 | `(true && register:16:8 == const:0:8)` |
| C15 | C3 | branching_partial_memory_reader / F0 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` |
| C16 | C2 | branching_partial_memory_writer / F1 | `(true && register:16:8 != const:0:8)` |
| C16 | C3 | branching_partial_memory_reader / F0 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O9["F0 / V1"]
  O10["F0 / V2"]
  O11["F0 / V3"]
  O12["F0 / V4"]
  O13["F0 / V5"]
  O14["F0 / V6"]
  O15["F0 / V7"]
  O16["F0 / V8"]
  O17["F0 / V9"]
  O18["F0 / V10"]
  O19["F0 / V11"]
  O22["F0 / V14"]
  O33["F1 / V1"]
  O34["F1 / V2"]
  O35["F1 / V3"]
  O36["F1 / V4"]
  O37["F1 / V5"]
  O39["F1 / V7"]
  O40["F1 / V8"]
  O44["F1 / V12"]
  O16 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O9 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O39 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O34
  O39 -->|address expression / delta +6 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O35
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O10
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O10
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O10 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O12
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O14
  O14 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O15
  O36 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O33
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O33
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O34
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O34
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O35
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O35
  O12 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O39
  O12 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O39
  O16 -.->|address expression / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O10
  O22 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O36
  O22 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O36
  O10 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O12
  O12 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O39
  O16 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O9 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O39 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O34
  O39 -->|subobject / delta +6 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O35
  O16 -.->|subobject / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O10
  O16 -->|address expression / delta +256 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O10
  O16 -.->|address expression / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O10
  O16 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O16 -.->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O11
  O9 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
  O39 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c8 / boundary O26| O34
  O39 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c9 / boundary O26| O34
  O39 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c10 / boundary O26| O34
  O39 -->|address expression / delta +6 bytes / address calculation / unspecified to unspecified / c12 / boundary O29| O35
  O39 -->|address expression / delta +6 bytes / address calculation / unspecified to unspecified / c13 / boundary O29| O35
  O39 -.->|address expression / delta +6 bytes / address calculation / unspecified to unspecified / c14 / boundary O29| O35
  O16 -->|subobject / delta +256 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O10
  O16 -.->|subobject / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O10
  O16 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O16 -.->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O11
  O9 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
  O39 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c8 / boundary O26| O34
  O39 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c9 / boundary O26| O34
  O39 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c10 / boundary O26| O34
  O39 -->|subobject / delta +6 bytes / address calculation / unspecified to unspecified / c12 / boundary O29| O35
  O39 -->|subobject / delta +6 bytes / address calculation / unspecified to unspecified / c13 / boundary O29| O35
  O39 -.->|subobject / delta +6 bytes / address calculation / unspecified to unspecified / c14 / boundary O29| O35
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 1 | `(true && register:16:8 == const:0:8)` | must | 27 |
| address expression / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 2 | `(true && register:16:8 != const:0:8)` | must | 30 |
| computed dependency | address calculation | O16 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O17 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O18 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O10 | [0,64) | O12 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O9 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O18 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O19 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O14 | [0,32) | O15 | [0,32) | - | `true` | must | 7 |
| computed dependency | computed | O36 | unspecified | O33 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O37 | unspecified | O33 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O39 | unspecified | O34 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O40 | unspecified | O34 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O39 | unspecified | O35 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O44 | unspecified | O35 | unspecified | - | `true` | may | 29 |
| call argument | call argument transfer | O12 | [0,64) | O39 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O12 | [0,64) | O39 | [0,64) | 3 | `true` | may | 4 |
| address expression / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `true` | may | 4 |
| call argument | call argument transfer | O22 | [0,64) | O36 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O22 | [0,64) | O36 | [0,64) | 3 | `true` | may | 4 |
| same object | exact identity | O10 | [0,64) | O12 | [0,64) | - | `true` | must | 3 |
| same object | call argument transfer | O12 | [0,64) | O39 | [0,64) | 3 | `true` | may | 4 |
| subobject / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 1 | `(true && register:16:8 == const:0:8)` | must | 27 |
| subobject / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 2 | `(true && register:16:8 != const:0:8)` | must | 30 |
| subobject / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `true` | may | 4 |
| address expression / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | may | 0 |
| address expression / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 3 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | may | 1 |
| address expression / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 8 | `(true && register:16:8 == const:0:8)` | must | 26 |
| address expression / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 9 | `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | must | 26 |
| address expression / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 10 | `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | may | 26 |
| address expression / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 12 | `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | must | 29 |
| address expression / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 13 | `(true && register:16:8 != const:0:8)` | must | 29 |
| address expression / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 14 | `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 != const:0:8))` | may | 29 |
| subobject / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | may | 0 |
| subobject / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 3 | `callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)` | may | 1 |
| subobject / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 8 | `(true && register:16:8 == const:0:8)` | must | 26 |
| subobject / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 9 | `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | must | 26 |
| subobject / delta +4 bytes | address calculation | O39 | unspecified | O34 | unspecified | 10 | `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 == const:0:8))` | may | 26 |
| subobject / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 12 | `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | must | 29 |
| subobject / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 13 | `(true && register:16:8 != const:0:8)` | must | 29 |
| subobject / delta +6 bytes | address calculation | O39 | unspecified | O35 | unspecified | 14 | `(callsite(psm-function-sha256-v1-04740eed8906cc62f1afb10ca23ef817e32c3b0bf2ccd72f2d1c96ffca503aa8,op=5) && (true)) && ((true && register:16:8 != const:0:8))` | may | 29 |

## Independent machine oracle

### MUST

- The memory fact is complete at the join and has two guarded alternatives.
- The alternatives reconstruct `0x11223388` and `0x11993344` from one callee byte and the caller's seed.
- The caller LOAD and callee branch condition have forward/backward DFG traversals beside the explicit interprocedural memory-route visualization.

### MAY

- Each alternative preserves one callee STORE plus exactly the caller bytes not overwritten on that path.

### MUST NOT

- The mutually exclusive byte writes are combined into one value or reported as two unrelated call routes.
- The branch-local guard is erased or cross-combined with the other STORE.

## Unresolved frontiers

No unresolved frontiers were returned.


## Branch-specific memory composition

The graph below shows the exact byte sources for each complete post-call value. Caller bytes outside the callee's one-byte STORE remain from the original dword.

```mermaid
flowchart LR
  Seed["Caller STORE<br/>+0x104 / 4 bytes<br/>0x11223344"]
  Selector{"selector != 0?"}
  WriteHigh["Callee STORE<br/>+0x106 / 1 byte<br/>0x99"]
  WriteLow["Callee STORE<br/>+0x104 / 1 byte<br/>0x88"]
  HighValue["Guard: true<br/>bytes 0,1,3 from caller; byte 2 from callee<br/>LOAD = 0x11993344"]
  LowValue["Guard: false<br/>bytes 1,2,3 from caller; byte 0 from callee<br/>LOAD = 0x11223388"]
  Load["Caller LOAD<br/>+0x104 / 4 bytes"]
  Selector -->|true| WriteHigh
  Selector -->|false| WriteLow
  Seed -->|bytes 0,1,3| HighValue
  WriteHigh -->|byte 2| HighValue
  Seed -->|bytes 1,2,3| LowValue
  WriteLow -->|byte 0| LowValue
  HighValue -->|guarded memory alternative| Load
  LowValue -->|guarded memory alternative| Load
```

## Forward traversal from callee STORE values

The transparent-flow diagrams also start separately at each callee byte value (`0x88` and `0x99`). Each route crosses its witnessed STORE and CALL, reaches only the matching caller LOAD byte, and retains the branch condition that selected that write. The exact projected destinations are bits `[0,8)` and `[16,24)` of the loaded dword.
