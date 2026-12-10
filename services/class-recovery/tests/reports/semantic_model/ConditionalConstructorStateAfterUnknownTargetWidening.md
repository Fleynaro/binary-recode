# ConditionalConstructorStateAfterUnknownTargetWidening

A separate CALLIND caller uses an unconstrained incoming target after the same conditional constructor state. Historical STORE and payload observations remain in the graph, while current discriminator state becomes explicitly incomplete because the unknown target may mutate the object.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-6-open-target-state-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 58 / 73 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 12 / 9 |
| Current memory-state facts | 3 |
| Call input / return queries | 0 / 4 |
| Relations / fields / type uses / frontiers | 163 / 12 / 220 / 15 |
| Source instructions / exact encodings / observed bytes | 23 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `conditional_constructor_unknown_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `conditional_constructor_no_write_target` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `conditional_constructor_direct_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `conditional_constructor_unknown_caller` at `ram:0xa20c00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1-6-microsoft-x64-call-preservation; established: yes; return address: unknown B; stack pointer: unknown; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `conditional_constructor_no_write_target` at `ram:0xa20b00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1-6-microsoft-x64-call-preservation; established: yes; return address: unknown B; stack pointer: unknown; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `conditional_constructor_direct_caller` at `ram:0xa20a00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1-6-microsoft-x64-call-preservation; established: yes; return address: unknown B; stack pointer: unknown; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function conditional_constructor_direct_caller

Entry: `ram:0xa20a00`; graph revision: 2; operations: 28; values: 35.

### Independent source-model oracle

```c
struct TaggedObject { unsigned int reserved; unsigned int kind; unsigned long long first; unsigned long long second; };
void constructor_state(TaggedObject *p, bool overwrite) {
    p->kind = 1;
    if (overwrite) p->kind = 2;
    if (p->kind == 1) { proven_no_write_target(p); observe(p->first); }
    else if (p->kind == 2) { proven_no_write_target(p); observe(p->second); }
    observe(p->shared);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20a00 | 0 | COPY | register:0x30:8 | register:0x8:8 |
| ram:0xa20a00 | 1 | INT_ADD | unique:0xa20b00:8 | register:0x30:8, const:0x4:8 |
| ram:0xa20a00 | 2 | STORE | - | const:0x1:8, unique:0xa20b00:8, const:0x1:4 |
| ram:0xa20a00 | 3 | CBRANCH | - | const:0xa20a03:8, register:0x90:1 |
| ram:0xa20a01 | 0 | BRANCH | - | const:0xa20a04:8 |
| ram:0xa20a03 | 0 | INT_ADD | unique:0xa20b08:8 | register:0x30:8, const:0x4:8 |
| ram:0xa20a03 | 1 | STORE | - | const:0x1:8, unique:0xa20b08:8, const:0x2:4 |
| ram:0xa20a03 | 2 | BRANCH | - | const:0xa20a04:8 |
| ram:0xa20a04 | 0 | INT_ADD | unique:0xa20b10:8 | register:0x30:8, const:0x4:8 |
| ram:0xa20a04 | 1 | LOAD | register:0x10:4 | const:0x1:8, unique:0xa20b10:8 |
| ram:0xa20a04 | 2 | INT_EQUAL | unique:0xa20b18:1 | register:0x10:4, const:0x1:4 |
| ram:0xa20a04 | 3 | CBRANCH | - | const:0xa20a07:8, unique:0xa20b18:1 |
| ram:0xa20a05 | 0 | INT_EQUAL | unique:0xa20b19:1 | register:0x10:4, const:0x2:4 |
| ram:0xa20a05 | 1 | CBRANCH | - | const:0xa20a09:8, unique:0xa20b19:1 |
| ram:0xa20a06 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20a07 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0xa20a07 | 1 | CALL | - | const:0xa20b00:8 |
| ram:0xa20a08 | 0 | INT_ADD | unique:0xa20b20:8 | register:0x30:8, const:0x20:8 |
| ram:0xa20a08 | 1 | LOAD | unique:0xa20b28:8 | const:0x1:8, unique:0xa20b20:8 |
| ram:0xa20a08 | 2 | BRANCH | - | const:0xa20a0c:8 |
| ram:0xa20a09 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0xa20a09 | 1 | CALL | - | const:0xa20b00:8 |
| ram:0xa20a0a | 0 | INT_ADD | unique:0xa20b30:8 | register:0x30:8, const:0x28:8 |
| ram:0xa20a0a | 1 | LOAD | unique:0xa20b38:8 | const:0x1:8, unique:0xa20b30:8 |
| ram:0xa20a0a | 2 | BRANCH | - | const:0xa20a0c:8 |
| ram:0xa20a0c | 0 | INT_ADD | unique:0xa20b40:8 | register:0x30:8, const:0x30:8 |
| ram:0xa20a0c | 1 | LOAD | unique:0xa20b48:8 | const:0x1:8, unique:0xa20b40:8 |
| ram:0xa20a0c | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  B_F0_6["block 6"]
  B_F0_7["block 7"]
  B_F0_8["block 8"]
  B_F0_9["block 9"]
  B_F0_10["block 10"]
  B_F0_11["block 11"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_4
  B_F0_3 -->|e5 / unconditional| B_F0_4
  B_F0_4 -->|e6 / guarded| B_F0_7
  B_F0_4 -->|e7 / guarded| B_F0_5
  B_F0_5 -->|e8 / guarded| B_F0_9
  B_F0_5 -->|e9 / guarded| B_F0_6
  B_F0_7 -->|e10 / unconditional| B_F0_8
  B_F0_8 -->|e11 / unconditional| B_F0_11
  B_F0_9 -->|e12 / unconditional| B_F0_10
  B_F0_10 -->|e13 / unconditional| B_F0_11
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:144:1 != 0` | no |
| 3 | 1 | 2 | `register:144:1 == 0` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |
| 6 | 4 | 7 | `value:v7[register:16:4] == const:1:4` | no |
| 7 | 4 | 5 | `value:v7[register:16:4] != const:1:4` | no |
| 8 | 5 | 9 | `value:v7[register:16:4] == const:2:4` | no |
| 9 | 5 | 6 | `value:v7[register:16:4] != const:2:4` | no |
| 10 | 7 | 8 | `true` | no |
| 11 | 8 | 11 | `true` | no |
| 12 | 9 | 10 | `true` | no |
| 13 | 10 | 11 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | write | 4 | no |
| 2 | 7 | 4 bytes | write | 4 | no |
| 3 | 10 | 4 bytes | read | 4 | no |
| 4 | 19 | 8 bytes | read | 32 | yes |
| 5 | 24 | 8 bytes | read | 40 | yes |
| 6 | 27 | 8 bytes | read | 48 | yes |

## Function conditional_constructor_no_write_target

Entry: `ram:0xa20b00`; graph revision: 1; operations: 2; values: 2.

### Independent source-model oracle

```c
unsigned long long proven_no_write_target(TaggedObject *p) {
    // The machine body defines its RAX result and performs no memory STORE.
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20b00 | 0 | COPY | register:0x0:8 | const:0x0:8 |
| ram:0xa20b00 | 1 | RETURN | - | const:0x0:8 |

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

## Function conditional_constructor_unknown_caller

Entry: `ram:0xa20c00`; graph revision: 3; operations: 28; values: 36.

### Independent source-model oracle

```c
void unknown_target_state(TaggedObject *p) {
    p->kind = 1;
    if (runtime_choice()) p->kind = 2;
    call_indirect(unknown_target, p);
    if (p->kind == 1) observe(p->first);
    else if (p->kind == 2) observe(p->second);
    observe(p->shared);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20c00 | 0 | COPY | register:0x30:8 | register:0x8:8 |
| ram:0xa20c00 | 1 | INT_ADD | unique:0xa20d00:8 | register:0x30:8, const:0x4:8 |
| ram:0xa20c00 | 2 | STORE | - | const:0x1:8, unique:0xa20d00:8, const:0x1:4 |
| ram:0xa20c00 | 3 | CBRANCH | - | const:0xa20c03:8, register:0x90:1 |
| ram:0xa20c01 | 0 | BRANCH | - | const:0xa20c04:8 |
| ram:0xa20c03 | 0 | INT_ADD | unique:0xa20d08:8 | register:0x30:8, const:0x4:8 |
| ram:0xa20c03 | 1 | STORE | - | const:0x1:8, unique:0xa20d08:8, const:0x2:4 |
| ram:0xa20c03 | 2 | BRANCH | - | const:0xa20c04:8 |
| ram:0xa20c04 | 0 | INT_ADD | unique:0xa20d10:8 | register:0x30:8, const:0x4:8 |
| ram:0xa20c04 | 1 | LOAD | register:0x10:4 | const:0x1:8, unique:0xa20d10:8 |
| ram:0xa20c04 | 2 | INT_EQUAL | unique:0xa20d18:1 | register:0x10:4, const:0x1:4 |
| ram:0xa20c04 | 3 | CBRANCH | - | const:0xa20c07:8, unique:0xa20d18:1 |
| ram:0xa20c05 | 0 | INT_EQUAL | unique:0xa20d19:1 | register:0x10:4, const:0x2:4 |
| ram:0xa20c05 | 1 | CBRANCH | - | const:0xa20c09:8, unique:0xa20d19:1 |
| ram:0xa20c06 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20c07 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0xa20c07 | 1 | CALLIND | - | register:0x0:8 |
| ram:0xa20c08 | 0 | INT_ADD | unique:0xa20d20:8 | register:0x30:8, const:0x20:8 |
| ram:0xa20c08 | 1 | LOAD | unique:0xa20d28:8 | const:0x1:8, unique:0xa20d20:8 |
| ram:0xa20c08 | 2 | BRANCH | - | const:0xa20c0c:8 |
| ram:0xa20c09 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0xa20c09 | 1 | CALLIND | - | register:0x0:8 |
| ram:0xa20c0a | 0 | INT_ADD | unique:0xa20d30:8 | register:0x30:8, const:0x28:8 |
| ram:0xa20c0a | 1 | LOAD | unique:0xa20d38:8 | const:0x1:8, unique:0xa20d30:8 |
| ram:0xa20c0a | 2 | BRANCH | - | const:0xa20c0c:8 |
| ram:0xa20c0c | 0 | INT_ADD | unique:0xa20d40:8 | register:0x30:8, const:0x30:8 |
| ram:0xa20c0c | 1 | LOAD | unique:0xa20d48:8 | const:0x1:8, unique:0xa20d40:8 |
| ram:0xa20c0c | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  B_F2_4["block 4"]
  B_F2_5["block 5"]
  B_F2_6["block 6"]
  B_F2_7["block 7"]
  B_F2_8["block 8"]
  B_F2_9["block 9"]
  B_F2_10["block 10"]
  B_F2_11["block 11"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
  B_F2_2 -->|e4 / unconditional| B_F2_4
  B_F2_3 -->|e5 / unconditional| B_F2_4
  B_F2_4 -->|e6 / guarded| B_F2_7
  B_F2_4 -->|e7 / guarded| B_F2_5
  B_F2_5 -->|e8 / guarded| B_F2_9
  B_F2_5 -->|e9 / guarded| B_F2_6
  B_F2_7 -->|e10 / unconditional| B_F2_8
  B_F2_8 -->|e11 / unconditional| B_F2_11
  B_F2_9 -->|e12 / unconditional| B_F2_10
  B_F2_10 -->|e13 / unconditional| B_F2_11
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:144:1 != 0` | no |
| 3 | 1 | 2 | `register:144:1 == 0` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |
| 6 | 4 | 7 | `value:v7[register:16:4] == const:1:4` | no |
| 7 | 4 | 5 | `value:v7[register:16:4] != const:1:4` | no |
| 8 | 5 | 9 | `value:v7[register:16:4] == const:2:4` | no |
| 9 | 5 | 6 | `value:v7[register:16:4] != const:2:4` | no |
| 10 | 7 | 8 | `true` | no |
| 11 | 8 | 11 | `true` | no |
| 12 | 9 | 10 | `true` | no |
| 13 | 10 | 11 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | write | 4 | no |
| 2 | 7 | 4 bytes | write | 4 | no |
| 3 | 10 | 4 bytes | read | 4 | no |
| 4 | 19 | 8 bytes | read | 32 | yes |
| 5 | 24 | 8 bytes | read | 40 | yes |
| 6 | 27 | 8 bytes | read | 48 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O30 (F0/V3), O45 (F0/V18) |
| 1 | O37 (F0/V10), O40 (F0/V13), O53 (F0/V26) |
| 2 | O66 (F1/V1), O67 (F1/V2) |
| 3 | O98 (F2/V3), O113 (F2/V18) |
| 4 | O105 (F2/V10), O108 (F2/V13), O121 (F2/V26) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O30, O45 | `copy.same-width.bits.v1` |
| 1 | O37, O40, O53 | `copy.same-width.bits.v1` |
| 2 | O66, O67 | `copy.same-width.bits.v1` |
| 3 | O98, O113 | `copy.same-width.bits.v1` |
| 4 | O105, O108, O121 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 4 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G0 | 4 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && register:144:1 != 0)` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | must | machine observation |
| G2 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | machine observation |
| G3 | 40 | 8 bytes | whole access |  | read | unknown (no typed use) | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | machine observation |
| G4 | 48 | 8 bytes | whole access |  | read | unknown (no typed use) | `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | machine observation |
| G5 | 4 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G5 | 4 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && register:144:1 != 0)` | must | machine observation |
| G6 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | must | machine observation |
| G7 | 32 | 8 bytes | whole access |  | read | unknown (no typed use) | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | machine observation |
| G8 | 40 | 8 bytes | whole access |  | read | unknown (no typed use) | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | machine observation |
| G9 | 48 | 8 bytes | whole access |  | read | unknown (no typed use) | `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G5 | 1 | yes | +0x4/4B / W | F0, F1, F6, F7 |
| S1 | G1, G6 | 1 | yes | +0x4/4B / R / integer | F2, F8 |
| S2 | G2, G7 | 1 | yes | +0x20/8B / R | F3, F9 |
| S3 | G3, G8 | 1 | yes | +0x28/8B / R | F4, F10 |
| S4 | G4, G9 | 1 | no | +0x30/8B / R | F5, F11 |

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
| G17 | unknown origin | - | - | unknown |
| G18 | unknown origin | - | - | unknown |
| G19 | unknown origin | - | - | unknown |
| G20 | unknown origin | - | - | unknown |
| G21 | unknown origin | - | - | unknown |
| G22 | unknown origin | - | - | unknown |
| G23 | unknown origin | - | - | unknown |
| G24 | unknown origin | - | - | unknown |
| G25 | unknown origin | - | - | unknown |
| G26 | unknown origin | - | - | unknown |
| G27 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G7 | +0x4 / 4 bytes | `O86 (conditional_constructor_direct_caller / op19)` | complete alternatives | `O74 (conditional_constructor_direct_caller / op7)` = `O120 (conditional_constructor_direct_caller / V25)` / contexts C7 (`0x2`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O70 (conditional_constructor_direct_caller / op3)` = `O116 (conditional_constructor_direct_caller / V21)` / contexts C6 (`0x1`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))` | C58 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | yes |
| G8 | +0x4 / 4 bytes | `O91 (conditional_constructor_direct_caller / op24)` | complete alternatives | `O74 (conditional_constructor_direct_caller / op7)` = `O120 (conditional_constructor_direct_caller / V25)` / contexts C7 (`0x2`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O70 (conditional_constructor_direct_caller / op3)` = `O116 (conditional_constructor_direct_caller / V21)` / contexts C6 (`0x1`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))` | C59 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | yes |
| G9 | +0x4 / 4 bytes | `O94 (conditional_constructor_direct_caller / op27)` | complete alternatives | `O74 (conditional_constructor_direct_caller / op7)` = `O120 (conditional_constructor_direct_caller / V25)` / contexts C7 (`0x2`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O70 (conditional_constructor_direct_caller / op3)` = `O116 (conditional_constructor_direct_caller / V21)` / contexts C6 (`0x1`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O74 (conditional_constructor_direct_caller / op7)` = `O120 (conditional_constructor_direct_caller / V25)` / contexts C7 (`0x2`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O70 (conditional_constructor_direct_caller / op3)` = `O116 (conditional_constructor_direct_caller / V21)` / contexts C6 (`0x1`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))` | C60 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O86 (conditional_constructor_direct_caller / op19)` | `O74 (conditional_constructor_direct_caller / op7)` | `O84 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C61 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O86 (conditional_constructor_direct_caller / op19)` | `O70 (conditional_constructor_direct_caller / op3)` | `O84 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C61 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O91 (conditional_constructor_direct_caller / op24)` | `O74 (conditional_constructor_direct_caller / op7)` | `O89 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C62 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O91 (conditional_constructor_direct_caller / op24)` | `O70 (conditional_constructor_direct_caller / op3)` | `O89 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C62 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O94 (conditional_constructor_direct_caller / op27)` | `O74 (conditional_constructor_direct_caller / op7)` | `O89 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C62 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O94 (conditional_constructor_direct_caller / op27)` | `O70 (conditional_constructor_direct_caller / op3)` | `O89 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C62 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O94 (conditional_constructor_direct_caller / op27)` | `O74 (conditional_constructor_direct_caller / op7)` | `O84 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C61 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O94 (conditional_constructor_direct_caller / op27)` | `O70 (conditional_constructor_direct_caller / op3)` | `O84 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C61 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (conditional_constructor_unknown_caller / op3)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (conditional_constructor_unknown_caller / op3)` |
| `O31 (conditional_constructor_unknown_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (conditional_constructor_unknown_caller / op3)` |
| `O31 (conditional_constructor_unknown_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (conditional_constructor_unknown_caller / op3)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O6 (conditional_constructor_unknown_caller / op7)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:144:1 != 0)` | `O6 (conditional_constructor_unknown_caller / op7)` |
| `O32 (conditional_constructor_unknown_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O6 (conditional_constructor_unknown_caller / op7)` |
| `O32 (conditional_constructor_unknown_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:144:1 != 0)` | `O6 (conditional_constructor_unknown_caller / op7)` |
| `O53 (conditional_constructor_unknown_caller / V26)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O9 (conditional_constructor_unknown_caller / op10)` |
| `O53 (conditional_constructor_unknown_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O9 (conditional_constructor_unknown_caller / op10)` |
| `O33 (conditional_constructor_unknown_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O9 (conditional_constructor_unknown_caller / op10)` |
| `O33 (conditional_constructor_unknown_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O9 (conditional_constructor_unknown_caller / op10)` |
| `O28 (conditional_constructor_unknown_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O18 (conditional_constructor_unknown_caller / op19)` |
| `O28 (conditional_constructor_unknown_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O18 (conditional_constructor_unknown_caller / op19)` |
| `O38 (conditional_constructor_unknown_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O18 (conditional_constructor_unknown_caller / op19)` |
| `O38 (conditional_constructor_unknown_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O18 (conditional_constructor_unknown_caller / op19)` |
| `O29 (conditional_constructor_unknown_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O23 (conditional_constructor_unknown_caller / op24)` |
| `O29 (conditional_constructor_unknown_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O23 (conditional_constructor_unknown_caller / op24)` |
| `O41 (conditional_constructor_unknown_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O23 (conditional_constructor_unknown_caller / op24)` |
| `O41 (conditional_constructor_unknown_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O23 (conditional_constructor_unknown_caller / op24)` |
| `O62 (conditional_constructor_unknown_caller / V35)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O26 (conditional_constructor_unknown_caller / op27)` |
| `O62 (conditional_constructor_unknown_caller / V35)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O26 (conditional_constructor_unknown_caller / op27)` |
| `O43 (conditional_constructor_unknown_caller / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O26 (conditional_constructor_unknown_caller / op27)` |
| `O43 (conditional_constructor_unknown_caller / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O26 (conditional_constructor_unknown_caller / op27)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O70 (conditional_constructor_direct_caller / op3)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O70 (conditional_constructor_direct_caller / op3)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O70 (conditional_constructor_direct_caller / op3)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O70 (conditional_constructor_direct_caller / op3)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && register:144:1 != 0)` | `O74 (conditional_constructor_direct_caller / op7)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && register:144:1 != 0)` | `O74 (conditional_constructor_direct_caller / op7)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && register:144:1 != 0)` | `O74 (conditional_constructor_direct_caller / op7)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && register:144:1 != 0)` | `O74 (conditional_constructor_direct_caller / op7)` |
| `O121 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O77 (conditional_constructor_direct_caller / op10)` |
| `O121 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O77 (conditional_constructor_direct_caller / op10)` |
| `O101 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O77 (conditional_constructor_direct_caller / op10)` |
| `O101 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O77 (conditional_constructor_direct_caller / op10)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O86 (conditional_constructor_direct_caller / op19)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O86 (conditional_constructor_direct_caller / op19)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O86 (conditional_constructor_direct_caller / op19)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O86 (conditional_constructor_direct_caller / op19)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O91 (conditional_constructor_direct_caller / op24)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O91 (conditional_constructor_direct_caller / op24)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O91 (conditional_constructor_direct_caller / op24)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O91 (conditional_constructor_direct_caller / op24)` |
| `O129 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O94 (conditional_constructor_direct_caller / op27)` |
| `O129 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O94 (conditional_constructor_direct_caller / op27)` |
| `O111 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O94 (conditional_constructor_direct_caller / op27)` |
| `O111 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O94 (conditional_constructor_direct_caller / op27)` |
| `O50 (conditional_constructor_unknown_caller / V23)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (conditional_constructor_unknown_caller / op4)` |
| `O35 (conditional_constructor_unknown_caller / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O10 (conditional_constructor_unknown_caller / op11)` |
| `O34 (conditional_constructor_unknown_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O10 (conditional_constructor_unknown_caller / op11)` |
| `O35 (conditional_constructor_unknown_caller / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O11 (conditional_constructor_unknown_caller / op12)` |
| `O36 (conditional_constructor_unknown_caller / V9)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O12 (conditional_constructor_unknown_caller / op13)` |
| `O34 (conditional_constructor_unknown_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O12 (conditional_constructor_unknown_caller / op13)` |
| `O36 (conditional_constructor_unknown_caller / V9)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O13 (conditional_constructor_unknown_caller / op14)` |
| `O118 (conditional_constructor_direct_caller / V23)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O71 (conditional_constructor_direct_caller / op4)` |
| `O103 (conditional_constructor_direct_caller / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O78 (conditional_constructor_direct_caller / op11)` |
| `O102 (conditional_constructor_direct_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O78 (conditional_constructor_direct_caller / op11)` |
| `O103 (conditional_constructor_direct_caller / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O79 (conditional_constructor_direct_caller / op12)` |
| `O104 (conditional_constructor_direct_caller / V9)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O80 (conditional_constructor_direct_caller / op13)` |
| `O102 (conditional_constructor_direct_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O80 (conditional_constructor_direct_caller / op13)` |
| `O104 (conditional_constructor_direct_caller / V9)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O81 (conditional_constructor_direct_caller / op14)` |
| `O31 (conditional_constructor_unknown_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (conditional_constructor_unknown_caller / op3)` |
| `O32 (conditional_constructor_unknown_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:144:1 != 0)` | `O6 (conditional_constructor_unknown_caller / op7)` |
| `O33 (conditional_constructor_unknown_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O9 (conditional_constructor_unknown_caller / op10)` |
| `O38 (conditional_constructor_unknown_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O18 (conditional_constructor_unknown_caller / op19)` |
| `O41 (conditional_constructor_unknown_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O23 (conditional_constructor_unknown_caller / op24)` |
| `O43 (conditional_constructor_unknown_caller / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O26 (conditional_constructor_unknown_caller / op27)` |
| `O57 (conditional_constructor_unknown_caller / V30)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O16 (conditional_constructor_unknown_caller / op17)` |
| `O57 (conditional_constructor_unknown_caller / V30)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O21 (conditional_constructor_unknown_caller / op22)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C6 / `true` | `O70 (conditional_constructor_direct_caller / op3)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `(true && register:144:1 != 0)` | `O74 (conditional_constructor_direct_caller / op7)` |
| `O101 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O77 (conditional_constructor_direct_caller / op10)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O86 (conditional_constructor_direct_caller / op19)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O91 (conditional_constructor_direct_caller / op24)` |
| `O111 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O94 (conditional_constructor_direct_caller / op27)` |
| `O125 (conditional_constructor_direct_caller / V30)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O84 (conditional_constructor_direct_caller / op17)` |
| `O125 (conditional_constructor_direct_caller / V30)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O89 (conditional_constructor_direct_caller / op22)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (conditional_constructor_unknown_caller / op3)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:144:1 != 0)` | `O6 (conditional_constructor_unknown_caller / op7)` |
| `O37 (conditional_constructor_unknown_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O15 (conditional_constructor_unknown_caller / op16)` |
| `O40 (conditional_constructor_unknown_caller / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O20 (conditional_constructor_unknown_caller / op21)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O70 (conditional_constructor_direct_caller / op3)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && register:144:1 != 0)` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && register:144:1 != 0)` | `O74 (conditional_constructor_direct_caller / op7)` |
| `O105 (conditional_constructor_direct_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O83 (conditional_constructor_direct_caller / op16)` |
| `O108 (conditional_constructor_direct_caller / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O88 (conditional_constructor_direct_caller / op21)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O84 (conditional_constructor_direct_caller / op17)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O84 (conditional_constructor_direct_caller / op17)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O89 (conditional_constructor_direct_caller / op22)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O89 (conditional_constructor_direct_caller / op22)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (conditional_constructor_unknown_caller / op3)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:144:1 != 0)` | `O6 (conditional_constructor_unknown_caller / op7)` |
| `O53 (conditional_constructor_unknown_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O9 (conditional_constructor_unknown_caller / op10)` |
| `O28 (conditional_constructor_unknown_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O18 (conditional_constructor_unknown_caller / op19)` |
| `O29 (conditional_constructor_unknown_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O23 (conditional_constructor_unknown_caller / op24)` |
| `O62 (conditional_constructor_unknown_caller / V35)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O26 (conditional_constructor_unknown_caller / op27)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C6 / `true` | `O70 (conditional_constructor_direct_caller / op3)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `(true && register:144:1 != 0)` | `O74 (conditional_constructor_direct_caller / op7)` |
| `O121 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O77 (conditional_constructor_direct_caller / op10)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O86 (conditional_constructor_direct_caller / op19)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O91 (conditional_constructor_direct_caller / op24)` |
| `O129 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O94 (conditional_constructor_direct_caller / op27)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O84 (conditional_constructor_direct_caller / op17)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O84 (conditional_constructor_direct_caller / op17)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O89 (conditional_constructor_direct_caller / op22)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O89 (conditional_constructor_direct_caller / op22)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:144:1 != 0)` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C6 / `true` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `(true && register:144:1 != 0)` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O84 (conditional_constructor_direct_caller / op17)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O84 (conditional_constructor_direct_caller / op17)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O89 (conditional_constructor_direct_caller / op22)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O89 (conditional_constructor_direct_caller / op22)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O86 (conditional_constructor_direct_caller / op19)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O91 (conditional_constructor_direct_caller / op24)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C28 / `(true && register:144:1 != 0)` | `O5 (conditional_constructor_unknown_caller / op6)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C29 / `(true && register:144:1 != 0)` | `O5 (conditional_constructor_unknown_caller / op6)` |
| `O33 (conditional_constructor_unknown_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C31 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O8 (conditional_constructor_unknown_caller / op9)` |
| `O53 (conditional_constructor_unknown_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | none | must | C31 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O8 (conditional_constructor_unknown_caller / op9)` |
| `O38 (conditional_constructor_unknown_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C33 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O17 (conditional_constructor_unknown_caller / op18)` |
| `O28 (conditional_constructor_unknown_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C33 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O17 (conditional_constructor_unknown_caller / op18)` |
| `O41 (conditional_constructor_unknown_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C35 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O22 (conditional_constructor_unknown_caller / op23)` |
| `O29 (conditional_constructor_unknown_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C35 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O22 (conditional_constructor_unknown_caller / op23)` |
| `O43 (conditional_constructor_unknown_caller / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C37 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O25 (conditional_constructor_unknown_caller / op26)` |
| `O62 (conditional_constructor_unknown_caller / V35)` | data pointer | 64 bits | whole value | upper requirement | none | must | C37 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O25 (conditional_constructor_unknown_caller / op26)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C40 / `(true && register:144:1 != 0)` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C41 / `(true && register:144:1 != 0)` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C42 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C43 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C44 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C45 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O101 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C47 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O76 (conditional_constructor_direct_caller / op9)` |
| `O121 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | none | must | C47 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O76 (conditional_constructor_direct_caller / op9)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C49 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C50 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C51 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C49 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C50 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C51 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C53 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C54 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C55 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C53 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C54 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C55 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O111 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C57 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O93 (conditional_constructor_direct_caller / op26)` |
| `O129 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | none | must | C57 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O93 (conditional_constructor_direct_caller / op26)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C28 / `(true && register:144:1 != 0)` | `O5 (conditional_constructor_unknown_caller / op6)` |
| `O30 (conditional_constructor_unknown_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C29 / `(true && register:144:1 != 0)` | `O5 (conditional_constructor_unknown_caller / op6)` |
| `O53 (conditional_constructor_unknown_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C31 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O8 (conditional_constructor_unknown_caller / op9)` |
| `O28 (conditional_constructor_unknown_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C33 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O17 (conditional_constructor_unknown_caller / op18)` |
| `O29 (conditional_constructor_unknown_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C35 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O22 (conditional_constructor_unknown_caller / op23)` |
| `O62 (conditional_constructor_unknown_caller / V35)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C37 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O25 (conditional_constructor_unknown_caller / op26)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C40 / `(true && register:144:1 != 0)` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C41 / `(true && register:144:1 != 0)` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C42 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C43 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C44 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O98 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C45 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O121 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C47 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O76 (conditional_constructor_direct_caller / op9)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C49 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C50 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O96 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C51 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C53 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C54 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O97 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C55 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O129 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C57 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O93 (conditional_constructor_direct_caller / op26)` |
| `O31 (conditional_constructor_unknown_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O1 (conditional_constructor_unknown_caller / op2)` |
| `O32 (conditional_constructor_unknown_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C28 / `(true && register:144:1 != 0)` | `O5 (conditional_constructor_unknown_caller / op6)` |
| `O32 (conditional_constructor_unknown_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C29 / `(true && register:144:1 != 0)` | `O5 (conditional_constructor_unknown_caller / op6)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && register:144:1 != 0)` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O99 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O69 (conditional_constructor_direct_caller / op2)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C40 / `(true && register:144:1 != 0)` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C41 / `(true && register:144:1 != 0)` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C42 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C43 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C44 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O100 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C45 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O73 (conditional_constructor_direct_caller / op6)` |
| `O106 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C49 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O85 (conditional_constructor_direct_caller / op18)` |
| `O109 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C53 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O90 (conditional_constructor_direct_caller / op23)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C28 / `(true && register:144:1 != 0)` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C29 / `(true && register:144:1 != 0)` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C40 / `(true && register:144:1 != 0)` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C41 / `(true && register:144:1 != 0)` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C42 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C43 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C44 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C45 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C28 / `(true && register:144:1 != 0)` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O45 (conditional_constructor_unknown_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C29 / `(true && register:144:1 != 0)` | `O0 (conditional_constructor_unknown_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C22 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C23 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C24 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C25 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C40 / `(true && register:144:1 != 0)` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C41 / `(true && register:144:1 != 0)` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C42 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C43 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C44 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |
| `O113 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C45 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O68 (conditional_constructor_direct_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #9 / local observation / conditional_constructor_direct_caller / G7 +0x20 / 8 bytes / operation conditional_constructor_direct_caller O19 / constant address / original guard C58 `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O1 | C22 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` |
| field #9 / local observation / conditional_constructor_direct_caller / G7 +0x20 / 8 bytes / operation conditional_constructor_direct_caller O19 / constant address / original guard C58 `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O1 | C23 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` |
| field #10 / local observation / conditional_constructor_direct_caller / G8 +0x28 / 8 bytes / operation conditional_constructor_direct_caller O24 / constant address / original guard C59 `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O2 | C24 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` |
| field #10 / local observation / conditional_constructor_direct_caller / G8 +0x28 / 8 bytes / operation conditional_constructor_direct_caller O24 / constant address / original guard C59 `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O2 | C25 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C2 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C2 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C3 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C3 | 0 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C3 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C3 | 1 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C4 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C4 | 0 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C4 | 0 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C4 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C4 | 1 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C4 | 1 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C5 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C5 | 0 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C5 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C5 | 1 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C5 | 2 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C5 | 2 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C5 | 2 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C5 | 3 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C5 | 3 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C5 | 3 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C7 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C8 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C8 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C9 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C9 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C9 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C9 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C10 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C10 | 0 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C10 | 0 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C10 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C10 | 1 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C10 | 1 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C11 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C11 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C11 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C11 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C11 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C11 | 2 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C11 | 2 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C11 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C11 | 3 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C11 | 3 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C22 | 0 | yes | F2 | O118 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C22 | 0 | yes | F2 | O118 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C22 | 1 | yes | F2 | O118 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C22 | 1 | yes | F2 | O118 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C23 | 0 | yes | F2 | O118 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C23 | 0 | yes | F2 | O118 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C23 | 1 | yes | F2 | O118 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C23 | 1 | yes | F2 | O118 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C24 | 0 | yes | F2 | O118 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C24 | 0 | yes | F2 | O118 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C24 | 0 | yes | F2 | O118 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C24 | 1 | yes | F2 | O118 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C24 | 1 | yes | F2 | O118 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C24 | 1 | yes | F2 | O118 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C25 | 0 | yes | F2 | O118 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C25 | 0 | yes | F2 | O118 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C25 | 0 | yes | F2 | O118 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C25 | 1 | yes | F2 | O118 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C25 | 1 | yes | F2 | O118 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C25 | 1 | yes | F2 | O118 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C27 | 0 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C28 | 0 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C29 | 0 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C30 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C30 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C31 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C31 | 1 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C31 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C31 | 2 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C31 | 2 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C31 | 3 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C32 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C32 | 0 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C32 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C32 | 1 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C33 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C33 | 0 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C33 | 1 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C33 | 1 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C33 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C33 | 2 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C33 | 2 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C33 | 2 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C33 | 3 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C33 | 3 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C34 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C34 | 0 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C34 | 0 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C34 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C34 | 1 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C34 | 1 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C35 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C35 | 0 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C35 | 0 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C35 | 1 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C35 | 1 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C35 | 1 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C35 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C35 | 2 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C35 | 2 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C35 | 2 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C35 | 2 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C35 | 3 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C35 | 3 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C35 | 3 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C36 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C36 | 0 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C36 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C36 | 1 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C36 | 2 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C36 | 2 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C36 | 2 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C36 | 3 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C36 | 3 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C36 | 3 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 0 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 0 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 1 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 1 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 1 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 2 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 2 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 2 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 2 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 3 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 3 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 3 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 3 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 3 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 4 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 4 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 4 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 5 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 5 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 6 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 6 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 6 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 6 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 6 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 7 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 7 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 7 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 7 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 8 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 8 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 8 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 8 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 9 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 9 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 9 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 9 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 9 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 10 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 10 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 10 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 11 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 11 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 11 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 11 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 12 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 12 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 12 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 12 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 12 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 13 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 13 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 13 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 13 | yes | F0 | - | B4 | e6 | `==` | O34 (32) | O48 (32) | O10 | may |
| C37 | 14 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 14 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 14 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C37 | 14 | yes | F0 | - | B1 | e3 | `== 0` | O50 (8) | - | - | may |
| C37 | 15 | yes | F0 | - | B1 | e2 | `!= 0` | O50 (8) | - | - | may |
| C37 | 15 | yes | F0 | - | B4 | e7 | `!=` | O34 (32) | O48 (32) | O10 | may |
| C37 | 15 | yes | F0 | - | B5 | e8 | `==` | O34 (32) | O52 (32) | O12 | may |
| C39 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C40 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C41 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C42 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C42 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C42 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C42 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C42 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C43 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C43 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C43 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C43 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C43 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C44 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C44 | 0 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C44 | 0 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C44 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C44 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C44 | 1 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C44 | 1 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C45 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C45 | 0 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C45 | 0 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C45 | 0 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C45 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C45 | 1 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C45 | 1 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C46 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C46 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C47 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C47 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C47 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C47 | 2 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C47 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C47 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C48 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C48 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C48 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C48 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C49 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C49 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C49 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C49 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C49 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C49 | 2 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C49 | 2 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C49 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C49 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C49 | 3 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C50 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C50 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C50 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C50 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C50 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C50 | 2 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C50 | 2 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C50 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C50 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C50 | 3 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C51 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C51 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C51 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C51 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C51 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C51 | 2 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C51 | 2 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C51 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C51 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C51 | 3 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C52 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C52 | 0 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C52 | 0 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C52 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C52 | 1 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C52 | 1 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C53 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C53 | 0 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C53 | 0 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C53 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C53 | 1 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C53 | 1 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C53 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C53 | 2 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C53 | 2 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C53 | 2 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C53 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C53 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C53 | 3 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C53 | 3 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C54 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C54 | 0 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C54 | 0 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C54 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C54 | 1 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C54 | 1 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C54 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C54 | 2 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C54 | 2 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C54 | 2 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C54 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C54 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C54 | 3 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C54 | 3 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C55 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C55 | 0 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C55 | 0 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C55 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C55 | 1 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C55 | 1 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C55 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C55 | 2 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C55 | 2 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C55 | 2 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C55 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C55 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C55 | 3 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C55 | 3 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C56 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C56 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C56 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C56 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C56 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C56 | 2 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C56 | 2 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C56 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C56 | 3 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C56 | 3 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 0 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 0 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 1 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 1 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 1 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 2 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 2 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 2 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 2 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 3 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 3 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 3 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 3 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 3 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 4 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 4 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 4 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 5 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 5 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 6 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 6 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 6 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 6 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 6 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 7 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 7 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 7 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 7 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 8 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 8 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 8 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 8 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 9 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 9 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 9 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 9 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 9 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 10 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 10 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 10 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 11 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 11 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 11 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 11 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 12 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 12 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 12 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 12 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 12 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 13 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 13 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 13 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 13 | yes | F2 | - | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C57 | 14 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 14 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 14 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C57 | 14 | yes | F2 | - | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C57 | 15 | yes | F2 | - | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C57 | 15 | yes | F2 | - | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C57 | 15 | yes | F2 | - | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C58 | 0 | yes | F2 | O96 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C58 | 0 | yes | F2 | O96 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C58 | 1 | yes | F2 | O96 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C58 | 1 | yes | F2 | O96 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C59 | 0 | yes | F2 | O97 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C59 | 0 | yes | F2 | O97 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C59 | 0 | yes | F2 | O97 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C59 | 1 | yes | F2 | O97 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C59 | 1 | yes | F2 | O97 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C59 | 1 | yes | F2 | O97 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C60 | 0 | yes | F2 | O129 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C60 | 0 | yes | F2 | O129 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C60 | 1 | yes | F2 | O129 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C60 | 1 | yes | F2 | O129 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C60 | 2 | yes | F2 | O129 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C60 | 2 | yes | F2 | O129 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C60 | 2 | yes | F2 | O129 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C60 | 3 | yes | F2 | O129 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C60 | 3 | yes | F2 | O129 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C60 | 3 | yes | F2 | O129 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C61 | 0 | yes | F2 | O118 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C61 | 0 | yes | F2 | O118 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C61 | 1 | yes | F2 | O118 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C61 | 1 | yes | F2 | O118 | B4 | e6 | `==` | O102 (32) | O116 (32) | O78 | may |
| C62 | 0 | yes | F2 | O118 | B1 | e3 | `== 0` | O118 (8) | - | - | may |
| C62 | 0 | yes | F2 | O118 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C62 | 0 | yes | F2 | O118 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |
| C62 | 1 | yes | F2 | O118 | B1 | e2 | `!= 0` | O118 (8) | - | - | may |
| C62 | 1 | yes | F2 | O118 | B4 | e7 | `!=` | O102 (32) | O116 (32) | O78 | may |
| C62 | 1 | yes | F2 | O118 | B5 | e8 | `==` | O102 (32) | O120 (32) | O80 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O28["F0 / V1"]
  O29["F0 / V2"]
  O30["F0 / V3"]
  O31["F0 / V4"]
  O32["F0 / V5"]
  O33["F0 / V6"]
  O34["F0 / V7"]
  O35["F0 / V8"]
  O36["F0 / V9"]
  O37["F0 / V10"]
  O38["F0 / V11"]
  O39["F0 / V12"]
  O40["F0 / V13"]
  O41["F0 / V14"]
  O42["F0 / V15"]
  O43["F0 / V16"]
  O44["F0 / V17"]
  O45["F0 / V18"]
  O46["F0 / V19"]
  O47["F0 / V20"]
  O48["F0 / V21"]
  O52["F0 / V25"]
  O53["F0 / V26"]
  O57["F0 / V30"]
  O58["F0 / V31"]
  O59["F0 / V32"]
  O61["F0 / V34"]
  O62["F0 / V35"]
  O63["F0 / V36"]
  O66["F1 / V1"]
  O67["F1 / V2"]
  O96["F2 / V1"]
  O97["F2 / V2"]
  O98["F2 / V3"]
  O99["F2 / V4"]
  O100["F2 / V5"]
  O101["F2 / V6"]
  O102["F2 / V7"]
  O103["F2 / V8"]
  O104["F2 / V9"]
  O105["F2 / V10"]
  O106["F2 / V11"]
  O107["F2 / V12"]
  O108["F2 / V13"]
  O109["F2 / V14"]
  O110["F2 / V15"]
  O111["F2 / V16"]
  O112["F2 / V17"]
  O113["F2 / V18"]
  O114["F2 / V19"]
  O115["F2 / V20"]
  O116["F2 / V21"]
  O120["F2 / V25"]
  O121["F2 / V26"]
  O126["F2 / V31"]
  O128["F2 / V33"]
  O129["F2 / V34"]
  O130["F2 / V35"]
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O31
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O32
  O53 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O9| O33
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O38
  O29 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c4 / boundary O23| O41
  O62 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c5 / boundary O26| O43
  O98 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O70| O99
  O98 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O74| O100
  O121 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c8 / boundary O77| O101
  O96 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O86| O106
  O97 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c10 / boundary O91| O109
  O129 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c11 / boundary O94| O111
  O45 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O30
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O31
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O31
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O32
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O32
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O33
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O33
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O34
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O34
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O35
  O48 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O35
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O36
  O52 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O36
  O53 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O15| O37
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O38
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O38
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O39
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O39
  O53 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O40
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O41
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O41
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O42
  O41 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O42
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O43
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O43
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O44
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O44
  O30 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c12 / boundary O53| O53
  O30 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c13 / boundary O53| O53
  O58 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c14 / boundary O57| O57
  O58 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c15 / boundary O57| O57
  O28 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c16 / boundary O62| O62
  O29 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c17 / boundary O62| O62
  O67 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O64| O66
  O113 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O68| O98
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O99
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O99
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O100
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O100
  O121 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O101
  O114 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O101
  O115 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O102
  O101 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O102
  O102 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O103
  O116 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O103
  O102 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O80| O104
  O120 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O80| O104
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O83| O105
  O96 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O85| O106
  O126 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O85| O106
  O115 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O86| O107
  O106 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O86| O107
  O121 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O88| O108
  O97 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O90| O109
  O128 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O90| O109
  O115 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O91| O110
  O109 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O91| O110
  O129 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O93| O111
  O130 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O93| O111
  O115 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O94| O112
  O111 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O94| O112
  O98 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c18 / boundary O121| O121
  O98 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c19 / boundary O121| O121
  O96 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c20 / boundary O129| O129
  O97 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c21 / boundary O129| O129
  O98 -.->|call return / call return transfer / 0..64 to 0..64 / c22 / boundary O84| O96
  O98 -.->|exact bits / call return transfer / 0..64 to 0..64 / c22 / boundary O84| O96
  O98 -.->|call return / call return transfer / 0..64 to 0..64 / c23 / boundary O84| O96
  O98 -.->|exact bits / call return transfer / 0..64 to 0..64 / c23 / boundary O84| O96
  O98 -.->|call return / call return transfer / 0..64 to 0..64 / c24 / boundary O89| O97
  O98 -.->|exact bits / call return transfer / 0..64 to 0..64 / c24 / boundary O89| O97
  O98 -.->|call return / call return transfer / 0..64 to 0..64 / c25 / boundary O89| O97
  O98 -.->|exact bits / call return transfer / 0..64 to 0..64 / c25 / boundary O89| O97
  O45 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O30
  O53 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O15| O37
  O53 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O20| O40
  O113 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O68| O98
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O83| O105
  O121 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O88| O108
  O98 -.->|same object / call return transfer / 0..64 to 0..64 / c22 / boundary O84| O96
  O98 -.->|same object / call return transfer / 0..64 to 0..64 / c23 / boundary O84| O96
  O98 -.->|same object / call return transfer / 0..64 to 0..64 / c24 / boundary O89| O97
  O98 -.->|same object / call return transfer / 0..64 to 0..64 / c25 / boundary O89| O97
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O31
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O32
  O53 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O9| O33
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O18| O38
  O29 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c4 / boundary O23| O41
  O62 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c5 / boundary O26| O43
  O98 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O70| O99
  O98 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O74| O100
  O121 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c8 / boundary O77| O101
  O96 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c9 / boundary O86| O106
  O97 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c10 / boundary O91| O109
  O129 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c11 / boundary O94| O111
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O31
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O1| O31
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c28 / boundary O5| O32
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c29 / boundary O5| O32
  O53 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c31 / boundary O8| O33
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c33 / boundary O17| O38
  O29 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c35 / boundary O22| O41
  O62 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c37 / boundary O25| O43
  O98 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O69| O99
  O98 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O69| O99
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c22 / boundary O69| O99
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c23 / boundary O69| O99
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c24 / boundary O69| O99
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c25 / boundary O69| O99
  O98 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c40 / boundary O73| O100
  O98 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c41 / boundary O73| O100
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c42 / boundary O73| O100
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c43 / boundary O73| O100
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c44 / boundary O73| O100
  O98 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c45 / boundary O73| O100
  O121 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c47 / boundary O76| O101
  O96 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c49 / boundary O85| O106
  O96 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c50 / boundary O85| O106
  O96 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c51 / boundary O85| O106
  O97 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c53 / boundary O90| O109
  O97 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c54 / boundary O90| O109
  O97 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c55 / boundary O90| O109
  O129 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c57 / boundary O93| O111
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O31
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O1| O31
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c28 / boundary O5| O32
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c29 / boundary O5| O32
  O53 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c31 / boundary O8| O33
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c33 / boundary O17| O38
  O29 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c35 / boundary O22| O41
  O62 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c37 / boundary O25| O43
  O98 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O69| O99
  O98 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O69| O99
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c22 / boundary O69| O99
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c23 / boundary O69| O99
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c24 / boundary O69| O99
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c25 / boundary O69| O99
  O98 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c40 / boundary O73| O100
  O98 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c41 / boundary O73| O100
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c42 / boundary O73| O100
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c43 / boundary O73| O100
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c44 / boundary O73| O100
  O98 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c45 / boundary O73| O100
  O121 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c47 / boundary O76| O101
  O96 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c49 / boundary O85| O106
  O96 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c50 / boundary O85| O106
  O96 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c51 / boundary O85| O106
  O97 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c53 / boundary O90| O109
  O97 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c54 / boundary O90| O109
  O97 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c55 / boundary O90| O109
  O129 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c57 / boundary O93| O111
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O32 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 6 |
| address expression / delta +4 bytes | address calculation | O53 | unspecified | O33 | unspecified | 2 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 9 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O38 | unspecified | 3 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 18 |
| address expression / delta +40 bytes | address calculation | O29 | unspecified | O41 | unspecified | 4 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 23 |
| address expression / delta +48 bytes | address calculation | O62 | unspecified | O43 | unspecified | 5 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 26 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 6 | `true` | must | 70 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 7 | `(true && register:144:1 != 0)` | must | 74 |
| address expression / delta +4 bytes | address calculation | O121 | unspecified | O101 | unspecified | 8 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 77 |
| address expression / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 9 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 86 |
| address expression / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 10 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 91 |
| address expression / delta +48 bytes | address calculation | O129 | unspecified | O111 | unspecified | 11 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 94 |
| exact bits | exact identity | O45 | [0,64) | O30 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O30 | unspecified | O31 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O46 | unspecified | O31 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O30 | unspecified | O32 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O46 | unspecified | O32 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O53 | unspecified | O33 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O46 | unspecified | O33 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O47 | unspecified | O34 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O33 | unspecified | O34 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O34 | unspecified | O35 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O48 | unspecified | O35 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O34 | unspecified | O36 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O52 | unspecified | O36 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O53 | [0,64) | O37 | [0,64) | - | `true` | must | 15 |
| computed dependency | address calculation | O28 | unspecified | O38 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O59 | unspecified | O38 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O47 | unspecified | O39 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O38 | unspecified | O39 | unspecified | - | `true` | may | 18 |
| exact bits | exact identity | O53 | [0,64) | O40 | [0,64) | - | `true` | must | 20 |
| computed dependency | address calculation | O29 | unspecified | O41 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O61 | unspecified | O41 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O47 | unspecified | O42 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O41 | unspecified | O42 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O62 | unspecified | O43 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O63 | unspecified | O43 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O47 | unspecified | O44 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O43 | unspecified | O44 | unspecified | - | `true` | may | 26 |
| PHI alternative | PHI alternative | O30 | unspecified | O53 | unspecified | 12 | `true` | may | 53 |
| PHI alternative | PHI alternative | O30 | unspecified | O53 | unspecified | 13 | `true` | may | 53 |
| PHI alternative | PHI alternative | O58 | unspecified | O57 | unspecified | 14 | `true` | may | 57 |
| PHI alternative | PHI alternative | O58 | unspecified | O57 | unspecified | 15 | `true` | may | 57 |
| PHI alternative | PHI alternative | O28 | unspecified | O62 | unspecified | 16 | `true` | may | 62 |
| PHI alternative | PHI alternative | O29 | unspecified | O62 | unspecified | 17 | `true` | may | 62 |
| exact bits | exact identity | O67 | [0,64) | O66 | [0,64) | - | `true` | must | 64 |
| exact bits | exact identity | O113 | [0,64) | O98 | [0,64) | - | `true` | must | 68 |
| computed dependency | address calculation | O98 | unspecified | O99 | unspecified | - | `true` | may | 69 |
| computed dependency | address calculation | O114 | unspecified | O99 | unspecified | - | `true` | may | 69 |
| computed dependency | address calculation | O98 | unspecified | O100 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O114 | unspecified | O100 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O121 | unspecified | O101 | unspecified | - | `true` | may | 76 |
| computed dependency | address calculation | O114 | unspecified | O101 | unspecified | - | `true` | may | 76 |
| computed dependency | memory load | O115 | unspecified | O102 | unspecified | - | `true` | may | 77 |
| computed dependency | memory load | O101 | unspecified | O102 | unspecified | - | `true` | may | 77 |
| computed dependency | computed | O102 | unspecified | O103 | unspecified | - | `true` | may | 78 |
| computed dependency | computed | O116 | unspecified | O103 | unspecified | - | `true` | may | 78 |
| computed dependency | computed | O102 | unspecified | O104 | unspecified | - | `true` | may | 80 |
| computed dependency | computed | O120 | unspecified | O104 | unspecified | - | `true` | may | 80 |
| exact bits | exact identity | O121 | [0,64) | O105 | [0,64) | - | `true` | must | 83 |
| computed dependency | address calculation | O96 | unspecified | O106 | unspecified | - | `true` | may | 85 |
| computed dependency | address calculation | O126 | unspecified | O106 | unspecified | - | `true` | may | 85 |
| computed dependency | memory load | O115 | unspecified | O107 | unspecified | - | `true` | may | 86 |
| computed dependency | memory load | O106 | unspecified | O107 | unspecified | - | `true` | may | 86 |
| exact bits | exact identity | O121 | [0,64) | O108 | [0,64) | - | `true` | must | 88 |
| computed dependency | address calculation | O97 | unspecified | O109 | unspecified | - | `true` | may | 90 |
| computed dependency | address calculation | O128 | unspecified | O109 | unspecified | - | `true` | may | 90 |
| computed dependency | memory load | O115 | unspecified | O110 | unspecified | - | `true` | may | 91 |
| computed dependency | memory load | O109 | unspecified | O110 | unspecified | - | `true` | may | 91 |
| computed dependency | address calculation | O129 | unspecified | O111 | unspecified | - | `true` | may | 93 |
| computed dependency | address calculation | O130 | unspecified | O111 | unspecified | - | `true` | may | 93 |
| computed dependency | memory load | O115 | unspecified | O112 | unspecified | - | `true` | may | 94 |
| computed dependency | memory load | O111 | unspecified | O112 | unspecified | - | `true` | may | 94 |
| PHI alternative | PHI alternative | O98 | unspecified | O121 | unspecified | 18 | `true` | may | 121 |
| PHI alternative | PHI alternative | O98 | unspecified | O121 | unspecified | 19 | `true` | may | 121 |
| PHI alternative | PHI alternative | O96 | unspecified | O129 | unspecified | 20 | `true` | may | 129 |
| PHI alternative | PHI alternative | O97 | unspecified | O129 | unspecified | 21 | `true` | may | 129 |
| call return | call return transfer | O98 | [0,64) | O96 | [0,64) | 22 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0)` | may | 84 |
| exact bits | call return transfer | O98 | [0,64) | O96 | [0,64) | 22 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0)` | may | 84 |
| call return | call return transfer | O98 | [0,64) | O96 | [0,64) | 23 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0)` | may | 84 |
| exact bits | call return transfer | O98 | [0,64) | O96 | [0,64) | 23 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0)` | may | 84 |
| call return | call return transfer | O98 | [0,64) | O97 | [0,64) | 24 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0)` | may | 89 |
| exact bits | call return transfer | O98 | [0,64) | O97 | [0,64) | 24 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0)` | may | 89 |
| call return | call return transfer | O98 | [0,64) | O97 | [0,64) | 25 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0)` | may | 89 |
| exact bits | call return transfer | O98 | [0,64) | O97 | [0,64) | 25 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0)` | may | 89 |
| same object | exact identity | O45 | [0,64) | O30 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O53 | [0,64) | O37 | [0,64) | - | `true` | must | 15 |
| same object | exact identity | O53 | [0,64) | O40 | [0,64) | - | `true` | must | 20 |
| same object | exact identity | O113 | [0,64) | O98 | [0,64) | - | `true` | must | 68 |
| same object | exact identity | O121 | [0,64) | O105 | [0,64) | - | `true` | must | 83 |
| same object | exact identity | O121 | [0,64) | O108 | [0,64) | - | `true` | must | 88 |
| same object | call return transfer | O98 | [0,64) | O96 | [0,64) | 22 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0)` | may | 84 |
| same object | call return transfer | O98 | [0,64) | O96 | [0,64) | 23 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0)` | may | 84 |
| same object | call return transfer | O98 | [0,64) | O97 | [0,64) | 24 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0)` | may | 89 |
| same object | call return transfer | O98 | [0,64) | O97 | [0,64) | 25 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0)` | may | 89 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O32 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 6 |
| subobject / delta +4 bytes | address calculation | O53 | unspecified | O33 | unspecified | 2 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 9 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O38 | unspecified | 3 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 18 |
| subobject / delta +40 bytes | address calculation | O29 | unspecified | O41 | unspecified | 4 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 23 |
| subobject / delta +48 bytes | address calculation | O62 | unspecified | O43 | unspecified | 5 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 26 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 6 | `true` | must | 70 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 7 | `(true && register:144:1 != 0)` | must | 74 |
| subobject / delta +4 bytes | address calculation | O121 | unspecified | O101 | unspecified | 8 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 77 |
| subobject / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 9 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 86 |
| subobject / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 10 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 91 |
| subobject / delta +48 bytes | address calculation | O129 | unspecified | O111 | unspecified | 11 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 94 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 1 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O32 | unspecified | 28 | `(true && register:144:1 != 0)` | must | 5 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O32 | unspecified | 29 | `(true && register:144:1 != 0)` | must | 5 |
| address expression / delta +4 bytes | address calculation | O53 | unspecified | O33 | unspecified | 31 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 8 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O38 | unspecified | 33 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 17 |
| address expression / delta +40 bytes | address calculation | O29 | unspecified | O41 | unspecified | 35 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 22 |
| address expression / delta +48 bytes | address calculation | O62 | unspecified | O43 | unspecified | 37 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 25 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 6 | `true` | must | 69 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 7 | `(true && register:144:1 != 0)` | must | 69 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 22 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | may | 69 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 23 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | may | 69 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 24 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | may | 69 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 25 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | may | 69 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 40 | `(true && register:144:1 != 0)` | must | 73 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 41 | `(true && register:144:1 != 0)` | must | 73 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 42 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 73 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 43 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 73 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 44 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 73 |
| address expression / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 45 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 73 |
| address expression / delta +4 bytes | address calculation | O121 | unspecified | O101 | unspecified | 47 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 76 |
| address expression / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 49 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 85 |
| address expression / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 50 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 85 |
| address expression / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 51 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 85 |
| address expression / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 53 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 90 |
| address expression / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 54 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 90 |
| address expression / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 55 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 90 |
| address expression / delta +48 bytes | address calculation | O129 | unspecified | O111 | unspecified | 57 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 93 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 1 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O32 | unspecified | 28 | `(true && register:144:1 != 0)` | must | 5 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O32 | unspecified | 29 | `(true && register:144:1 != 0)` | must | 5 |
| subobject / delta +4 bytes | address calculation | O53 | unspecified | O33 | unspecified | 31 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 8 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O38 | unspecified | 33 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 17 |
| subobject / delta +40 bytes | address calculation | O29 | unspecified | O41 | unspecified | 35 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 22 |
| subobject / delta +48 bytes | address calculation | O62 | unspecified | O43 | unspecified | 37 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 25 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 6 | `true` | must | 69 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 7 | `(true && register:144:1 != 0)` | must | 69 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 22 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | may | 69 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 23 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | may | 69 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 24 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | may | 69 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O99 | unspecified | 25 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | may | 69 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 40 | `(true && register:144:1 != 0)` | must | 73 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 41 | `(true && register:144:1 != 0)` | must | 73 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 42 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 73 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 43 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 73 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 44 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 73 |
| subobject / delta +4 bytes | address calculation | O98 | unspecified | O100 | unspecified | 45 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 73 |
| subobject / delta +4 bytes | address calculation | O121 | unspecified | O101 | unspecified | 47 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 76 |
| subobject / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 49 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 85 |
| subobject / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 50 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 85 |
| subobject / delta +32 bytes | address calculation | O96 | unspecified | O106 | unspecified | 51 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 85 |
| subobject / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 53 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 90 |
| subobject / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 54 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 90 |
| subobject / delta +40 bytes | address calculation | O97 | unspecified | O109 | unspecified | 55 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 90 |
| subobject / delta +48 bytes | address calculation | O129 | unspecified | O111 | unspecified | 57 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 93 |

## Independent machine oracle

### MUST

- Both raw constructor STORE operations and both payload accesses remain available.
- The CALLIND retains an explicit unresolved target remainder.

### MAY

- The historical branch and path-specific field observations remain machine evidence.

### MUST NOT

- A direct no-write target's result is applied to the independent CALLIND caller.
- The known values {1,2} are reported as a complete must-current tag set after the unknown call.
- The unresolved CALLIND is treated as a no-clobber operation.

## Unresolved frontiers

- **lifetime_history_join_is_ambiguous** at `conditional_constructor_unknown_caller/O27` / G4 / context C5: The CFG merge combines paths with different possible lifetime-boundary histories. This field view keeps their observations queryable, but object-instance continuity is unknown.
- **static_dispatch_symbolic_input** at `conditional_constructor_unknown_caller/O17`: Static CALLIND evaluation found no concrete target and could not resolve every target-expression dependency.
- **static_dispatch_symbolic_input** at `conditional_constructor_unknown_caller/O22`: Static CALLIND evaluation found no concrete target and could not resolve every target-expression dependency.
- **call_target_unresolved** at `conditional_constructor_unknown_caller/O17`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `conditional_constructor_unknown_caller/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **call_target_unresolved** at `conditional_constructor_unknown_caller/O22`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `conditional_constructor_unknown_caller/V2`: Callee return binding includes an unresolved target, clobber, or execution path.
- **unknown_call_or_memory_history** at `conditional_constructor_unknown_caller/V1` / G2: Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_call_or_memory_history** at `conditional_constructor_unknown_caller/V2` / G3: Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_call_or_memory_history** at `conditional_constructor_unknown_caller/V35` / G4: Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_memory_endianness** at `conditional_constructor_unknown_caller/O10` / G1 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `conditional_constructor_unknown_caller/O19` / G2 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `conditional_constructor_unknown_caller/O24` / G3 / context C4: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `conditional_constructor_unknown_caller/O27` / G4 / context C5: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_memory_endianness** at `conditional_constructor_direct_caller/O10` / G6 / context C8: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
