# S1_16GenericHelperAndPhiKeepOriginsSeparate

Distinct same-shaped Account and Car origins each have a typed +0x10 read and also reach one untyped helper through two callsites and a separate PHI-selected call. The model retains separate owner views with one deduplicated observed layout shape, while all traversal routes preserve their caller and invocation contexts. Compatible layout does not prove SameType or SameObject.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S1.16_generic_helper_and_phi_keep_origins_separate` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 5 / 31 / 45 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 5 / 0 |
| Relations / fields / type uses / frontiers | 62 / 8 / 50 / 0 |
| Source instructions / exact encodings / observed bytes | 27 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_16_phi_object_helper_dispatch` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `s1_16_account_use` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `s1_16_car_use` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `s1_16_generic_field_reader` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `s1_16_two_object_helper_dispatch` | 0 / 9 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `s1_16_phi_object_helper_dispatch` at `ram:0xa43200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_16_account_use` at `ram:0xa43040` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_16_car_use` at `ram:0xa43080` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_16_generic_field_reader` at `ram:0xa43000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_16_two_object_helper_dispatch` at `ram:0xa43100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_16_generic_field_reader

Entry: `ram:0xa43000`; graph revision: 1; operations: 4; values: 7.

### Independent source-model oracle

```c
struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long balance; };
struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long mileage; };
unsigned long long fx_generic_print(void *p) {
    return *(unsigned long long *)((unsigned char *)p + 0x10);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43000 | 0 | INT_ADD | unique:0xa43100:8 | register:0x8:8, const:0x10:8 |
| ram:0xa43001 | 0 | LOAD | unique:0xa43108:8 | const:0x1:8, unique:0xa43100:8 |
| ram:0xa43002 | 0 | COPY | register:0x0:8 | unique:0xa43108:8 |
| ram:0xa43003 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  ENTRY_F0 -->|entry e1| B_F0_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 16 | no |

## Function s1_16_account_use

Entry: `ram:0xa43040`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long balance; };
unsigned long long fx_account_use(struct fx_DecoyAccount *a) {
    return a->balance;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43040 | 0 | INT_ADD | unique:0xa43140:8 | register:0x8:8, const:0x10:8 |
| ram:0xa43041 | 0 | LOAD | unique:0xa43148:8 | const:0x1:8, unique:0xa43140:8 |
| ram:0xa43042 | 0 | COPY | register:0x0:8 | unique:0xa43148:8 |
| ram:0xa43043 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 16 | no |

## Function s1_16_car_use

Entry: `ram:0xa43080`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long mileage; };
unsigned long long fx_car_use(struct fx_DecoyCar *c) {
    return c->mileage;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43080 | 0 | INT_ADD | unique:0xa43180:8 | register:0x8:8, const:0x10:8 |
| ram:0xa43081 | 0 | LOAD | unique:0xa43188:8 | const:0x1:8, unique:0xa43180:8 |
| ram:0xa43082 | 0 | COPY | register:0x0:8 | unique:0xa43188:8 |
| ram:0xa43083 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 16 | no |

## Function s1_16_two_object_helper_dispatch

Entry: `ram:0xa43100`; graph revision: 4; operations: 10; values: 11.

### Independent source-model oracle

```c
struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long balance; };
struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; unsigned long long mileage; };
unsigned long long fx_account_use(struct fx_DecoyAccount *a);
unsigned long long fx_car_use(struct fx_DecoyCar *c);
unsigned long long fx_generic_print(void *p);
void fx_decoy_dispatch(struct fx_DecoyAccount *a, struct fx_DecoyCar *c) {
    fx_account_use(a);
    fx_car_use(c);
    fx_generic_print(a);
    fx_generic_print(c);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43100 | 0 | COPY | unique:0xa43200:8 | register:0x8:8 |
| ram:0xa43100 | 1 | COPY | unique:0xa43208:8 | register:0x10:8 |
| ram:0xa43101 | 0 | CALL | - | const:0xa43040:8 |
| ram:0xa43102 | 0 | COPY | register:0x8:8 | unique:0xa43208:8 |
| ram:0xa43103 | 0 | CALL | - | const:0xa43080:8 |
| ram:0xa43104 | 0 | COPY | register:0x8:8 | unique:0xa43200:8 |
| ram:0xa43105 | 0 | CALL | - | const:0xa43000:8 |
| ram:0xa43106 | 0 | COPY | register:0x8:8 | unique:0xa43208:8 |
| ram:0xa43107 | 0 | CALL | - | const:0xa43000:8 |
| ram:0xa43108 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  B_F3_4["block 4"]
  B_F3_5["block 5"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / unconditional| B_F3_2
  B_F3_2 -->|e3 / unconditional| B_F3_3
  B_F3_3 -->|e4 / unconditional| B_F3_4
  B_F3_4 -->|e5 / unconditional| B_F3_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |
| 4 | 3 | 4 | `true` | no |
| 5 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function s1_16_phi_object_helper_dispatch

Entry: `ram:0xa43200`; graph revision: 5; operations: 9; values: 13.

### Independent source-model oracle

```c
struct fx_DecoyAccount;
struct fx_DecoyCar;
unsigned long long fx_generic_print(void *p);
void fx_decoy_phi_dispatch(struct fx_DecoyAccount *a, struct fx_DecoyCar *c, bool select_car) {
    void *selected = select_car ? (void *)c : (void *)a;
    fx_generic_print(selected);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43200 | 0 | INT_EQUAL | unique:0xa43300:1 | register:0x40:8, const:0x1:8 |
| ram:0xa43200 | 1 | CBRANCH | - | const:0xa43210:8, unique:0xa43300:1 |
| ram:0xa43201 | 0 | COPY | unique:0xa43308:8 | register:0x8:8 |
| ram:0xa43201 | 1 | BRANCH | - | const:0xa43220:8 |
| ram:0xa43210 | 0 | COPY | unique:0xa43308:8 | register:0x10:8 |
| ram:0xa43210 | 1 | BRANCH | - | const:0xa43220:8 |
| ram:0xa43220 | 0 | COPY | register:0x8:8 | unique:0xa43308:8 |
| ram:0xa43221 | 0 | CALL | - | const:0xa43000:8 |
| ram:0xa43222 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  B_F4_3["block 3"]
  B_F4_4["block 4"]
  B_F4_5["block 5"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / guarded| B_F4_3
  B_F4_1 -->|e3 / guarded| B_F4_2
  B_F4_2 -->|e4 / unconditional| B_F4_4
  B_F4_3 -->|e5 / unconditional| B_F4_4
  B_F4_4 -->|e6 / unconditional| B_F4_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:64:8 == const:1:8` | no |
| 3 | 1 | 2 | `register:64:8 != const:1:8` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |
| 6 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O10 (F0/V2), O16 (F0/V8) |
| 1 | O11 (F0/V3), O18 (F0/V10) |
| 2 | O12 (F0/V4), O19 (F0/V11) |
| 3 | O27 (F1/V2), O28 (F1/V3) |
| 4 | O38 (F2/V2), O39 (F2/V3) |
| 5 | O49 (F3/V2), O50 (F3/V3) |
| 6 | O65 (F4/V1), O68 (F4/V4), O70 (F4/V6) |
| 7 | O66 (F4/V2), O67 (F4/V3), O69 (F4/V5), O71 (F4/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O10, O16 | `copy.same-width.bits.v1` |
| 1 | O11, O18 | `copy.same-width.bits.v1` |
| 2 | O12, O19 | `copy.same-width.bits.v1` |
| 3 | O27, O28 | `copy.same-width.bits.v1` |
| 4 | O38, O39 | `copy.same-width.bits.v1` |
| 5 | O49, O50 | `copy.same-width.bits.v1` |
| 6 | O65, O68, O70 | `copy.same-width.bits.v1` |
| 7 | O66, O67, O69, O71 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && register:64:8 != const:1:8) &#124;&#124; (true && register:64:8 == const:1:8))` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O8 / actual O4 / delta 0 |
| G13 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O3 / actual O6 / delta 0 |
| G13 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O7 / actual O4 / delta 0 |
| G14 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O5 / actual O3 / delta 0 |
| G14 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O9 / actual O5 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G2, G4, G13, G14 | 1 | yes | +0x10/8B / R | F0, F1, F2, F3, F4, F5, F6, F7 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O29 (s1_16_account_use / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O23 (s1_16_account_use / op2)` |
| `O29 (s1_16_account_use / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O23 (s1_16_account_use / op2)` |
| `O26 (s1_16_account_use / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O23 (s1_16_account_use / op2)` |
| `O26 (s1_16_account_use / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O23 (s1_16_account_use / op2)` |
| `O40 (s1_16_car_use / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O34 (s1_16_car_use / op2)` |
| `O40 (s1_16_car_use / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O34 (s1_16_car_use / op2)` |
| `O37 (s1_16_car_use / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O34 (s1_16_car_use / op2)` |
| `O37 (s1_16_car_use / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O34 (s1_16_car_use / op2)` |
| `O51 (s1_16_generic_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O45 (s1_16_generic_field_reader / op2)` |
| `O51 (s1_16_generic_field_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O45 (s1_16_generic_field_reader / op2)` |
| `O48 (s1_16_generic_field_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O45 (s1_16_generic_field_reader / op2)` |
| `O48 (s1_16_generic_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O45 (s1_16_generic_field_reader / op2)` |
| `O9 (s1_16_phi_object_helper_dispatch / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O0 (s1_16_phi_object_helper_dispatch / op1)` |
| `O13 (s1_16_phi_object_helper_dispatch / V5)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O0 (s1_16_phi_object_helper_dispatch / op1)` |
| `O9 (s1_16_phi_object_helper_dispatch / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O1 (s1_16_phi_object_helper_dispatch / op2)` |
| `O20 (s1_16_phi_object_helper_dispatch / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O7 (s1_16_phi_object_helper_dispatch / op8)` |
| `O26 (s1_16_account_use / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O23 (s1_16_account_use / op2)` |
| `O37 (s1_16_car_use / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O34 (s1_16_car_use / op2)` |
| `O48 (s1_16_generic_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O45 (s1_16_generic_field_reader / op2)` |
| `O72 (s1_16_two_object_helper_dispatch / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O57 (s1_16_two_object_helper_dispatch / op3)` |
| `O73 (s1_16_two_object_helper_dispatch / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O59 (s1_16_two_object_helper_dispatch / op5)` |
| `O74 (s1_16_two_object_helper_dispatch / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O61 (s1_16_two_object_helper_dispatch / op7)` |
| `O74 (s1_16_two_object_helper_dispatch / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O63 (s1_16_two_object_helper_dispatch / op9)` |
| `O70 (s1_16_two_object_helper_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=3) && (true)` | `O57 (s1_16_two_object_helper_dispatch / op3)` |
| `O67 (s1_16_two_object_helper_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` | `O59 (s1_16_two_object_helper_dispatch / op5)` |
| `O12 (s1_16_phi_object_helper_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-156d0e4ac633874ba8d028f7f5128895f5e7d10ceea19998e57637f29b5ab794,op=8) && (((true && register:64:8 != const:1:8) &#124;&#124; (true && register:64:8 == const:1:8)))` | `O7 (s1_16_phi_object_helper_dispatch / op8)` |
| `O68 (s1_16_two_object_helper_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` | `O61 (s1_16_two_object_helper_dispatch / op7)` |
| `O69 (s1_16_two_object_helper_dispatch / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` | `O63 (s1_16_two_object_helper_dispatch / op9)` |
| `O29 (s1_16_account_use / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O23 (s1_16_account_use / op2)` |
| `O40 (s1_16_car_use / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O34 (s1_16_car_use / op2)` |
| `O51 (s1_16_generic_field_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O45 (s1_16_generic_field_reader / op2)` |
| `O66 (s1_16_two_object_helper_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` | `O58 (s1_16_two_object_helper_dispatch / op4)` |
| `O19 (s1_16_phi_object_helper_dispatch / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-156d0e4ac633874ba8d028f7f5128895f5e7d10ceea19998e57637f29b5ab794,op=8) && (((true && register:64:8 != const:1:8) &#124;&#124; (true && register:64:8 == const:1:8)))` | `O6 (s1_16_phi_object_helper_dispatch / op7)` |
| `O65 (s1_16_two_object_helper_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` | `O60 (s1_16_two_object_helper_dispatch / op6)` |
| `O66 (s1_16_two_object_helper_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` | `O62 (s1_16_two_object_helper_dispatch / op8)` |
| `O70 (s1_16_two_object_helper_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=3) && (true)` | `O57 (s1_16_two_object_helper_dispatch / op3)` |
| `O67 (s1_16_two_object_helper_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` | `O59 (s1_16_two_object_helper_dispatch / op5)` |
| `O12 (s1_16_phi_object_helper_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-156d0e4ac633874ba8d028f7f5128895f5e7d10ceea19998e57637f29b5ab794,op=8) && (((true && register:64:8 != const:1:8) &#124;&#124; (true && register:64:8 == const:1:8)))` | `O7 (s1_16_phi_object_helper_dispatch / op8)` |
| `O68 (s1_16_two_object_helper_dispatch / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` | `O61 (s1_16_two_object_helper_dispatch / op7)` |
| `O69 (s1_16_two_object_helper_dispatch / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` | `O63 (s1_16_two_object_helper_dispatch / op9)` |
| `O71 (s1_16_two_object_helper_dispatch / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` | `O56 (s1_16_two_object_helper_dispatch / op2)` |
| `O70 (s1_16_two_object_helper_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` | `O55 (s1_16_two_object_helper_dispatch / op1)` |
| `O71 (s1_16_two_object_helper_dispatch / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` | `O56 (s1_16_two_object_helper_dispatch / op2)` |
| `O66 (s1_16_two_object_helper_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` | `O58 (s1_16_two_object_helper_dispatch / op4)` |
| `O19 (s1_16_phi_object_helper_dispatch / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-156d0e4ac633874ba8d028f7f5128895f5e7d10ceea19998e57637f29b5ab794,op=8) && (((true && register:64:8 != const:1:8) &#124;&#124; (true && register:64:8 == const:1:8)))` | `O6 (s1_16_phi_object_helper_dispatch / op7)` |
| `O65 (s1_16_two_object_helper_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` | `O60 (s1_16_two_object_helper_dispatch / op6)` |
| `O66 (s1_16_two_object_helper_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` | `O62 (s1_16_two_object_helper_dispatch / op8)` |
| `O71 (s1_16_two_object_helper_dispatch / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` | `O56 (s1_16_two_object_helper_dispatch / op2)` |
| `O70 (s1_16_two_object_helper_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` | `O55 (s1_16_two_object_helper_dispatch / op1)` |
| `O71 (s1_16_two_object_helper_dispatch / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9 / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` | `O56 (s1_16_two_object_helper_dispatch / op2)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / s1_16_account_use / G0 +0x10 / 8 bytes / operation s1_16_account_use O2 / constant address / original guard C0 `true` | field #3 / s1_16_two_object_helper_dispatch / G13 +0x10 / 8 bytes (delta +0x0, may; constant address; context C13: true) | s1_16_two_object_helper_dispatch O6 -> s1_16_account_use O4 | C6 / s1_16_two_object_helper_dispatch / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=3) && (true)` |
| field #1 / local observation / s1_16_car_use / G1 +0x10 / 8 bytes / operation s1_16_car_use O2 / constant address / original guard C1 `true` | field #4 / s1_16_two_object_helper_dispatch / G14 +0x10 / 8 bytes (delta +0x0, may; constant address; context C14: true) | s1_16_two_object_helper_dispatch O3 -> s1_16_car_use O4 | C7 / s1_16_two_object_helper_dispatch / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` |
| field #2 / local observation / s1_16_generic_field_reader / G2 +0x10 / 8 bytes / operation s1_16_generic_field_reader O2 / constant address / original guard C2 `true` | field #5 / s1_16_phi_object_helper_dispatch / G4 +0x10 / 8 bytes (delta +0x0, may; constant address; context C15: ((true && register:64:8 != const:1:8) &#124;&#124; (true && register:64:8 == const:1:8))) | s1_16_phi_object_helper_dispatch O4 -> s1_16_generic_field_reader O4 | C5 / s1_16_phi_object_helper_dispatch / `callsite(psm-function-sha256-v1-156d0e4ac633874ba8d028f7f5128895f5e7d10ceea19998e57637f29b5ab794,op=8) && (((true && register:64:8 != const:1:8) || (true && register:64:8 == const:1:8)))` |
| field #2 / local observation / s1_16_generic_field_reader / G2 +0x10 / 8 bytes / operation s1_16_generic_field_reader O2 / constant address / original guard C2 `true` | field #6 / s1_16_two_object_helper_dispatch / G13 +0x10 / 8 bytes (delta +0x0, may; constant address; context C16: true) | s1_16_two_object_helper_dispatch O4 -> s1_16_generic_field_reader O4 | C8 / s1_16_two_object_helper_dispatch / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` |
| field #2 / local observation / s1_16_generic_field_reader / G2 +0x10 / 8 bytes / operation s1_16_generic_field_reader O2 / constant address / original guard C2 `true` | field #7 / s1_16_two_object_helper_dispatch / G14 +0x10 / 8 bytes (delta +0x0, may; constant address; context C17: true) | s1_16_two_object_helper_dispatch O5 -> s1_16_generic_field_reader O4 | C9 / s1_16_two_object_helper_dispatch / `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C5 | 0 | yes | F0 | O13 | B1 | e3 | `!=` | O13 (64) | O14 (64) | O0 | may |
| C5 | 1 | yes | F0 | O13 | B1 | e2 | `==` | O13 (64) | O14 (64) | O0 | may |
| C6 | 0 | yes | F4 | O29 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F4 | O40 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F4 | O51 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F4 | O51 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C13 | C0 | s1_16_account_use / F1 | `true` |
| C13 | C6 | s1_16_two_object_helper_dispatch / F4 | `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=3) && (true)` |
| C14 | C1 | s1_16_car_use / F2 | `true` |
| C14 | C7 | s1_16_two_object_helper_dispatch / F4 | `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=5) && (true)` |
| C15 | C2 | s1_16_generic_field_reader / F3 | `true` |
| C15 | C5 | s1_16_phi_object_helper_dispatch / F0 | `callsite(psm-function-sha256-v1-156d0e4ac633874ba8d028f7f5128895f5e7d10ceea19998e57637f29b5ab794,op=8) && (((true && register:64:8 != const:1:8) &#124;&#124; (true && register:64:8 == const:1:8)))` |
| C16 | C2 | s1_16_generic_field_reader / F3 | `true` |
| C16 | C8 | s1_16_two_object_helper_dispatch / F4 | `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=7) && (true)` |
| C17 | C2 | s1_16_generic_field_reader / F3 | `true` |
| C17 | C9 | s1_16_two_object_helper_dispatch / F4 | `callsite(psm-function-sha256-v1-ba8095bb33b2f35ef2a9a61f0a1b13f6acb5d589f24e9726791348c965fe7f57,op=9) && (true)` |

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
  O16["F0 / V8"]
  O18["F0 / V10"]
  O19["F0 / V11"]
  O26["F1 / V1"]
  O27["F1 / V2"]
  O28["F1 / V3"]
  O29["F1 / V4"]
  O30["F1 / V5"]
  O31["F1 / V6"]
  O37["F2 / V1"]
  O38["F2 / V2"]
  O39["F2 / V3"]
  O40["F2 / V4"]
  O41["F2 / V5"]
  O42["F2 / V6"]
  O48["F3 / V1"]
  O49["F3 / V2"]
  O50["F3 / V3"]
  O51["F3 / V4"]
  O52["F3 / V5"]
  O53["F3 / V6"]
  O65["F4 / V1"]
  O66["F4 / V2"]
  O67["F4 / V3"]
  O68["F4 / V4"]
  O69["F4 / V5"]
  O70["F4 / V6"]
  O71["F4 / V7"]
  O29 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O23| O26
  O40 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O34| O37
  O51 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O45| O48
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O9
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O9
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O10
  O18 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O11
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O12
  O10 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O19| O19
  O11 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O19| O19
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O28
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O37
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O37
  O42 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O38
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O38
  O38 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O35| O39
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O48
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O48
  O53 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O49
  O48 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O49
  O49 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O46| O50
  O70 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O55| O65
  O71 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O56| O66
  O66 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O58| O67
  O65 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O60| O68
  O66 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O62| O69
  O12 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O7| O51
  O12 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O7| O51
  O70 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O57| O29
  O70 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O57| O29
  O67 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O59| O40
  O67 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O59| O40
  O68 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O61| O51
  O68 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O61| O51
  O69 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9 / boundary O63| O51
  O69 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9 / boundary O63| O51
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O6| O12
  O70 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O55| O65
  O71 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O56| O66
  O66 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O58| O67
  O65 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O60| O68
  O66 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O62| O69
  O12 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O7| O51
  O70 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O57| O29
  O67 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O59| O40
  O68 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O61| O51
  O69 -.->|same object / call argument transfer / 0..64 to 0..64 / c9 / boundary O63| O51
  O29 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O23| O26
  O40 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O34| O37
  O51 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O45| O48
  O29 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O26
  O40 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O33| O37
  O51 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O44| O48
  O29 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O26
  O40 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O33| O37
  O51 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O44| O48
  O27 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O49
  O38 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O49
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O29 | unspecified | O26 | unspecified | 0 | `true` | must | 23 |
| address expression / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 1 | `true` | must | 34 |
| address expression / delta +16 bytes | address calculation | O51 | unspecified | O48 | unspecified | 2 | `true` | must | 45 |
| computed dependency | computed | O13 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O14 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O16 | [0,64) | O10 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O18 | [0,64) | O11 | [0,64) | - | `true` | must | 4 |
| exact bits | exact identity | O19 | [0,64) | O12 | [0,64) | - | `true` | must | 6 |
| PHI alternative | PHI alternative | O10 | unspecified | O19 | unspecified | 3 | `true` | may | 19 |
| PHI alternative | PHI alternative | O11 | unspecified | O19 | unspecified | 4 | `true` | may | 19 |
| computed dependency | address calculation | O29 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O30 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O31 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| exact bits | exact identity | O27 | [0,64) | O28 | [0,64) | - | `true` | must | 24 |
| computed dependency | address calculation | O40 | unspecified | O37 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O41 | unspecified | O37 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O42 | unspecified | O38 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O37 | unspecified | O38 | unspecified | - | `true` | may | 34 |
| exact bits | exact identity | O38 | [0,64) | O39 | [0,64) | - | `true` | must | 35 |
| computed dependency | address calculation | O51 | unspecified | O48 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O52 | unspecified | O48 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O53 | unspecified | O49 | unspecified | - | `true` | may | 45 |
| computed dependency | memory load | O48 | unspecified | O49 | unspecified | - | `true` | may | 45 |
| exact bits | exact identity | O49 | [0,64) | O50 | [0,64) | - | `true` | must | 46 |
| exact bits | exact identity | O70 | [0,64) | O65 | [0,64) | - | `true` | must | 55 |
| exact bits | exact identity | O71 | [0,64) | O66 | [0,64) | - | `true` | must | 56 |
| exact bits | exact identity | O66 | [0,64) | O67 | [0,64) | - | `true` | must | 58 |
| exact bits | exact identity | O65 | [0,64) | O68 | [0,64) | - | `true` | must | 60 |
| exact bits | exact identity | O66 | [0,64) | O69 | [0,64) | - | `true` | must | 62 |
| call argument | call argument transfer | O12 | [0,64) | O51 | [0,64) | 5 | `((true && register:64:8 != const:1:8) || (true && register:64:8 == const:1:8))` | may | 7 |
| exact bits | call argument transfer | O12 | [0,64) | O51 | [0,64) | 5 | `((true && register:64:8 != const:1:8) || (true && register:64:8 == const:1:8))` | may | 7 |
| call argument | call argument transfer | O70 | [0,64) | O29 | [0,64) | 6 | `true` | may | 57 |
| exact bits | call argument transfer | O70 | [0,64) | O29 | [0,64) | 6 | `true` | may | 57 |
| call argument | call argument transfer | O67 | [0,64) | O40 | [0,64) | 7 | `true` | may | 59 |
| exact bits | call argument transfer | O67 | [0,64) | O40 | [0,64) | 7 | `true` | may | 59 |
| call argument | call argument transfer | O68 | [0,64) | O51 | [0,64) | 8 | `true` | may | 61 |
| exact bits | call argument transfer | O68 | [0,64) | O51 | [0,64) | 8 | `true` | may | 61 |
| call argument | call argument transfer | O69 | [0,64) | O51 | [0,64) | 9 | `true` | may | 63 |
| exact bits | call argument transfer | O69 | [0,64) | O51 | [0,64) | 9 | `true` | may | 63 |
| same object | exact identity | O19 | [0,64) | O12 | [0,64) | - | `true` | must | 6 |
| same object | exact identity | O70 | [0,64) | O65 | [0,64) | - | `true` | must | 55 |
| same object | exact identity | O71 | [0,64) | O66 | [0,64) | - | `true` | must | 56 |
| same object | exact identity | O66 | [0,64) | O67 | [0,64) | - | `true` | must | 58 |
| same object | exact identity | O65 | [0,64) | O68 | [0,64) | - | `true` | must | 60 |
| same object | exact identity | O66 | [0,64) | O69 | [0,64) | - | `true` | must | 62 |
| same object | call argument transfer | O12 | [0,64) | O51 | [0,64) | 5 | `((true && register:64:8 != const:1:8) || (true && register:64:8 == const:1:8))` | may | 7 |
| same object | call argument transfer | O70 | [0,64) | O29 | [0,64) | 6 | `true` | may | 57 |
| same object | call argument transfer | O67 | [0,64) | O40 | [0,64) | 7 | `true` | may | 59 |
| same object | call argument transfer | O68 | [0,64) | O51 | [0,64) | 8 | `true` | may | 61 |
| same object | call argument transfer | O69 | [0,64) | O51 | [0,64) | 9 | `true` | may | 63 |
| subobject / delta +16 bytes | address calculation | O29 | unspecified | O26 | unspecified | 0 | `true` | must | 23 |
| subobject / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 1 | `true` | must | 34 |
| subobject / delta +16 bytes | address calculation | O51 | unspecified | O48 | unspecified | 2 | `true` | must | 45 |
| address expression / delta +16 bytes | address calculation | O29 | unspecified | O26 | unspecified | 0 | `true` | must | 22 |
| address expression / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 1 | `true` | must | 33 |
| address expression / delta +16 bytes | address calculation | O51 | unspecified | O48 | unspecified | 2 | `true` | must | 44 |
| subobject / delta +16 bytes | address calculation | O29 | unspecified | O26 | unspecified | 0 | `true` | must | 22 |
| subobject / delta +16 bytes | address calculation | O40 | unspecified | O37 | unspecified | 1 | `true` | must | 33 |
| subobject / delta +16 bytes | address calculation | O51 | unspecified | O48 | unspecified | 2 | `true` | must | 44 |
| compatible type | unspecified | O27 | unspecified | O49 | unspecified | - | `true` | may | - |
| compatible type | unspecified | O38 | unspecified | O49 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The independent Account and Car reader bodies each perform an exact eight-byte read at +0x10.
- Account and Car retain different owner groups while their equal +0x10/8B observations share one shape candidate.
- The same helper body performs one exact eight-byte read at +0x10 for each of three matched invocations.
- The shared shape includes callsite-projected object views while retaining only three distinct source LOADs.
- The first and second direct call inputs resolve to the independent RCX Account and RDX Car entries.
- The third helper call consumes a real two-edge PHI whose branch-local inputs trace to Account and Car.
- Forward traversals from both source pointers and the PHI reach the shared helper LOAD through their own call contexts.
- Typed Account and Car calls reach the corresponding reader body and field observation.

### MAY

- Account and Car retain compatible observed byte shapes across the typed reads and generic helper access.

### MUST NOT

- The shared void-pointer helper proves Account and Car have the same nominal type.
- The helper's one static LOAD proves all invocation actuals denote one runtime object.
- A PHI between Account and Car collapses its predecessor provenance into a proven SameType or SameObject.

## Unresolved frontiers

No unresolved frontiers were returned.
