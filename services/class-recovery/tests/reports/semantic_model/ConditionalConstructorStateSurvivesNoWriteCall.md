# ConditionalConstructorStateSurvivesNoWriteCall

The graph initializes kind to one, conditionally overwrites it with two across a CFG join, and reaches a direct call whose installed body has no memory write. The post-call memory query must preserve both current tag values and the corresponding payload observations.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-6-no-write-call-state-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 30 / 37 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 6 / 3 |
| Current memory-state facts | 3 |
| Call input / return queries | 0 / 2 |
| Relations / fields / type uses / frontiers | 99 / 6 / 144 / 1 |
| Source instructions / exact encodings / observed bytes | 12 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `conditional_constructor_no_write_target` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `conditional_constructor_direct_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O2 (F0/V1), O3 (F0/V2) |
| 1 | O34 (F1/V3), O49 (F1/V18) |
| 2 | O41 (F1/V10), O44 (F1/V13), O57 (F1/V26) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O2, O3 | `copy.same-width.bits.v1` |
| 1 | O34, O49 | `copy.same-width.bits.v1` |
| 2 | O41, O44, O57 | `copy.same-width.bits.v1` |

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

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x4/4B / W | F0, F1 |
| S1 | G1 | 1 | yes | +0x4/4B / R / integer | F2 |
| S2 | G2 | 1 | yes | +0x20/8B / R | F3 |
| S3 | G3 | 1 | yes | +0x28/8B / R | F4 |
| S4 | G4 | 1 | yes | +0x30/8B / R | F5 |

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
| G2 | +0x4 / 4 bytes | `O22 (conditional_constructor_direct_caller / op19)` | complete alternatives | `O10 (conditional_constructor_direct_caller / op7)` = `O56 (conditional_constructor_direct_caller / V25)` / contexts C1 (`0x2`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O6 (conditional_constructor_direct_caller / op3)` = `O52 (conditional_constructor_direct_caller / V21)` / contexts C0 (`0x1`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))` | C34 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | yes |
| G3 | +0x4 / 4 bytes | `O27 (conditional_constructor_direct_caller / op24)` | complete alternatives | `O10 (conditional_constructor_direct_caller / op7)` = `O56 (conditional_constructor_direct_caller / V25)` / contexts C1 (`0x2`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O6 (conditional_constructor_direct_caller / op3)` = `O52 (conditional_constructor_direct_caller / V21)` / contexts C0 (`0x1`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))` | C35 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | yes |
| G4 | +0x4 / 4 bytes | `O30 (conditional_constructor_direct_caller / op27)` | complete alternatives | `O10 (conditional_constructor_direct_caller / op7)` = `O56 (conditional_constructor_direct_caller / V25)` / contexts C1 (`0x2`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O6 (conditional_constructor_direct_caller / op3)` = `O52 (conditional_constructor_direct_caller / V21)` / contexts C0 (`0x1`) / may / guard `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:2:4 && value:v7[register:16:4] != const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O10 (conditional_constructor_direct_caller / op7)` = `O56 (conditional_constructor_direct_caller / V25)` / contexts C1 (`0x2`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))`<br>`O6 (conditional_constructor_direct_caller / op3)` = `O52 (conditional_constructor_direct_caller / V21)` / contexts C0 (`0x1`) / may / guard `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4) && (target(conditional_constructor_no_write_target@ram:10619648) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0 && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))))` | C36 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O22 (conditional_constructor_direct_caller / op19)` | `O10 (conditional_constructor_direct_caller / op7)` | `O20 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C37 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O22 (conditional_constructor_direct_caller / op19)` | `O6 (conditional_constructor_direct_caller / op3)` | `O20 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C37 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O27 (conditional_constructor_direct_caller / op24)` | `O10 (conditional_constructor_direct_caller / op7)` | `O25 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C38 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O27 (conditional_constructor_direct_caller / op24)` | `O6 (conditional_constructor_direct_caller / op3)` | `O25 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C38 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O30 (conditional_constructor_direct_caller / op27)` | `O10 (conditional_constructor_direct_caller / op7)` | `O25 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C38 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O30 (conditional_constructor_direct_caller / op27)` | `O6 (conditional_constructor_direct_caller / op3)` | `O25 (conditional_constructor_direct_caller / op22)` | `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | C38 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O30 (conditional_constructor_direct_caller / op27)` | `O10 (conditional_constructor_direct_caller / op7)` | `O20 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C37 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |
| `O30 (conditional_constructor_direct_caller / op27)` | `O6 (conditional_constructor_direct_caller / op3)` | `O20 (conditional_constructor_direct_caller / op17)` | `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | C37 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (conditional_constructor_direct_caller / op3)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (conditional_constructor_direct_caller / op3)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (conditional_constructor_direct_caller / op3)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (conditional_constructor_direct_caller / op3)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O10 (conditional_constructor_direct_caller / op7)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:144:1 != 0)` | `O10 (conditional_constructor_direct_caller / op7)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O10 (conditional_constructor_direct_caller / op7)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:144:1 != 0)` | `O10 (conditional_constructor_direct_caller / op7)` |
| `O57 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O13 (conditional_constructor_direct_caller / op10)` |
| `O57 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O13 (conditional_constructor_direct_caller / op10)` |
| `O37 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O13 (conditional_constructor_direct_caller / op10)` |
| `O37 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O13 (conditional_constructor_direct_caller / op10)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O22 (conditional_constructor_direct_caller / op19)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O22 (conditional_constructor_direct_caller / op19)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O22 (conditional_constructor_direct_caller / op19)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O22 (conditional_constructor_direct_caller / op19)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O27 (conditional_constructor_direct_caller / op24)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O27 (conditional_constructor_direct_caller / op24)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O27 (conditional_constructor_direct_caller / op24)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O27 (conditional_constructor_direct_caller / op24)` |
| `O65 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O30 (conditional_constructor_direct_caller / op27)` |
| `O65 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O30 (conditional_constructor_direct_caller / op27)` |
| `O47 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O30 (conditional_constructor_direct_caller / op27)` |
| `O47 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O30 (conditional_constructor_direct_caller / op27)` |
| `O54 (conditional_constructor_direct_caller / V23)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O7 (conditional_constructor_direct_caller / op4)` |
| `O39 (conditional_constructor_direct_caller / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O14 (conditional_constructor_direct_caller / op11)` |
| `O38 (conditional_constructor_direct_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O14 (conditional_constructor_direct_caller / op11)` |
| `O39 (conditional_constructor_direct_caller / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O15 (conditional_constructor_direct_caller / op12)` |
| `O40 (conditional_constructor_direct_caller / V9)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O16 (conditional_constructor_direct_caller / op13)` |
| `O38 (conditional_constructor_direct_caller / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O16 (conditional_constructor_direct_caller / op13)` |
| `O40 (conditional_constructor_direct_caller / V9)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O17 (conditional_constructor_direct_caller / op14)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O6 (conditional_constructor_direct_caller / op3)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:144:1 != 0)` | `O10 (conditional_constructor_direct_caller / op7)` |
| `O37 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O13 (conditional_constructor_direct_caller / op10)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O22 (conditional_constructor_direct_caller / op19)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O27 (conditional_constructor_direct_caller / op24)` |
| `O47 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O30 (conditional_constructor_direct_caller / op27)` |
| `O61 (conditional_constructor_direct_caller / V30)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O20 (conditional_constructor_direct_caller / op17)` |
| `O61 (conditional_constructor_direct_caller / V30)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25 (conditional_constructor_direct_caller / op22)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (conditional_constructor_direct_caller / op3)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:144:1 != 0)` | `O10 (conditional_constructor_direct_caller / op7)` |
| `O41 (conditional_constructor_direct_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O19 (conditional_constructor_direct_caller / op16)` |
| `O44 (conditional_constructor_direct_caller / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O24 (conditional_constructor_direct_caller / op21)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O20 (conditional_constructor_direct_caller / op17)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O20 (conditional_constructor_direct_caller / op17)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O25 (conditional_constructor_direct_caller / op22)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O25 (conditional_constructor_direct_caller / op22)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O6 (conditional_constructor_direct_caller / op3)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:144:1 != 0)` | `O10 (conditional_constructor_direct_caller / op7)` |
| `O57 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O13 (conditional_constructor_direct_caller / op10)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O22 (conditional_constructor_direct_caller / op19)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O27 (conditional_constructor_direct_caller / op24)` |
| `O65 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O30 (conditional_constructor_direct_caller / op27)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O20 (conditional_constructor_direct_caller / op17)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O20 (conditional_constructor_direct_caller / op17)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O25 (conditional_constructor_direct_caller / op22)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O25 (conditional_constructor_direct_caller / op22)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:144:1 != 0)` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O20 (conditional_constructor_direct_caller / op17)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O20 (conditional_constructor_direct_caller / op17)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O25 (conditional_constructor_direct_caller / op22)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O25 (conditional_constructor_direct_caller / op22)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O22 (conditional_constructor_direct_caller / op19)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O27 (conditional_constructor_direct_caller / op24)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `(true && register:144:1 != 0)` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `(true && register:144:1 != 0)` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C18 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C19 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C20 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C21 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O37 (conditional_constructor_direct_caller / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C23 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O12 (conditional_constructor_direct_caller / op9)` |
| `O57 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | none | must | C23 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O12 (conditional_constructor_direct_caller / op9)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C25 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C26 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C27 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C25 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C26 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C27 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C29 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C30 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C31 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C29 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C30 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C31 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O47 (conditional_constructor_direct_caller / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C33 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O29 (conditional_constructor_direct_caller / op26)` |
| `O65 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | none | must | C33 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O29 (conditional_constructor_direct_caller / op26)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C16 / `(true && register:144:1 != 0)` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C17 / `(true && register:144:1 != 0)` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C18 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C19 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C20 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O34 (conditional_constructor_direct_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C21 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O57 (conditional_constructor_direct_caller / V26)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C23 / `((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0))` | `O12 (conditional_constructor_direct_caller / op9)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C25 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C26 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O32 (conditional_constructor_direct_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C27 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C29 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C30 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O33 (conditional_constructor_direct_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C31 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O65 (conditional_constructor_direct_caller / V34)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C33 / `(((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) &#124;&#124; (((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | `O29 (conditional_constructor_direct_caller / op26)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:144:1 != 0)` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O35 (conditional_constructor_direct_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O5 (conditional_constructor_direct_caller / op2)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `(true && register:144:1 != 0)` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `(true && register:144:1 != 0)` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C18 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C19 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C20 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O36 (conditional_constructor_direct_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C21 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O9 (conditional_constructor_direct_caller / op6)` |
| `O42 (conditional_constructor_direct_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | may | C25 / `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | `O21 (conditional_constructor_direct_caller / op18)` |
| `O45 (conditional_constructor_direct_caller / V14)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | `O26 (conditional_constructor_direct_caller / op23)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `(true && register:144:1 != 0)` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `(true && register:144:1 != 0)` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C18 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C19 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C20 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | none | may | C21 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C10 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C11 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C12 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C13 / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C16 / `(true && register:144:1 != 0)` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C17 / `(true && register:144:1 != 0)` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C18 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C19 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C20 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |
| `O49 (conditional_constructor_direct_caller / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C21 / `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | `O4 (conditional_constructor_direct_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #3 / local observation / conditional_constructor_direct_caller / G2 +0x20 / 8 bytes / operation conditional_constructor_direct_caller O19 / constant address / original guard C34 `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O1 | C10 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` |
| field #3 / local observation / conditional_constructor_direct_caller / G2 +0x20 / 8 bytes / operation conditional_constructor_direct_caller O19 / constant address / original guard C34 `(((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O1 | C11 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` |
| field #4 / local observation / conditional_constructor_direct_caller / G3 +0x28 / 8 bytes / operation conditional_constructor_direct_caller O24 / constant address / original guard C35 `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O2 | C12 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` |
| field #4 / local observation / conditional_constructor_direct_caller / G3 +0x28 / 8 bytes / operation conditional_constructor_direct_caller O24 / constant address / original guard C35 `((((true && register:144:1 != 0) &#124;&#124; (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | — | conditional_constructor_direct_caller O3 -> conditional_constructor_direct_caller O2 | C13 / conditional_constructor_direct_caller / `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C2 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C2 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C3 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C3 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C3 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C3 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C4 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C4 | 0 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C4 | 0 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C4 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C4 | 1 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C4 | 1 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C5 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C5 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C5 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C5 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C5 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C5 | 2 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C5 | 2 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C5 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C5 | 3 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C5 | 3 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C10 | 0 | yes | F1 | O54 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C10 | 0 | yes | F1 | O54 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C10 | 1 | yes | F1 | O54 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C10 | 1 | yes | F1 | O54 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C11 | 0 | yes | F1 | O54 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C11 | 0 | yes | F1 | O54 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C11 | 1 | yes | F1 | O54 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C11 | 1 | yes | F1 | O54 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C12 | 0 | yes | F1 | O54 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C12 | 0 | yes | F1 | O54 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C12 | 0 | yes | F1 | O54 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C12 | 1 | yes | F1 | O54 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C12 | 1 | yes | F1 | O54 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C12 | 1 | yes | F1 | O54 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C13 | 0 | yes | F1 | O54 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C13 | 0 | yes | F1 | O54 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C13 | 0 | yes | F1 | O54 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C13 | 1 | yes | F1 | O54 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C13 | 1 | yes | F1 | O54 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C13 | 1 | yes | F1 | O54 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C15 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C16 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C17 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C18 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C18 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C18 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C18 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C18 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C19 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C19 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C19 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C19 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C19 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C20 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C20 | 0 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C20 | 0 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C20 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C20 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C20 | 1 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C20 | 1 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C21 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C21 | 0 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C21 | 0 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C21 | 0 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C21 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C21 | 1 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C21 | 1 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C22 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C22 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C23 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C23 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C23 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C23 | 2 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C23 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C23 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C24 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C24 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C24 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C24 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C25 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C25 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C25 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C25 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C25 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C25 | 2 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C25 | 2 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C25 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C25 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C25 | 3 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C26 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C26 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C26 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C26 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C26 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C26 | 2 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C26 | 2 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C26 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C26 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C26 | 3 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C27 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C27 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C27 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C27 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C27 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C27 | 2 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C27 | 2 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C27 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C27 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C27 | 3 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C28 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C28 | 0 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C28 | 0 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C28 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C28 | 1 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C28 | 1 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C29 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C29 | 0 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C29 | 0 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C29 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C29 | 1 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C29 | 1 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C29 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C29 | 2 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C29 | 2 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C29 | 2 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C29 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C29 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C29 | 3 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C29 | 3 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C30 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C30 | 0 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C30 | 0 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C30 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C30 | 1 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C30 | 1 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C30 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C30 | 2 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C30 | 2 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C30 | 2 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C30 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C30 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C30 | 3 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C30 | 3 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C31 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C31 | 0 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C31 | 0 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C31 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C31 | 1 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C31 | 1 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C31 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C31 | 2 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C31 | 2 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C31 | 2 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C31 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C31 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C31 | 3 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C31 | 3 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C32 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C32 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C32 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C32 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C32 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C32 | 2 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C32 | 2 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C32 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C32 | 3 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C32 | 3 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 0 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 0 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 1 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 1 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 1 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 2 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 2 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 2 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 2 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 3 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 3 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 3 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 3 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 3 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 4 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 4 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 4 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 5 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 5 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 6 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 6 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 6 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 6 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 6 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 7 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 7 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 7 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 7 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 8 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 8 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 8 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 8 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 9 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 9 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 9 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 9 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 9 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 10 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 10 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 10 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 11 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 11 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 11 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 11 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 12 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 12 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 12 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 12 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 12 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 13 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 13 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 13 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 13 | yes | F1 | - | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C33 | 14 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 14 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 14 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C33 | 14 | yes | F1 | - | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C33 | 15 | yes | F1 | - | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C33 | 15 | yes | F1 | - | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C33 | 15 | yes | F1 | - | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C34 | 0 | yes | F1 | O32 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C34 | 0 | yes | F1 | O32 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C34 | 1 | yes | F1 | O32 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C34 | 1 | yes | F1 | O32 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C35 | 0 | yes | F1 | O33 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C35 | 0 | yes | F1 | O33 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C35 | 0 | yes | F1 | O33 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C35 | 1 | yes | F1 | O33 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C35 | 1 | yes | F1 | O33 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C35 | 1 | yes | F1 | O33 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C36 | 0 | yes | F1 | O65 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C36 | 0 | yes | F1 | O65 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C36 | 1 | yes | F1 | O65 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C36 | 1 | yes | F1 | O65 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C36 | 2 | yes | F1 | O65 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C36 | 2 | yes | F1 | O65 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C36 | 2 | yes | F1 | O65 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C36 | 3 | yes | F1 | O65 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C36 | 3 | yes | F1 | O65 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C36 | 3 | yes | F1 | O65 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C37 | 0 | yes | F1 | O54 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C37 | 0 | yes | F1 | O54 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C37 | 1 | yes | F1 | O54 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C37 | 1 | yes | F1 | O54 | B4 | e6 | `==` | O38 (32) | O52 (32) | O14 | may |
| C38 | 0 | yes | F1 | O54 | B1 | e3 | `== 0` | O54 (8) | - | - | may |
| C38 | 0 | yes | F1 | O54 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C38 | 0 | yes | F1 | O54 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |
| C38 | 1 | yes | F1 | O54 | B1 | e2 | `!= 0` | O54 (8) | - | - | may |
| C38 | 1 | yes | F1 | O54 | B4 | e7 | `!=` | O38 (32) | O52 (32) | O14 | may |
| C38 | 1 | yes | F1 | O54 | B5 | e8 | `==` | O38 (32) | O56 (32) | O16 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O2["F0 / V1"]
  O3["F0 / V2"]
  O32["F1 / V1"]
  O33["F1 / V2"]
  O34["F1 / V3"]
  O35["F1 / V4"]
  O36["F1 / V5"]
  O37["F1 / V6"]
  O38["F1 / V7"]
  O39["F1 / V8"]
  O40["F1 / V9"]
  O41["F1 / V10"]
  O42["F1 / V11"]
  O43["F1 / V12"]
  O44["F1 / V13"]
  O45["F1 / V14"]
  O46["F1 / V15"]
  O47["F1 / V16"]
  O48["F1 / V17"]
  O49["F1 / V18"]
  O50["F1 / V19"]
  O51["F1 / V20"]
  O52["F1 / V21"]
  O56["F1 / V25"]
  O57["F1 / V26"]
  O62["F1 / V31"]
  O64["F1 / V33"]
  O65["F1 / V34"]
  O66["F1 / V35"]
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O35
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O36
  O57 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O13| O37
  O32 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O42
  O33 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O45
  O65 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c5 / boundary O30| O47
  O3 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O2
  O49 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O34
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O35
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O35
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O36
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O36
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O37
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O37
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O38
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O38
  O38 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O14| O39
  O52 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O14| O39
  O38 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O16| O40
  O56 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O16| O40
  O57 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O19| O41
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O42
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O42
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O43
  O42 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O43
  O57 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O44
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O45
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O45
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O27| O46
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O27| O46
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O47
  O66 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O47
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O48
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O48
  O34 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c6 / boundary O57| O57
  O34 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c7 / boundary O57| O57
  O32 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c8 / boundary O65| O65
  O33 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c9 / boundary O65| O65
  O34 -.->|call return / call return transfer / 0..64 to 0..64 / c10 / boundary O20| O32
  O34 -.->|exact bits / call return transfer / 0..64 to 0..64 / c10 / boundary O20| O32
  O34 -.->|call return / call return transfer / 0..64 to 0..64 / c11 / boundary O20| O32
  O34 -.->|exact bits / call return transfer / 0..64 to 0..64 / c11 / boundary O20| O32
  O34 -.->|call return / call return transfer / 0..64 to 0..64 / c12 / boundary O25| O33
  O34 -.->|exact bits / call return transfer / 0..64 to 0..64 / c12 / boundary O25| O33
  O34 -.->|call return / call return transfer / 0..64 to 0..64 / c13 / boundary O25| O33
  O34 -.->|exact bits / call return transfer / 0..64 to 0..64 / c13 / boundary O25| O33
  O49 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O4| O34
  O57 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O19| O41
  O57 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O24| O44
  O34 -.->|same object / call return transfer / 0..64 to 0..64 / c10 / boundary O20| O32
  O34 -.->|same object / call return transfer / 0..64 to 0..64 / c11 / boundary O20| O32
  O34 -.->|same object / call return transfer / 0..64 to 0..64 / c12 / boundary O25| O33
  O34 -.->|same object / call return transfer / 0..64 to 0..64 / c13 / boundary O25| O33
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O35
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O36
  O57 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O13| O37
  O32 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O42
  O33 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O45
  O65 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c5 / boundary O30| O47
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O35
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O35
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c10 / boundary O5| O35
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c11 / boundary O5| O35
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c12 / boundary O5| O35
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c13 / boundary O5| O35
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c16 / boundary O9| O36
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c17 / boundary O9| O36
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c18 / boundary O9| O36
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c19 / boundary O9| O36
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c20 / boundary O9| O36
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c21 / boundary O9| O36
  O57 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c23 / boundary O12| O37
  O32 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c25 / boundary O21| O42
  O32 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c26 / boundary O21| O42
  O32 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c27 / boundary O21| O42
  O33 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c29 / boundary O26| O45
  O33 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c30 / boundary O26| O45
  O33 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c31 / boundary O26| O45
  O65 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c33 / boundary O29| O47
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O35
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O35
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c10 / boundary O5| O35
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c11 / boundary O5| O35
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c12 / boundary O5| O35
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c13 / boundary O5| O35
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c16 / boundary O9| O36
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c17 / boundary O9| O36
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c18 / boundary O9| O36
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c19 / boundary O9| O36
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c20 / boundary O9| O36
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c21 / boundary O9| O36
  O57 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c23 / boundary O12| O37
  O32 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c25 / boundary O21| O42
  O32 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c26 / boundary O21| O42
  O32 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c27 / boundary O21| O42
  O33 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c29 / boundary O26| O45
  O33 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c30 / boundary O26| O45
  O33 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c31 / boundary O26| O45
  O65 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c33 / boundary O29| O47
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 10 |
| address expression / delta +4 bytes | address calculation | O57 | unspecified | O37 | unspecified | 2 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 13 |
| address expression / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 3 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 22 |
| address expression / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 4 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 27 |
| address expression / delta +48 bytes | address calculation | O65 | unspecified | O47 | unspecified | 5 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 30 |
| exact bits | exact identity | O3 | [0,64) | O2 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O49 | [0,64) | O34 | [0,64) | - | `true` | must | 4 |
| computed dependency | address calculation | O34 | unspecified | O35 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O50 | unspecified | O35 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O34 | unspecified | O36 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O50 | unspecified | O36 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O57 | unspecified | O37 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O50 | unspecified | O37 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O51 | unspecified | O38 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O37 | unspecified | O38 | unspecified | - | `true` | may | 13 |
| computed dependency | computed | O38 | unspecified | O39 | unspecified | - | `true` | may | 14 |
| computed dependency | computed | O52 | unspecified | O39 | unspecified | - | `true` | may | 14 |
| computed dependency | computed | O38 | unspecified | O40 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O56 | unspecified | O40 | unspecified | - | `true` | may | 16 |
| exact bits | exact identity | O57 | [0,64) | O41 | [0,64) | - | `true` | must | 19 |
| computed dependency | address calculation | O32 | unspecified | O42 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O62 | unspecified | O42 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O51 | unspecified | O43 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O42 | unspecified | O43 | unspecified | - | `true` | may | 22 |
| exact bits | exact identity | O57 | [0,64) | O44 | [0,64) | - | `true` | must | 24 |
| computed dependency | address calculation | O33 | unspecified | O45 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O64 | unspecified | O45 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O51 | unspecified | O46 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O45 | unspecified | O46 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O65 | unspecified | O47 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O66 | unspecified | O47 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O51 | unspecified | O48 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O47 | unspecified | O48 | unspecified | - | `true` | may | 30 |
| PHI alternative | PHI alternative | O34 | unspecified | O57 | unspecified | 6 | `true` | may | 57 |
| PHI alternative | PHI alternative | O34 | unspecified | O57 | unspecified | 7 | `true` | may | 57 |
| PHI alternative | PHI alternative | O32 | unspecified | O65 | unspecified | 8 | `true` | may | 65 |
| PHI alternative | PHI alternative | O33 | unspecified | O65 | unspecified | 9 | `true` | may | 65 |
| call return | call return transfer | O34 | [0,64) | O32 | [0,64) | 10 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0)` | may | 20 |
| exact bits | call return transfer | O34 | [0,64) | O32 | [0,64) | 10 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0)` | may | 20 |
| call return | call return transfer | O34 | [0,64) | O32 | [0,64) | 11 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0)` | may | 20 |
| exact bits | call return transfer | O34 | [0,64) | O32 | [0,64) | 11 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0)` | may | 20 |
| call return | call return transfer | O34 | [0,64) | O33 | [0,64) | 12 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0)` | may | 25 |
| exact bits | call return transfer | O34 | [0,64) | O33 | [0,64) | 12 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0)` | may | 25 |
| call return | call return transfer | O34 | [0,64) | O33 | [0,64) | 13 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0)` | may | 25 |
| exact bits | call return transfer | O34 | [0,64) | O33 | [0,64) | 13 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0)` | may | 25 |
| same object | exact identity | O49 | [0,64) | O34 | [0,64) | - | `true` | must | 4 |
| same object | exact identity | O57 | [0,64) | O41 | [0,64) | - | `true` | must | 19 |
| same object | exact identity | O57 | [0,64) | O44 | [0,64) | - | `true` | must | 24 |
| same object | call return transfer | O34 | [0,64) | O32 | [0,64) | 10 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0)` | may | 20 |
| same object | call return transfer | O34 | [0,64) | O32 | [0,64) | 11 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0)` | may | 20 |
| same object | call return transfer | O34 | [0,64) | O33 | [0,64) | 12 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0)` | may | 25 |
| same object | call return transfer | O34 | [0,64) | O33 | [0,64) | 13 | `(target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0)` | may | 25 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 10 |
| subobject / delta +4 bytes | address calculation | O57 | unspecified | O37 | unspecified | 2 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 13 |
| subobject / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 3 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 22 |
| subobject / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 4 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 27 |
| subobject / delta +48 bytes | address calculation | O65 | unspecified | O47 | unspecified | 5 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 30 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 5 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 10 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | may | 5 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 11 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | may | 5 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 12 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | may | 5 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 13 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | may | 5 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 16 | `(true && register:144:1 != 0)` | must | 9 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 17 | `(true && register:144:1 != 0)` | must | 9 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 18 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 9 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 19 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 9 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 20 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 9 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 21 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 9 |
| address expression / delta +4 bytes | address calculation | O57 | unspecified | O37 | unspecified | 23 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 12 |
| address expression / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 25 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 21 |
| address expression / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 26 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 21 |
| address expression / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 27 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 21 |
| address expression / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 29 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 26 |
| address expression / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 30 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 26 |
| address expression / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 31 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 26 |
| address expression / delta +48 bytes | address calculation | O65 | unspecified | O47 | unspecified | 33 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 29 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `(true && register:144:1 != 0)` | must | 5 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 10 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))` | may | 5 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 11 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))` | may | 5 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 12 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))` | may | 5 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O35 | unspecified | 13 | `callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))` | may | 5 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 16 | `(true && register:144:1 != 0)` | must | 9 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 17 | `(true && register:144:1 != 0)` | must | 9 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 18 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 9 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 19 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 9 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 20 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && ((true && register:144:1 != 0))` | may | 9 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O36 | unspecified | 21 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && ((true && register:144:1 != 0))` | may | 9 |
| subobject / delta +4 bytes | address calculation | O57 | unspecified | O37 | unspecified | 23 | `((true && register:144:1 != 0) || (true && register:144:1 == 0))` | must | 12 |
| subobject / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 25 | `(((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4)` | must | 21 |
| subobject / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 26 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 != 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 21 |
| subobject / delta +32 bytes | address calculation | O32 | unspecified | O42 | unspecified | 27 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=17) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4 && register:144:1 == 0))) && ((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | may | 21 |
| subobject / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 29 | `((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4)` | must | 26 |
| subobject / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 30 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 != 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 26 |
| subobject / delta +40 bytes | address calculation | O33 | unspecified | O45 | unspecified | 31 | `(callsite(psm-function-sha256-v1-9ad413bb7105e357507f2b12ff954bddfc486cf4d4fdeaaa873a570a537705aa,op=22) && ((target(conditional_constructor_no_write_target@ram:10619648) && ((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4 && value:v7[register:16:4] == const:2:4 && register:144:1 == 0))) && (((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4))` | may | 26 |
| subobject / delta +48 bytes | address calculation | O65 | unspecified | O47 | unspecified | 33 | `(((((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] != const:1:4) && value:v7[register:16:4] == const:2:4) || (((true && register:144:1 != 0) || (true && register:144:1 == 0)) && value:v7[register:16:4] == const:1:4))` | must | 29 |

## Independent machine oracle

### MUST

- Both reaching constructor STOREs remain available as the complete current kind set {1,2}.
- The +0x20 and +0x28 payload LOADs remain separate branch-guarded field observations.
- The exact direct target body proves no memory clobber for this generation.

### MAY

- The two values are alternatives from different CFG paths, not one object with both tags simultaneously.

### MUST NOT

- The conditional overwrite is treated as unconditional.
- A body-proven no-write call destroys all constructor-state evidence.
- The two payload offsets are merged into one field.

## Unresolved frontiers

- **unknown_memory_endianness** at `conditional_constructor_direct_caller/O10` / G1 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
