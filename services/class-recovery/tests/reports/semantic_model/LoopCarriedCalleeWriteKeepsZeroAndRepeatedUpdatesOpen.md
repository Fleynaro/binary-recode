# LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen

The caller seeds record+0x10 with zero, skips the loop when the incoming count is zero, and otherwise invokes one direct increment helper repeatedly before reading the field. The model keeps zero as a possible zero-iteration source while leaving repeated update history open.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `p4-loop-carried-callee-memory-state-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 22 / 31 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 1 |
| Call input / return queries | 1 / 2 |
| Relations / fields / type uses / frontiers | 51 / 4 / 40 / 7 |
| Source instructions / exact encodings / observed bytes | 22 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `counted_loop_memory_driver` | 0 / 17 | 0 B | partial | `unavailable` | 0 |
| `counted_loop_memory_increment` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `counted_loop_memory_driver` at `ram:0x82c000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.microsoft_x64.counted_loop.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `counted_loop_memory_increment` at `ram:0x82c800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function counted_loop_memory_driver

Entry: `ram:0x82c000`; graph revision: 1; operations: 17; values: 23.

### Independent source-model oracle

```c
struct CounterRecord { unsigned int value_0x10; };
unsigned int counted_loop_memory_driver(CounterRecord *record, unsigned int count) {
    record->value_0x10 = 0;
    while (count != 0) {
        counted_loop_memory_increment(record);
        --count;
    }
    return record->value_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82c000 | 0 | COPY | register:0x38:8 | register:0x8:8 |
| ram:0x82c001 | 0 | COPY | register:0x18:8 | register:0x10:8 |
| ram:0x82c002 | 0 | INT_ADD | unique:0x82c100:8 | register:0x38:8, const:0x10:8 |
| ram:0x82c003 | 0 | STORE | - | const:0x1:8, unique:0x82c100:8, const:0x0:4 |
| ram:0x82c004 | 0 | INT_NOTEQUAL | unique:0x82c108:1 | register:0x18:8, const:0x0:8 |
| ram:0x82c005 | 0 | CBRANCH | - | const:0x82c007:8, unique:0x82c108:1 |
| ram:0x82c006 | 0 | BRANCH | - | const:0x82c00d:8 |
| ram:0x82c007 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x82c008 | 0 | CALL | - | const:0x82c800:8, register:0x8:8 |
| ram:0x82c009 | 0 | INT_SUB | register:0x18:8 | register:0x18:8, const:0x1:8 |
| ram:0x82c00a | 0 | INT_NOTEQUAL | unique:0x82c110:1 | register:0x18:8, const:0x0:8 |
| ram:0x82c00b | 0 | CBRANCH | - | const:0x82c007:8, unique:0x82c110:1 |
| ram:0x82c00c | 0 | BRANCH | - | const:0x82c00d:8 |
| ram:0x82c00d | 0 | INT_ADD | unique:0x82c118:8 | register:0x38:8, const:0x10:8 |
| ram:0x82c00e | 0 | LOAD | unique:0x82c120:4 | const:0x1:8, unique:0x82c118:8 |
| ram:0x82c00f | 0 | COPY | register:0x0:4 | unique:0x82c120:4 |
| ram:0x82c010 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3 / loop header"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  B_F0_6["block 6"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_6
  B_F0_3 -->|e5 / unconditional| B_F0_4
  B_F0_4 -->|e6 / guarded| B_F0_3
  B_F0_4 -->|e7 / guarded| B_F0_5
  B_F0_5 -->|e8 / unconditional| B_F0_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v4[register:24:8] != const:0:8` | no |
| 3 | 1 | 2 | `value:v4[register:24:8] == const:0:8` | no |
| 4 | 2 | 6 | `true` | no |
| 5 | 3 | 4 | `true` | no |
| 6 | 4 | 3 | `value:v8[register:24:8] != const:0:8` | yes |
| 7 | 4 | 5 | `value:v8[register:24:8] == const:0:8` | no |
| 8 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 4 | 4 bytes | write | 16 | no |
| 2 | 15 | 4 bytes | read | 16 | yes |

## Function counted_loop_memory_increment

Entry: `ram:0x82c800`; graph revision: 2; operations: 5; values: 8.

### Independent source-model oracle

```c
void counted_loop_memory_increment(CounterRecord *record) {
    ++record->value_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82c800 | 0 | INT_ADD | unique:0x82c900:8 | register:0x8:8, const:0x10:8 |
| ram:0x82c801 | 0 | LOAD | unique:0x82c908:4 | const:0x1:8, unique:0x82c900:8 |
| ram:0x82c802 | 0 | INT_ADD | unique:0x82c910:4 | unique:0x82c908:4, const:0x1:4 |
| ram:0x82c803 | 0 | STORE | - | const:0x1:8, unique:0x82c900:8, unique:0x82c910:4 |
| ram:0x82c804 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 16 | no |
| 2 | 4 | 4 bytes | write | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O19 (F0/V3), O29 (F0/V13) |
| 1 | O20 (F0/V4), O30 (F0/V14) |
| 2 | O23 (F0/V7), O37 (F0/V21) |
| 3 | O27 (F0/V11), O28 (F0/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O17, O24 | `integer.constant.quantity_update.v1` |
| 1 | O19, O29 | `copy.same-width.bits.v1` |
| 2 | O20, O30 | `copy.same-width.bits.v1` |
| 3 | O23, O37 | `copy.same-width.bits.v1` |
| 4 | O27, O28 | `copy.same-width.bits.v1` |
| 5 | O46, O47 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | unknown | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | integer (32 bits, may)<br/>integer (32 bits, must) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | write | integer (32 bits, may)<br/>integer (32 bits, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / W | F0 |
| S1 | G1 | 1 | yes | +0x10/4B / R | F1 |
| S2 | G2 | 1 | yes | +0x10/4B / RW / integer | F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G1 | +0x10 / 4 bytes | `O14 (counted_loop_memory_driver / op15)` | partial alternatives | `O43 (counted_loop_memory_increment / op4)` = `O47 (counted_loop_memory_increment / V3)` / contexts C2 / source bits [0,32) &rarr; memory bits [0,32) / may / guard `(unknown(memory_path) && unknown(call_context_guard))`<br>`O3 (counted_loop_memory_driver / op4)` = `O33 (counted_loop_memory_driver / V17)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x0`) / may / guard `value:v4[register:24:8] == const:0:8` | C1 / `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | no |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O14 (counted_loop_memory_driver / op15)` | `O43 (counted_loop_memory_increment / op4)` | `O8 (counted_loop_memory_driver / op9)` | `unknown(call_context_guard)` | C11 / `callsite(psm-function-sha256-v1-4048b8abb284ecd87be2b1f0a13c8af6c608242abfd6677f1ac71d6de4348b05,op=9) && (true)` | - | memory base `register:0x38:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address) | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O29 (counted_loop_memory_driver / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (counted_loop_memory_driver / op4)` |
| `O29 (counted_loop_memory_driver / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (counted_loop_memory_driver / op4)` |
| `O21 (counted_loop_memory_driver / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (counted_loop_memory_driver / op4)` |
| `O21 (counted_loop_memory_driver / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (counted_loop_memory_driver / op4)` |
| `O39 (counted_loop_memory_driver / V23)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C1 / `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | `O14 (counted_loop_memory_driver / op15)` |
| `O39 (counted_loop_memory_driver / V23)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C1 / `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | `O14 (counted_loop_memory_driver / op15)` |
| `O26 (counted_loop_memory_driver / V10)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C1 / `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | `O14 (counted_loop_memory_driver / op15)` |
| `O26 (counted_loop_memory_driver / V10)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C1 / `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | `O14 (counted_loop_memory_driver / op15)` |
| `O48 (counted_loop_memory_increment / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O41 (counted_loop_memory_increment / op2)` |
| `O48 (counted_loop_memory_increment / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O41 (counted_loop_memory_increment / op2)` |
| `O45 (counted_loop_memory_increment / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O41 (counted_loop_memory_increment / op2)` |
| `O45 (counted_loop_memory_increment / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O41 (counted_loop_memory_increment / op2)` |
| `O48 (counted_loop_memory_increment / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O43 (counted_loop_memory_increment / op4)` |
| `O48 (counted_loop_memory_increment / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O43 (counted_loop_memory_increment / op4)` |
| `O45 (counted_loop_memory_increment / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O43 (counted_loop_memory_increment / op4)` |
| `O45 (counted_loop_memory_increment / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O43 (counted_loop_memory_increment / op4)` |
| `O22 (counted_loop_memory_driver / V6)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O4 (counted_loop_memory_driver / op5)` |
| `O20 (counted_loop_memory_driver / V4)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O4 (counted_loop_memory_driver / op5)` |
| `O22 (counted_loop_memory_driver / V6)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O5 (counted_loop_memory_driver / op6)` |
| `O24 (counted_loop_memory_driver / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O9 (counted_loop_memory_driver / op10)` |
| `O17 (counted_loop_memory_driver / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O9 (counted_loop_memory_driver / op10)` |
| `O25 (counted_loop_memory_driver / V9)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O10 (counted_loop_memory_driver / op11)` |
| `O24 (counted_loop_memory_driver / V8)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O10 (counted_loop_memory_driver / op11)` |
| `O25 (counted_loop_memory_driver / V9)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O11 (counted_loop_memory_driver / op12)` |
| `O47 (counted_loop_memory_increment / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O42 (counted_loop_memory_increment / op3)` |
| `O46 (counted_loop_memory_increment / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O42 (counted_loop_memory_increment / op3)` |
| `O21 (counted_loop_memory_driver / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O3 (counted_loop_memory_driver / op4)` |
| `O26 (counted_loop_memory_driver / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C1 / `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | `O14 (counted_loop_memory_driver / op15)` |
| `O38 (counted_loop_memory_driver / V22)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O8 (counted_loop_memory_driver / op9)` |
| `O45 (counted_loop_memory_increment / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O41 (counted_loop_memory_increment / op2)` |
| `O45 (counted_loop_memory_increment / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O43 (counted_loop_memory_increment / op4)` |
| `O19 (counted_loop_memory_driver / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (counted_loop_memory_driver / op1)` |
| `O19 (counted_loop_memory_driver / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (counted_loop_memory_driver / op4)` |
| `O19 (counted_loop_memory_driver / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O3 (counted_loop_memory_driver / op4)` |
| `O48 (counted_loop_memory_increment / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O41 (counted_loop_memory_increment / op2)` |
| `O48 (counted_loop_memory_increment / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O41 (counted_loop_memory_increment / op2)` |
| `O29 (counted_loop_memory_driver / V13)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O0 (counted_loop_memory_driver / op1)` |
| `O30 (counted_loop_memory_driver / V14)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O1 (counted_loop_memory_driver / op2)` |
| `O47 (counted_loop_memory_increment / V3)` | integer | 32 bits | whole value | upper requirement | none | may | - | `O41 (counted_loop_memory_increment / op2)` |
| `O46 (counted_loop_memory_increment / V2)` | integer | 32 bits | whole value | lower alternative | none | may | - | `O41 (counted_loop_memory_increment / op2)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / counted_loop_memory_increment / G2 +0x10 / 4 bytes / operation counted_loop_memory_increment O2 / constant address / original guard C2 `true` | — | counted_loop_memory_driver O7 -> counted_loop_memory_increment O4 | C7 / counted_loop_memory_driver / `callsite(psm-function-sha256-v1-4048b8abb284ecd87be2b1f0a13c8af6c608242abfd6677f1ac71d6de4348b05,op=9) && (unknown(widened:(true && value:v4[register:24:8] != const:0:8)))` |
| field #3 / local observation / counted_loop_memory_increment / G2 +0x10 / 4 bytes / operation counted_loop_memory_increment O4 / constant address / original guard C2 `true` | — | counted_loop_memory_driver O7 -> counted_loop_memory_increment O4 | C7 / counted_loop_memory_driver / `callsite(psm-function-sha256-v1-4048b8abb284ecd87be2b1f0a13c8af6c608242abfd6677f1ac71d6de4348b05,op=9) && (unknown(widened:(true && value:v4[register:24:8] != const:0:8)))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | partial | F0 | - | B1 | e3 | `==` | O20 (64) | O34 (64) | O4 | unknown |
| C1 | 1 | partial | F0 | - | B1 | e2 | `!=` | O20 (64) | O34 (64) | O4 | unknown |
| C1 | 1 | partial | F0 | - | B4 | e7 | `==` | O24 (64) | O34 (64) | O10 | unknown |
| C1 | 2 | partial | F0 | - | B4 | e6 | `!=` | O24 (64) | O34 (64) | O10 | unknown |
| C1 | 2 | partial | F0 | - | B4 | e7 | `==` | O24 (64) | O34 (64) | O10 | unknown |
| C3 | 0 | partial | F0 | O37 | B1 | e2 | `!=` | O20 (64) | O34 (64) | O4 | unknown |
| C4 | 0 | partial | F0 | O37 | B4 | e6 | `!=` | O24 (64) | O34 (64) | O10 | unknown |
| C5 | 0 | partial | F0 | O39 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | partial | F0 | O39 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | partial | F0 | O20 | B1 | e2 | `!=` | O20 (64) | O34 (64) | O4 | unknown |
| C7 | 1 | partial | F0 | O20 | B4 | e6 | `!=` | O24 (64) | O34 (64) | O10 | unknown |
| C8 | 0 | partial | F0 | O20 | B1 | e2 | `!=` | O20 (64) | O34 (64) | O4 | unknown |
| C8 | 1 | partial | F0 | O20 | B4 | e6 | `!=` | O24 (64) | O34 (64) | O10 | unknown |
| C11 | 0 | partial | F0 | O20 | B1 | e2 | `!=` | O20 (64) | O34 (64) | O4 | unknown |
| C11 | 1 | partial | F0 | O20 | B4 | e6 | `!=` | O24 (64) | O34 (64) | O10 | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O17["F0 / V1"]
  O18["F0 / V2"]
  O19["F0 / V3"]
  O20["F0 / V4"]
  O21["F0 / V5"]
  O22["F0 / V6"]
  O23["F0 / V7"]
  O24["F0 / V8"]
  O25["F0 / V9"]
  O26["F0 / V10"]
  O27["F0 / V11"]
  O28["F0 / V12"]
  O29["F0 / V13"]
  O30["F0 / V14"]
  O31["F0 / V15"]
  O32["F0 / V16"]
  O34["F0 / V18"]
  O37["F0 / V21"]
  O39["F0 / V23"]
  O45["F1 / V1"]
  O46["F1 / V2"]
  O47["F1 / V3"]
  O48["F1 / V4"]
  O49["F1 / V5"]
  O50["F1 / V6"]
  O51["F1 / V7"]
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O21
  O39 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O26
  O48 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O41| O45
  O48 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O43| O45
  O46 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O42| O47
  O51 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O42| O47
  O29 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O19
  O30 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O20
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O21
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O21
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O22
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O22
  O37 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O23
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O24
  O17 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O24
  O32 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O24
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O25
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O25
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O26
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O26
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O27
  O27 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O15| O28
  O19 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O37| O37
  O18 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O37| O37
  O19 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c5 / boundary O39| O39
  O18 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c6 / boundary O39| O39
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O45
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O45
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O46
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O46
  O46 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O42| O47
  O46 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O42| O47
  O51 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O42| O47
  O23 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O8| O48
  O23 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O8| O48
  O24 -.->|call return / call return transfer / 0..64 to 0..64 / c8 / boundary O8| O17
  O24 -.->|exact bits / call return transfer / 0..64 to 0..64 / c8 / boundary O8| O17
  O20 -.->|call return / call return transfer / 0..64 to 0..64 / c8 / boundary O8| O17
  O20 -.->|exact bits / call return transfer / 0..64 to 0..64 / c8 / boundary O8| O17
  O19 -.->|call return / call return transfer / 0..64 to 0..64 / c8 / boundary O8| O18
  O19 -.->|exact bits / call return transfer / 0..64 to 0..64 / c8 / boundary O8| O18
  O29 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O19
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O21
  O48 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O41| O45
  O48 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O43| O45
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O21
  O48 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O40| O45
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O21
  O48 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O40| O45
  O47 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O46
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O21 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +16 bytes | address calculation | O39 | unspecified | O26 | unspecified | 1 | `unknown(widened:(true && value:v4[register:24:8] == const:0:8))` | unknown | 14 |
| address expression / delta +16 bytes | address calculation | O48 | unspecified | O45 | unspecified | 2 | `true` | must | 41 |
| address expression / delta +16 bytes | address calculation | O48 | unspecified | O45 | unspecified | 2 | `true` | must | 43 |
| computed dependency | computed | O46 | [0,32) | O47 | [0,32) | - | `true` | must | 42 |
| computed dependency | computed | O51 | [0,32) | O47 | [0,32) | - | `true` | must | 42 |
| exact bits | exact identity | O29 | [0,64) | O19 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O30 | [0,64) | O20 | [0,64) | - | `true` | must | 1 |
| computed dependency | address calculation | O19 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O31 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O20 | unspecified | O22 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O34 | unspecified | O22 | unspecified | - | `true` | may | 4 |
| exact bits | exact identity | O37 | [0,64) | O23 | [0,64) | - | `true` | must | 7 |
| computed dependency | computed | O17 | unspecified | O24 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O17 | unspecified | O24 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O32 | unspecified | O24 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O24 | unspecified | O25 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O34 | unspecified | O25 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O39 | unspecified | O26 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O31 | unspecified | O26 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O32 | unspecified | O27 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 14 |
| exact bits | exact identity | O27 | [0,32) | O28 | [0,32) | - | `true` | must | 15 |
| PHI alternative | PHI alternative | O19 | unspecified | O37 | unspecified | 3 | `value:v4[register:24:8] != const:0:8` | may | 37 |
| PHI alternative | PHI alternative | O18 | unspecified | O37 | unspecified | 4 | `value:v8[register:24:8] != const:0:8` | may | 37 |
| PHI alternative | PHI alternative | O19 | unspecified | O39 | unspecified | 5 | `true` | may | 39 |
| PHI alternative | PHI alternative | O18 | unspecified | O39 | unspecified | 6 | `true` | may | 39 |
| computed dependency | address calculation | O48 | unspecified | O45 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O49 | unspecified | O45 | unspecified | - | `true` | may | 40 |
| computed dependency | memory load | O50 | unspecified | O46 | unspecified | - | `true` | may | 41 |
| computed dependency | memory load | O45 | unspecified | O46 | unspecified | - | `true` | may | 41 |
| computed dependency | computed | O46 | unspecified | O47 | unspecified | - | `true` | may | 42 |
| semantic quantity | computed | O46 | unspecified | O47 | unspecified | - | `true` | hypothesis | 42 |
| computed dependency | computed | O51 | unspecified | O47 | unspecified | - | `true` | may | 42 |
| call argument | call argument transfer | O23 | [0,64) | O48 | [0,64) | 7 | `unknown(widened:(true && value:v4[register:24:8] != const:0:8))` | unknown | 8 |
| exact bits | call argument transfer | O23 | [0,64) | O48 | [0,64) | 7 | `unknown(widened:(true && value:v4[register:24:8] != const:0:8))` | unknown | 8 |
| call return | call return transfer | O24 | [0,64) | O17 | [0,64) | 8 | `unknown(call_context_guard)` | unknown | 8 |
| exact bits | call return transfer | O24 | [0,64) | O17 | [0,64) | 8 | `unknown(call_context_guard)` | unknown | 8 |
| call return | call return transfer | O20 | [0,64) | O17 | [0,64) | 8 | `unknown(call_context_guard)` | unknown | 8 |
| exact bits | call return transfer | O20 | [0,64) | O17 | [0,64) | 8 | `unknown(call_context_guard)` | unknown | 8 |
| call return | call return transfer | O19 | [0,64) | O18 | [0,64) | 8 | `unknown(call_context_guard)` | unknown | 8 |
| exact bits | call return transfer | O19 | [0,64) | O18 | [0,64) | 8 | `unknown(call_context_guard)` | unknown | 8 |
| same object | exact identity | O29 | [0,64) | O19 | [0,64) | - | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O21 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +16 bytes | address calculation | O48 | unspecified | O45 | unspecified | 2 | `true` | must | 41 |
| subobject / delta +16 bytes | address calculation | O48 | unspecified | O45 | unspecified | 2 | `true` | must | 43 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O21 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O48 | unspecified | O45 | unspecified | 2 | `true` | must | 40 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O21 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O48 | unspecified | O45 | unspecified | 2 | `true` | must | 40 |
| type assignability | unspecified | O47 | unspecified | O46 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The counted loop has a real back edge and a direct call to the field writer.
- The caller's zero initializer remains a MAY source for the zero-iteration path.
- The callee's +0x10 four-byte STORE remains field evidence while telemetry records an open state.

### MAY

- The loop may execute any positive number of times; one increment is not an exact post-loop value.

### MUST NOT

- The seed value zero is reported as the complete must-current state after an arbitrary number of iterations.
- One repeated callee STORE is treated as the only possible field update.

## Unresolved frontiers

- **field_guard_unresolved** at `counted_loop_memory_driver/O15` / G1 / context C1: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **caller_call_guard_incomplete** at `counted_loop_memory_increment/O4` / context C2: Backward transparent value flow could not reach a complete source for the stored value.
- **caller_call_guard_incomplete** at `counted_loop_memory_driver/V1` / context C8 / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **caller_call_guard_incomplete** at `counted_loop_memory_driver/V2` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **discriminator_context_incomplete** at `counted_loop_memory_increment/V4` / G2 / bits [0,64): Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_call_or_memory_history** at `counted_loop_memory_driver/O15` / G1 / context C1: Some memory paths or STORE-to-container mappings remain unresolved; retained routes are exact only for the listed source bit intervals.
- **local_store_not_proven_reaching** at `counted_loop_memory_increment/O2` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
