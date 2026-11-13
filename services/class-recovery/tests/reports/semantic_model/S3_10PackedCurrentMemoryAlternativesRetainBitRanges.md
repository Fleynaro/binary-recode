# S3_10PackedCurrentMemoryAlternativesRetainBitRanges

Two CFG branches each load, mask, insert a different three-bit constant into byte bits [3,6), and store the computed byte. A joined LOAD extracts the packed field. The semantic report separates the exact STORE-value-to-container mapping from the computed producer, and the raw report shows both guarded paths.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `packed-current-memory-rmw-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 20 / 27 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 5 / 13 |
| Current memory-state facts | 2 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 52 / 20 / 82 / 8 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `packed_memory_epoch_rmw` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `packed_memory_epoch_rmw` at `ram:0xa21100` | little-endian | unknown | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function packed_memory_epoch_rmw

Entry: `ram:0xa21100`; graph revision: 1; operations: 20; values: 27.

### Independent source-model oracle

```c
struct PackedFlagByte { unsigned char reserved_low : 3; unsigned char state : 3; unsigned char reserved_high : 2; };
unsigned char update_and_read(PackedFlagByte *p, bool choose) {
    if (choose) { p->state = 2; } else { p->state = 5; }
    return (unsigned char)(p->state + 1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21100 | 0 | INT_NOTEQUAL | unique:0xa21200:1 | register:0x10:8, const:0x0:8 |
| ram:0xa21100 | 1 | CBRANCH | - | const:0xa21102:8, unique:0xa21200:1 |
| ram:0xa21101 | 0 | LOAD | unique:0xa21210:1 | const:0x1:8, register:0x8:8 |
| ram:0xa21101 | 1 | INT_AND | unique:0xa21218:1 | unique:0xa21210:1, const:0xc7:1 |
| ram:0xa21101 | 2 | INT_LEFT | unique:0xa21220:1 | const:0x5:1, const:0x3:1 |
| ram:0xa21101 | 3 | INT_OR | unique:0xa21228:1 | unique:0xa21218:1, unique:0xa21220:1 |
| ram:0xa21101 | 4 | STORE | - | const:0x1:8, register:0x8:8, unique:0xa21228:1 |
| ram:0xa21101 | 5 | BRANCH | - | const:0xa21103:8 |
| ram:0xa21102 | 0 | LOAD | unique:0xa21230:1 | const:0x1:8, register:0x8:8 |
| ram:0xa21102 | 1 | INT_AND | unique:0xa21238:1 | unique:0xa21230:1, const:0xc7:1 |
| ram:0xa21102 | 2 | INT_LEFT | unique:0xa21240:1 | const:0x2:1, const:0x3:1 |
| ram:0xa21102 | 3 | INT_OR | unique:0xa21248:1 | unique:0xa21238:1, unique:0xa21240:1 |
| ram:0xa21102 | 4 | STORE | - | const:0x1:8, register:0x8:8, unique:0xa21248:1 |
| ram:0xa21102 | 5 | BRANCH | - | const:0xa21103:8 |
| ram:0xa21103 | 0 | LOAD | unique:0xa21250:1 | const:0x1:8, register:0x8:8 |
| ram:0xa21103 | 1 | INT_RIGHT | unique:0xa21258:1 | unique:0xa21250:1, const:0x3:1 |
| ram:0xa21103 | 2 | INT_AND | unique:0xa21260:1 | unique:0xa21258:1, const:0x7:1 |
| ram:0xa21103 | 3 | INT_ADD | unique:0xa21268:1 | unique:0xa21260:1, const:0x1:1 |
| ram:0xa21103 | 4 | COPY | register:0x0:1 | unique:0xa21268:1 |
| ram:0xa21103 | 5 | RETURN | - | register:0x0:1 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_4
  B_F0_3 -->|e5 / unconditional| B_F0_4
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
| 1 | 3 | 1 bytes | read | 0 | no |
| 2 | 7 | 1 bytes | write | 0 | no |
| 3 | 9 | 1 bytes | read | 0 | no |
| 4 | 13 | 1 bytes | write | 0 | no |
| 5 | 15 | 1 bytes | read | 0 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O32 (F0/V13), O33 (F0/V14) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O31, O32, O33 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 1 bytes | whole access |  | read | integer (8 bits, must)<br/>integer (subject bits [0,3), 8 bits, may)<br/>integer (subject bits [0,3), 8 bits, must)<br/>integer (subject bits [6,8), 8 bits, may)<br/>integer (subject bits [6,8), 8 bits, must) | `(true && register:16:8 == const:0:8)` | must | machine observation |
| G0 | 0 | 1 bytes | whole access |  | read | integer (8 bits, must)<br/>integer (subject bits [0,3), 8 bits, may)<br/>integer (subject bits [0,3), 8 bits, must)<br/>integer (subject bits [6,8), 8 bits, may)<br/>integer (subject bits [6,8), 8 bits, must) | `(true && register:16:8 != const:0:8)` | must | machine observation |
| G0 | 0 | 1 bytes | whole access |  | read | integer (8 bits, must)<br/>integer (subject bits [0,3), 8 bits, may)<br/>integer (subject bits [3,6), 8 bits, must)<br/>integer (subject bits [3,8), 8 bits, must)<br/>integer (subject bits [6,8), 8 bits, may) | `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | must | machine observation |
| G0 | 0 | 1 bytes | memory[0,3) |  | read | integer (3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, must) | `unknown(packed_read_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[0,3) |  | read | integer (3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, must) | `unknown(packed_read_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | value[0,3) -> memory[3,6) |  | read | integer (3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, must) | `unknown(packed_read_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[6,8) |  | read | integer (2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, must) | `unknown(packed_read_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[6,8) |  | read | integer (2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, must) | `unknown(packed_read_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | whole access |  | write | integer (8 bits, must)<br/>integer (subject bits [0,3), 8 bits, may)<br/>integer (subject bits [0,3), 8 bits, must)<br/>integer (subject bits [6,8), 8 bits, may)<br/>integer (subject bits [6,8), 8 bits, must) | `(true && register:16:8 == const:0:8)` | must | machine observation |
| G0 | 0 | 1 bytes | whole access |  | write | integer (8 bits, must)<br/>integer (subject bits [0,3), 8 bits, may)<br/>integer (subject bits [0,3), 8 bits, must)<br/>integer (subject bits [6,8), 8 bits, may)<br/>integer (subject bits [6,8), 8 bits, must) | `(true && register:16:8 != const:0:8)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[0,3) |  | write | integer (3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[0,3) |  | write | integer (3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 3 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[3,4) |  | write | integer (1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[3,4) |  | write | integer (1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[4,5) |  | write | integer (1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[4,5) |  | write | integer (1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[5,6) |  | write | integer (1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[5,6) |  | write | integer (1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 1 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 1 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[6,8) |  | write | integer (2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |
| G0 | 0 | 1 bytes | memory[6,8) |  | write | integer (2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [0,3), 2 logical bits, 8-bit carrier, must)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, may)<br/>integer (subject bits [6,8), 2 logical bits, 8-bit carrier, must) | `unknown(packed_write_guard)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 7 | yes | +0x0/1B / RW / integer<br>+0x0/1B memory[0,3) / RW / integer<br>+0x0/1B memory[3,4) / W / integer<br>+0x0/1B map{V[0,3)->M[3,6)} / R / integer<br>+0x0/1B memory[4,5) / W / integer<br>+0x0/1B memory[5,6) / W / integer<br>+0x0/1B memory[6,8) / RW / integer | F0, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, F13, F14, F15, F16, F17, F18, F19 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | +0x0 / 1 bytes | `O14 (packed_memory_epoch_rmw / op15)` | complete alternatives | `O12 (packed_memory_epoch_rmw / op13)` = `O28 (packed_memory_epoch_rmw / V9)` / contexts C1 / source bits [0,8) &rarr; memory bits [0,8) / may / guard `(true && register:16:8 != const:0:8)`<br>`O6 (packed_memory_epoch_rmw / op7)` = `O24 (packed_memory_epoch_rmw / V5)` / contexts C0 / source bits [0,8) &rarr; memory bits [0,8) / may / guard `(true && register:16:8 == const:0:8)` | C2 / `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | yes |
| G0 | +0x0 / 1 bytes | `O14 (packed_memory_epoch_rmw / op15)` | complete alternatives | `O12 (packed_memory_epoch_rmw / op13)` = `O28 (packed_memory_epoch_rmw / V9)` / contexts C1 / may / guard `(true && register:16:8 != const:0:8)`<br>`O6 (packed_memory_epoch_rmw / op7)` = `O24 (packed_memory_epoch_rmw / V5)` / contexts C0 / may / guard `(true && register:16:8 == const:0:8)` | C2 / `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | yes |

## Packed current-memory bit routes

Each source row intersects selected field bits with that STORE's exact value-to-memory bit maps. The STORE operand may itself be a computed read-modify-write result; this table identifies only which bits that operand supplies to memory and does not relabel its producer as a copy. A complete alternative can contain several source rows that jointly cover one memory container.

| Object byte offset | Selected field mapping | Access | Reaching STORE | Stored value | STORE value bits to container bits | Guard | Complete |
|---:|---|---|---|---|---|---|---|
| +0x0 / 1 bytes | container [3,6)<br>value [0,3) &rarr; memory [3,6) | `O14 (packed_memory_epoch_rmw / op15)` | `O12 (packed_memory_epoch_rmw / op13)` | `O28 (packed_memory_epoch_rmw / V9)` | value [0,8) &rarr; container [0,8) | `(true && register:16:8 != const:0:8)` | yes |
| +0x0 / 1 bytes | container [3,6)<br>value [0,3) &rarr; memory [3,6) | `O14 (packed_memory_epoch_rmw / op15)` | `O6 (packed_memory_epoch_rmw / op7)` | `O24 (packed_memory_epoch_rmw / V5)` | value [0,8) &rarr; container [0,8) | `(true && register:16:8 == const:0:8)` | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O2 (packed_memory_epoch_rmw / op3)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O2 (packed_memory_epoch_rmw / op3)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (packed_memory_epoch_rmw / op7)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (packed_memory_epoch_rmw / op7)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (packed_memory_epoch_rmw / op9)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (packed_memory_epoch_rmw / op9)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O12 (packed_memory_epoch_rmw / op13)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 != const:0:8)` | `O12 (packed_memory_epoch_rmw / op13)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | `O14 (packed_memory_epoch_rmw / op15)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | `O14 (packed_memory_epoch_rmw / op15)` |
| `O44 (packed_memory_epoch_rmw / V25)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | `O14 (packed_memory_epoch_rmw / op15)` |
| `O44 (packed_memory_epoch_rmw / V25)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | `O14 (packed_memory_epoch_rmw / op15)` |
| `O20 (packed_memory_epoch_rmw / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O0 (packed_memory_epoch_rmw / op1)` |
| `O34 (packed_memory_epoch_rmw / V15)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O0 (packed_memory_epoch_rmw / op1)` |
| `O20 (packed_memory_epoch_rmw / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O1 (packed_memory_epoch_rmw / op2)` |
| `O22 (packed_memory_epoch_rmw / V3)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O3 (packed_memory_epoch_rmw / op4)` |
| `O21 (packed_memory_epoch_rmw / V2)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O3 (packed_memory_epoch_rmw / op4)` |
| `O23 (packed_memory_epoch_rmw / V4)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O4 (packed_memory_epoch_rmw / op5)` |
| `O24 (packed_memory_epoch_rmw / V5)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O22 (packed_memory_epoch_rmw / V3)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O23 (packed_memory_epoch_rmw / V4)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O26 (packed_memory_epoch_rmw / V7)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O9 (packed_memory_epoch_rmw / op10)` |
| `O25 (packed_memory_epoch_rmw / V6)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O9 (packed_memory_epoch_rmw / op10)` |
| `O27 (packed_memory_epoch_rmw / V8)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O10 (packed_memory_epoch_rmw / op11)` |
| `O28 (packed_memory_epoch_rmw / V9)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O26 (packed_memory_epoch_rmw / V7)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O27 (packed_memory_epoch_rmw / V8)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O30 (packed_memory_epoch_rmw / V11)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O31 (packed_memory_epoch_rmw / V12)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O16 (packed_memory_epoch_rmw / op17)` |
| `O30 (packed_memory_epoch_rmw / V11)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O16 (packed_memory_epoch_rmw / op17)` |
| `O32 (packed_memory_epoch_rmw / V13)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O17 (packed_memory_epoch_rmw / op18)` |
| `O31 (packed_memory_epoch_rmw / V12)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O17 (packed_memory_epoch_rmw / op18)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `(true && register:16:8 == const:0:8)` | `O2 (packed_memory_epoch_rmw / op3)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `(true && register:16:8 == const:0:8)` | `O6 (packed_memory_epoch_rmw / op7)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 != const:0:8)` | `O8 (packed_memory_epoch_rmw / op9)` |
| `O38 (packed_memory_epoch_rmw / V19)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:16:8 != const:0:8)` | `O12 (packed_memory_epoch_rmw / op13)` |
| `O44 (packed_memory_epoch_rmw / V25)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && register:16:8 != const:0:8) &#124;&#124; (true && register:16:8 == const:0:8))` | `O14 (packed_memory_epoch_rmw / op15)` |
| `O24 (packed_memory_epoch_rmw / V5)` | integer | 8 bits | [0,3); logical view `O22 (packed_memory_epoch_rmw / V3)` [0,3) | lower alternative | none | must | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O24 (packed_memory_epoch_rmw / V5)` | integer | 8 bits | [6,8); logical view `O22 (packed_memory_epoch_rmw / V3)` [6,8) | lower alternative | none | must | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O21 (packed_memory_epoch_rmw / V2)` | integer | 8 bits | [0,3); logical view `O22 (packed_memory_epoch_rmw / V3)` [0,3) | upper requirement | none | must | - | `O3 (packed_memory_epoch_rmw / op4)` |
| `O21 (packed_memory_epoch_rmw / V2)` | integer | 8 bits | [6,8); logical view `O22 (packed_memory_epoch_rmw / V3)` [6,8) | upper requirement | none | must | - | `O3 (packed_memory_epoch_rmw / op4)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [0,3); logical view `O24 (packed_memory_epoch_rmw / V5)` [0,3) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [6,8); logical view `O24 (packed_memory_epoch_rmw / V5)` [6,8) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O28 (packed_memory_epoch_rmw / V9)` | integer | 8 bits | [0,3); logical view `O26 (packed_memory_epoch_rmw / V7)` [0,3) | lower alternative | none | must | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O28 (packed_memory_epoch_rmw / V9)` | integer | 8 bits | [6,8); logical view `O26 (packed_memory_epoch_rmw / V7)` [6,8) | lower alternative | none | must | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O25 (packed_memory_epoch_rmw / V6)` | integer | 8 bits | [0,3); logical view `O26 (packed_memory_epoch_rmw / V7)` [0,3) | upper requirement | none | must | - | `O9 (packed_memory_epoch_rmw / op10)` |
| `O25 (packed_memory_epoch_rmw / V6)` | integer | 8 bits | [6,8); logical view `O26 (packed_memory_epoch_rmw / V7)` [6,8) | upper requirement | none | must | - | `O9 (packed_memory_epoch_rmw / op10)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [0,3); logical view `O28 (packed_memory_epoch_rmw / V9)` [0,3) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [6,8); logical view `O28 (packed_memory_epoch_rmw / V9)` [6,8) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O24 (packed_memory_epoch_rmw / V5)` | integer | 8 bits | [0,3); logical view `O29 (packed_memory_epoch_rmw / V10)` [0,3) | upper requirement | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O24 (packed_memory_epoch_rmw / V5)` | integer | 8 bits | [6,8); logical view `O29 (packed_memory_epoch_rmw / V10)` [6,8) | upper requirement | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O28 (packed_memory_epoch_rmw / V9)` | integer | 8 bits | [0,3); logical view `O29 (packed_memory_epoch_rmw / V10)` [0,3) | upper requirement | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O28 (packed_memory_epoch_rmw / V9)` | integer | 8 bits | [6,8); logical view `O29 (packed_memory_epoch_rmw / V10)` [6,8) | upper requirement | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O31 (packed_memory_epoch_rmw / V12)` | integer | 8 bits | [0,3); logical view `O30 (packed_memory_epoch_rmw / V11)` [0,3) | lower alternative | none | must | - | `O16 (packed_memory_epoch_rmw / op17)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [6,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [3,5) | upper requirement | none | may | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [3,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [0,5) | upper requirement | none | must | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O30 (packed_memory_epoch_rmw / V11)` | integer | 8 bits | [0,3); logical view `O31 (packed_memory_epoch_rmw / V12)` [0,3) | upper requirement | none | must | - | `O16 (packed_memory_epoch_rmw / op17)` |
| `O33 (packed_memory_epoch_rmw / V14)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O18 (packed_memory_epoch_rmw / op19)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [0,3); logical view `O22 (packed_memory_epoch_rmw / V3)` [0,3) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [6,8); logical view `O22 (packed_memory_epoch_rmw / V3)` [6,8) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O30 (packed_memory_epoch_rmw / V11)` | integer | 8 bits | [3,5); logical view `O24 (packed_memory_epoch_rmw / V5)` [6,8) | lower alternative | none | may | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [0,3); logical view `O26 (packed_memory_epoch_rmw / V7)` [0,3) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [6,8); logical view `O26 (packed_memory_epoch_rmw / V7)` [6,8) | lower alternative | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O30 (packed_memory_epoch_rmw / V11)` | integer | 8 bits | [3,5); logical view `O28 (packed_memory_epoch_rmw / V9)` [6,8) | lower alternative | none | may | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O22 (packed_memory_epoch_rmw / V3)` | integer | 8 bits | [0,3); logical view `O29 (packed_memory_epoch_rmw / V10)` [0,3) | upper requirement | none | may | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O22 (packed_memory_epoch_rmw / V3)` | integer | 8 bits | [6,8); logical view `O29 (packed_memory_epoch_rmw / V10)` [6,8) | upper requirement | none | may | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O26 (packed_memory_epoch_rmw / V7)` | integer | 8 bits | [0,3); logical view `O29 (packed_memory_epoch_rmw / V10)` [0,3) | upper requirement | none | may | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O26 (packed_memory_epoch_rmw / V7)` | integer | 8 bits | [6,8); logical view `O29 (packed_memory_epoch_rmw / V10)` [6,8) | upper requirement | none | may | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O24 (packed_memory_epoch_rmw / V5)` | integer | 8 bits | [6,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [3,5) | upper requirement | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O28 (packed_memory_epoch_rmw / V9)` | integer | 8 bits | [6,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [3,5) | upper requirement | none | may | - | `O14 (packed_memory_epoch_rmw / op15)` |
| `O29 (packed_memory_epoch_rmw / V10)` | integer | 8 bits | [3,6); logical view `O31 (packed_memory_epoch_rmw / V12)` [0,3) | upper requirement | none | must | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O30 (packed_memory_epoch_rmw / V11)` | integer | 8 bits | [3,5); logical view `O22 (packed_memory_epoch_rmw / V3)` [6,8) | lower alternative | none | may | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O30 (packed_memory_epoch_rmw / V11)` | integer | 8 bits | [3,5); logical view `O26 (packed_memory_epoch_rmw / V7)` [6,8) | lower alternative | none | may | - | `O15 (packed_memory_epoch_rmw / op16)` |
| `O21 (packed_memory_epoch_rmw / V2)` | integer | 8 bits | [0,3); logical view `O29 (packed_memory_epoch_rmw / V10)` [0,3) | upper requirement | none | may | - | `O3 (packed_memory_epoch_rmw / op4)` |
| `O21 (packed_memory_epoch_rmw / V2)` | integer | 8 bits | [6,8); logical view `O29 (packed_memory_epoch_rmw / V10)` [6,8) | upper requirement | none | may | - | `O3 (packed_memory_epoch_rmw / op4)` |
| `O25 (packed_memory_epoch_rmw / V6)` | integer | 8 bits | [0,3); logical view `O29 (packed_memory_epoch_rmw / V10)` [0,3) | upper requirement | none | may | - | `O9 (packed_memory_epoch_rmw / op10)` |
| `O25 (packed_memory_epoch_rmw / V6)` | integer | 8 bits | [6,8); logical view `O29 (packed_memory_epoch_rmw / V10)` [6,8) | upper requirement | none | may | - | `O9 (packed_memory_epoch_rmw / op10)` |
| `O22 (packed_memory_epoch_rmw / V3)` | integer | 8 bits | [6,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [3,5) | upper requirement | none | may | - | `O5 (packed_memory_epoch_rmw / op6)` |
| `O26 (packed_memory_epoch_rmw / V7)` | integer | 8 bits | [6,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [3,5) | upper requirement | none | may | - | `O11 (packed_memory_epoch_rmw / op12)` |
| `O21 (packed_memory_epoch_rmw / V2)` | integer | 8 bits | [6,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [3,5) | upper requirement | none | may | - | `O3 (packed_memory_epoch_rmw / op4)` |
| `O25 (packed_memory_epoch_rmw / V6)` | integer | 8 bits | [6,8); logical view `O30 (packed_memory_epoch_rmw / V11)` [3,5) | upper requirement | none | may | - | `O9 (packed_memory_epoch_rmw / op10)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | - | B1 | e3 | `==` | O34 (64) | O35 (64) | O0 | may |
| C1 | 0 | yes | F0 | - | B1 | e2 | `!=` | O34 (64) | O35 (64) | O0 | may |
| C2 | 0 | yes | F0 | - | B1 | e3 | `==` | O34 (64) | O35 (64) | O0 | may |
| C2 | 1 | yes | F0 | - | B1 | e2 | `!=` | O34 (64) | O35 (64) | O0 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O6["F0 / op7"]
  O12["F0 / op13"]
  O20["F0 / V1"]
  O21["F0 / V2"]
  O22["F0 / V3"]
  O23["F0 / V4"]
  O24["F0 / V5"]
  O25["F0 / V6"]
  O26["F0 / V7"]
  O27["F0 / V8"]
  O28["F0 / V9"]
  O29["F0 / V10"]
  O30["F0 / V11"]
  O31["F0 / V12"]
  O32["F0 / V13"]
  O33["F0 / V14"]
  O34["F0 / V15"]
  O35["F0 / V16"]
  O37["F0 / V18"]
  O38["F0 / V19"]
  O39["F0 / V20"]
  O40["F0 / V21"]
  O41["F0 / V22"]
  O43["F0 / V24"]
  O44["F0 / V25"]
  O45["F0 / V26"]
  O46["F0 / V27"]
  O21 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O3| O22
  O21 -->|exact bits / mask / 6..8 to 6..8 / c- / boundary O3| O22
  O22 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O5| O24
  O22 -->|exact bits / mask / 6..8 to 6..8 / c- / boundary O5| O24
  O24 -.->|exact bits / exact identity / 0..3 to 0..3 / c- / boundary O14| O29
  O24 -.->|exact bits / exact identity / 6..8 to 6..8 / c- / boundary O14| O29
  O24 -->|exact bits / exact identity / 0..3 to 0..3 / c- / boundary O6| O6
  O24 -->|exact bits / exact identity / 6..8 to 6..8 / c- / boundary O6| O6
  O29 -.->|exact bits / extraction / 6..8 to 3..5 / c- / boundary O15| O30
  O25 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O9| O26
  O25 -->|exact bits / mask / 6..8 to 6..8 / c- / boundary O9| O26
  O26 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O11| O28
  O26 -->|exact bits / mask / 6..8 to 6..8 / c- / boundary O11| O28
  O28 -.->|exact bits / exact identity / 0..3 to 0..3 / c- / boundary O14| O29
  O28 -.->|exact bits / exact identity / 6..8 to 6..8 / c- / boundary O14| O29
  O28 -->|exact bits / exact identity / 0..3 to 0..3 / c- / boundary O12| O12
  O28 -->|exact bits / exact identity / 6..8 to 6..8 / c- / boundary O12| O12
  O29 -.->|exact bits / extraction / 6..8 to 3..5 / c- / boundary O15| O30
  O29 -->|exact bits / extraction / 3..8 to 0..5 / c- / boundary O15| O30
  O30 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O16| O31
  O31 -.->|computed dependency / computed / 0..3 to 0..8 / c- / boundary O17| O32
  O32 -->|exact bits / exact identity / 0..8 to 0..8 / c- / boundary O18| O33
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O20
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O20
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O21
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O21
  O21 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O22
  O39 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O22
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O23
  O41 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O23
  O22 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O24
  O23 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O24
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O25
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O25
  O25 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O9| O26
  O39 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O9| O26
  O43 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O27
  O41 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O27
  O26 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O11| O28
  O27 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O11| O28
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O29
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O29
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O15| O30
  O41 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O15| O30
  O30 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O16| O31
  O45 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O16| O31
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O32
  O31 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O17| O32
  O46 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O32
  O32 -->|exact bits / exact identity / 0..8 to 0..8 / c- / boundary O18| O33
  O38 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O44| O44
  O38 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O44| O44
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | mask | O21 | [0,3) | O22 | [0,3) | - | `(true && register:16:8 == const:0:8)` | must | 3 |
| exact bits | mask | O21 | [6,8) | O22 | [6,8) | - | `(true && register:16:8 == const:0:8)` | must | 3 |
| exact bits | mask | O22 | [0,3) | O24 | [0,3) | - | `(true && register:16:8 == const:0:8)` | must | 5 |
| exact bits | mask | O22 | [6,8) | O24 | [6,8) | - | `(true && register:16:8 == const:0:8)` | must | 5 |
| exact bits | exact identity | O24 | [0,3) | O29 | [0,3) | - | `(true && register:16:8 == const:0:8)` | may | 14 |
| exact bits | exact identity | O24 | [6,8) | O29 | [6,8) | - | `(true && register:16:8 == const:0:8)` | may | 14 |
| exact bits | exact identity | O24 | [0,3) | O6 | [0,3) | - | `(true && register:16:8 == const:0:8)` | must | 6 |
| exact bits | exact identity | O24 | [6,8) | O6 | [6,8) | - | `(true && register:16:8 == const:0:8)` | must | 6 |
| exact bits | extraction | O29 | [6,8) | O30 | [3,5) | - | `((true && register:16:8 == const:0:8) && ((true && register:16:8 != const:0:8) || (true && register:16:8 == const:0:8)))` | may | 15 |
| exact bits | mask | O25 | [0,3) | O26 | [0,3) | - | `(true && register:16:8 != const:0:8)` | must | 9 |
| exact bits | mask | O25 | [6,8) | O26 | [6,8) | - | `(true && register:16:8 != const:0:8)` | must | 9 |
| exact bits | mask | O26 | [0,3) | O28 | [0,3) | - | `(true && register:16:8 != const:0:8)` | must | 11 |
| exact bits | mask | O26 | [6,8) | O28 | [6,8) | - | `(true && register:16:8 != const:0:8)` | must | 11 |
| exact bits | exact identity | O28 | [0,3) | O29 | [0,3) | - | `(true && register:16:8 != const:0:8)` | may | 14 |
| exact bits | exact identity | O28 | [6,8) | O29 | [6,8) | - | `(true && register:16:8 != const:0:8)` | may | 14 |
| exact bits | exact identity | O28 | [0,3) | O12 | [0,3) | - | `(true && register:16:8 != const:0:8)` | must | 12 |
| exact bits | exact identity | O28 | [6,8) | O12 | [6,8) | - | `(true && register:16:8 != const:0:8)` | must | 12 |
| exact bits | extraction | O29 | [6,8) | O30 | [3,5) | - | `((true && register:16:8 != const:0:8) && ((true && register:16:8 != const:0:8) || (true && register:16:8 == const:0:8)))` | may | 15 |
| exact bits | extraction | O29 | [3,8) | O30 | [0,5) | - | `((true && register:16:8 != const:0:8) || (true && register:16:8 == const:0:8))` | must | 15 |
| exact bits | mask | O30 | [0,3) | O31 | [0,3) | - | `((true && register:16:8 != const:0:8) || (true && register:16:8 == const:0:8))` | must | 16 |
| computed dependency | computed | O31 | [0,3) | O32 | [0,8) | - | `((true && register:16:8 != const:0:8) || (true && register:16:8 == const:0:8))` | must | 17 |
| exact bits | exact identity | O32 | [0,8) | O33 | [0,8) | - | `((true && register:16:8 != const:0:8) || (true && register:16:8 == const:0:8))` | must | 18 |
| computed dependency | computed | O34 | unspecified | O20 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O35 | unspecified | O20 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O37 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O38 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | mask | O21 | unspecified | O22 | unspecified | - | `true` | may | 3 |
| computed dependency | mask | O39 | unspecified | O22 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O40 | unspecified | O23 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O41 | unspecified | O23 | unspecified | - | `true` | may | 4 |
| computed dependency | mask | O22 | unspecified | O24 | unspecified | - | `true` | may | 5 |
| computed dependency | mask | O23 | unspecified | O24 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O37 | unspecified | O25 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O38 | unspecified | O25 | unspecified | - | `true` | may | 8 |
| computed dependency | mask | O25 | unspecified | O26 | unspecified | - | `true` | may | 9 |
| computed dependency | mask | O39 | unspecified | O26 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O43 | unspecified | O27 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O41 | unspecified | O27 | unspecified | - | `true` | may | 10 |
| computed dependency | mask | O26 | unspecified | O28 | unspecified | - | `true` | may | 11 |
| computed dependency | mask | O27 | unspecified | O28 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O37 | unspecified | O29 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O44 | unspecified | O29 | unspecified | - | `true` | may | 14 |
| computed dependency | computed | O29 | unspecified | O30 | unspecified | - | `true` | may | 15 |
| computed dependency | computed | O41 | unspecified | O30 | unspecified | - | `true` | may | 15 |
| computed dependency | mask | O30 | unspecified | O31 | unspecified | - | `true` | may | 16 |
| computed dependency | mask | O45 | unspecified | O31 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O31 | unspecified | O32 | unspecified | - | `true` | may | 17 |
| semantic quantity | computed | O31 | unspecified | O32 | unspecified | - | `true` | hypothesis | 17 |
| computed dependency | computed | O46 | unspecified | O32 | unspecified | - | `true` | may | 17 |
| exact bits | exact identity | O32 | [0,8) | O33 | [0,8) | - | `true` | must | 18 |
| PHI alternative | PHI alternative | O38 | unspecified | O44 | unspecified | 3 | `true` | may | 44 |
| PHI alternative | PHI alternative | O38 | unspecified | O44 | unspecified | 4 | `true` | may | 44 |

## Independent machine oracle

### MUST

- The join retains two guarded reaching STORE alternatives with an exact full-byte source mapping.
- The packed state fact selects container bits [3,6) and survives schema-v57 round-trip.
- Backward transparent traversal separates INT_OR's exact preserved-bit mappings from its constant-filled bits.

### MAY

- Each branch's STORE operand is the computed INT_OR output, not a copy of the prior LOAD.

### MUST NOT

- The selected three-bit range is widened into an unsupported whole-byte semantic field.
- The two mutually exclusive STORE routes are collapsed into one unconditional exact value.

## Unresolved frontiers

- **unmodeled_dependency_relation** at `packed_memory_epoch_rmw/V2` / context C0: Transparent value flow stopped before every packed-field route was resolved.
- **unmodeled_dependency_relation** at `packed_memory_epoch_rmw/V6` / context C1: Transparent value flow stopped before every packed-field route was resolved.
- **local_store_not_proven_reaching** at `packed_memory_epoch_rmw/O3` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `packed_memory_epoch_rmw/O9` / G0 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `packed_memory_epoch_rmw/O3` / G0 / context C0 / bits [6,8): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
- **local_store_not_proven_reaching** at `packed_memory_epoch_rmw/O3` / G0 / context C0 / bits [0,3): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
- **local_store_not_proven_reaching** at `packed_memory_epoch_rmw/O9` / G0 / context C1 / bits [6,8): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
- **local_store_not_proven_reaching** at `packed_memory_epoch_rmw/O9` / G0 / context C1 / bits [0,3): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
