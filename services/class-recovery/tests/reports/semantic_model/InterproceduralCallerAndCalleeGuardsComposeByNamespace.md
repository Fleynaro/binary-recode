# InterproceduralCallerAndCalleeGuardsComposeByNamespace

A caller passes an object only under kind == 1; the callee reads payload only under its local enabled != 0 branch. The projected field context must require both conditions while preserving each guard's function-local SSA and CFG identity.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `interprocedural-guard-conjunction-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 16 / 23 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 42 / 5 / 47 / 2 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guard_composition_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `guard_composition_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guard_composition_caller` at `ram:0xd85000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guard_composition_callee` at `ram:0xd86000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guard_composition_caller

Entry: `ram:0xd85000`; graph revision: 1; operations: 7; values: 10.

### Independent source-model oracle

```c
void guard_composition_caller(Object *p) {
    if (p->kind == 1) guard_composition_callee(p);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd85000 | 0 | INT_ADD | unique:0xd85100:8 | register:0x8:8, const:0x8:8 |
| ram:0xd85000 | 1 | LOAD | unique:0xd85108:4 | const:0x1:8, unique:0xd85100:8 |
| ram:0xd85000 | 2 | INT_EQUAL | unique:0xd85110:1 | unique:0xd85108:4, const:0x1:4 |
| ram:0xd85000 | 3 | CBRANCH | - | const:0xd85002:8, unique:0xd85110:1 |
| ram:0xd85001 | 0 | RETURN | - | const:0x0:8 |
| ram:0xd85002 | 0 | CALL | - | const:0xd86000:8 |
| ram:0xd85002 | 1 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:14176520:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:14176520:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |

## Function guard_composition_callee

Entry: `ram:0xd86000`; graph revision: 2; operations: 9; values: 13.

### Independent source-model oracle

```c
unsigned int guard_composition_callee(Object *p) {
    if (p->enabled != 0) return p->payload;
    return 0;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd86000 | 0 | INT_ADD | unique:0xd86100:8 | register:0x8:8, const:0xc:8 |
| ram:0xd86000 | 1 | LOAD | unique:0xd86108:4 | const:0x1:8, unique:0xd86100:8 |
| ram:0xd86000 | 2 | INT_NOTEQUAL | unique:0xd86110:1 | unique:0xd86108:4, const:0x0:4 |
| ram:0xd86000 | 3 | CBRANCH | - | const:0xd86002:8, unique:0xd86110:1 |
| ram:0xd86001 | 0 | RETURN | - | const:0x0:8 |
| ram:0xd86002 | 0 | INT_ADD | unique:0xd86118:8 | register:0x8:8, const:0x10:8 |
| ram:0xd86002 | 1 | LOAD | unique:0xd86120:4 | const:0x1:8, unique:0xd86118:8 |
| ram:0xd86002 | 2 | COPY | register:0x0:4 | unique:0xd86120:4 |
| ram:0xd86002 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:14180616:4] != const:0:4` | no |
| 3 | 1 | 2 | `value:v2[unique:14180616:4] == const:0:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 12 | no |
| 2 | 7 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O30 (F1/V5), O31 (F1/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O30, O31 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 12 | 4 bytes | whole access |  | read | integer (32 bits, must) | `value:v2[unique:14176520:4] == const:1:4` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O6 / actual O4 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(value:v2[unique:14176520:4] == const:1:4) && ((true && value:v2[unique:slot1:4] != const:0:4))` | may | prior row #2 / original machine field #2 / source guard context C2 `(true && value:v2[unique:slot1:4] != const:0:4)` via call O6 / actual O4 / delta 0 |
| G1 | 12 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 3 | yes | +0x8/4B / R / integer<br>+0xc/4B / R / integer<br>+0x10/4B / R | F0, F3, F4 |
| S1 | G1 | 2 | yes | +0xc/4B / R / integer<br>+0x10/4B / R | F1, F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O10 (guard_composition_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guard_composition_caller / op2)` |
| `O10 (guard_composition_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guard_composition_caller / op2)` |
| `O7 (guard_composition_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guard_composition_caller / op2)` |
| `O7 (guard_composition_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guard_composition_caller / op2)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (guard_composition_callee / op2)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (guard_composition_callee / op2)` |
| `O26 (guard_composition_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (guard_composition_callee / op2)` |
| `O26 (guard_composition_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (guard_composition_callee / op2)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O23 (guard_composition_callee / op7)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O23 (guard_composition_callee / op7)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O23 (guard_composition_callee / op7)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O23 (guard_composition_callee / op7)` |
| `O9 (guard_composition_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (guard_composition_caller / op3)` |
| `O8 (guard_composition_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (guard_composition_caller / op3)` |
| `O9 (guard_composition_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (guard_composition_caller / op4)` |
| `O28 (guard_composition_callee / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O19 (guard_composition_callee / op3)` |
| `O27 (guard_composition_callee / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O19 (guard_composition_callee / op3)` |
| `O28 (guard_composition_callee / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O20 (guard_composition_callee / op4)` |
| `O7 (guard_composition_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guard_composition_caller / op2)` |
| `O16 (guard_composition_caller / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O5 (guard_composition_caller / op6)` |
| `O26 (guard_composition_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (guard_composition_callee / op2)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O23 (guard_composition_callee / op7)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O5 (guard_composition_caller / op6)` |
| `O10 (guard_composition_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O5 (guard_composition_caller / op6)` |
| `O10 (guard_composition_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guard_composition_caller / op2)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (guard_composition_callee / op2)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O23 (guard_composition_callee / op7)` |
| `O26 (guard_composition_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O18 (guard_composition_callee / op2)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O23 (guard_composition_callee / op7)` |
| `O10 (guard_composition_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O5 (guard_composition_caller / op6)` |
| `O7 (guard_composition_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (guard_composition_caller / op1)` |
| `O26 (guard_composition_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O17 (guard_composition_callee / op1)` |
| `O26 (guard_composition_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O17 (guard_composition_callee / op1)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `(callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:14176520:4] == const:1:4)) && ((true && value:v2[unique:14180616:4] != const:0:4))` | `O22 (guard_composition_callee / op6)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O17 (guard_composition_callee / op1)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9 / `(callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:14176520:4] == const:1:4)) && ((true && value:v2[unique:14180616:4] != const:0:4))` | `O22 (guard_composition_callee / op6)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O17 (guard_composition_callee / op1)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |
| `O32 (guard_composition_callee / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9 / `(callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:14176520:4] == const:1:4)) && ((true && value:v2[unique:14180616:4] != const:0:4))` | `O22 (guard_composition_callee / op6)` |
| `O26 (guard_composition_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O17 (guard_composition_callee / op1)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |
| `O29 (guard_composition_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `(true && value:v2[unique:slot1:4] != const:0:4)` | `O22 (guard_composition_callee / op6)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / guard_composition_callee / G1 +0xc / 4 bytes / operation guard_composition_callee O2 / constant address / original guard C1 `true` | field #3 / guard_composition_caller / G0 +0xc / 4 bytes (delta +0x0, may; constant address; context C10: value:v2[unique:14176520:4] == const:1:4) | guard_composition_caller O4 -> guard_composition_callee O7 | C3 / guard_composition_caller / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |
| field #2 / local observation / guard_composition_callee / G1 +0x10 / 4 bytes / operation guard_composition_callee O7 / constant address / original guard C2 `(true && value:v2[unique:slot1:4] != const:0:4)` | field #4 / guard_composition_caller / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11: (value:v2[unique:14176520:4] == const:1:4) && ((true && value:v2[unique:slot1:4] != const:0:4))) | guard_composition_caller O4 -> guard_composition_callee O7 | C3 / guard_composition_caller / `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | - | B1 | e2 | `!=` | O27 (32) | O35 (32) | O19 | may |
| C3 | 0 | yes | F0 | O8 | B1 | e2 | `==` | O8 (32) | O13 (32) | O2 | may |
| C6 | 0 | yes | F1 | - | B1 | e2 | `!=` | O27 (32) | O35 (32) | O19 | may |
| C7 | 0 | yes | F1 | - | B1 | e2 | `!=` | O27 (32) | O35 (32) | O19 | may |
| C8 | 0 | yes | F1 | - | B1 | e2 | `!=` | O27 (32) | O35 (32) | O19 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C3 | guard_composition_caller / F0 | `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |
| C9 | C6 | guard_composition_callee / F1 | `(true && value:v2[unique:slot1:4] != const:0:4)` |
| C10 | C1 | guard_composition_callee / F1 | `true` |
| C10 | C3 | guard_composition_caller / F0 | `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |
| C11 | C2 | guard_composition_callee / F1 | `(true && value:v2[unique:slot1:4] != const:0:4)` |
| C11 | C3 | guard_composition_caller / F0 | `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O7["F0 / V1"]
  O8["F0 / V2"]
  O9["F0 / V3"]
  O10["F0 / V4"]
  O11["F0 / V5"]
  O12["F0 / V6"]
  O13["F0 / V7"]
  O26["F1 / V1"]
  O27["F1 / V2"]
  O28["F1 / V3"]
  O29["F1 / V4"]
  O30["F1 / V5"]
  O31["F1 / V6"]
  O32["F1 / V7"]
  O33["F1 / V8"]
  O34["F1 / V9"]
  O35["F1 / V10"]
  O38["F1 / V13"]
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O32 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O26
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O29
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O8
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O8
  O8 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O9
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O9
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O26
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O26
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O27
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O28
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O28
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O29
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O29
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O30
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O30
  O30 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O24| O31
  O10 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O32
  O10 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O32
  O10 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O32
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O32 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O26
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O29
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O7
  O10 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O7
  O32 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O26
  O32 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c2 / boundary O17| O26
  O32 -.->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O26
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O22| O29
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O22| O29
  O32 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O22| O29
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O7
  O10 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O7
  O32 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O26
  O32 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c2 / boundary O17| O26
  O32 -.->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O17| O26
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O22| O29
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O22| O29
  O32 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O22| O29
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 1 | `true` | must | 18 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 2 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 23 |
| computed dependency | address calculation | O10 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O12 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O7 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O8 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O13 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O32 | unspecified | O26 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O33 | unspecified | O26 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O34 | unspecified | O27 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 18 |
| computed dependency | computed | O27 | unspecified | O28 | unspecified | - | `true` | may | 19 |
| computed dependency | computed | O35 | unspecified | O28 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O32 | unspecified | O29 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O38 | unspecified | O29 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O34 | unspecified | O30 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O29 | unspecified | O30 | unspecified | - | `true` | may | 23 |
| exact bits | exact identity | O30 | [0,32) | O31 | [0,32) | - | `true` | must | 24 |
| call argument | call argument transfer | O10 | [0,64) | O32 | [0,64) | 3 | `value:v2[unique:slot1:4] == const:1:4` | may | 5 |
| exact bits | call argument transfer | O10 | [0,64) | O32 | [0,64) | 3 | `value:v2[unique:slot1:4] == const:1:4` | may | 5 |
| same object | call argument transfer | O10 | [0,64) | O32 | [0,64) | 3 | `value:v2[unique:slot1:4] == const:1:4` | may | 5 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 1 | `true` | must | 18 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 2 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 23 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 3 | `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| address expression / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 1 | `true` | must | 17 |
| address expression / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 2 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 17 |
| address expression / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 3 | `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 17 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 7 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 22 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 8 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 22 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 9 | `(callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:14176520:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] != const:0:4))` | may | 22 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 3 | `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| subobject / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 1 | `true` | must | 17 |
| subobject / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 2 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 17 |
| subobject / delta +12 bytes | address calculation | O32 | unspecified | O26 | unspecified | 3 | `callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 17 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 7 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 22 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 8 | `(true && value:v2[unique:slot1:4] != const:0:4)` | must | 22 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O29 | unspecified | 9 | `(callsite(psm-function-sha256-v1-ca54b97409be66c61dff3c7831a4d46ed2bb08038fa28f5c37b36daeedb70b2c,op=6) && (value:v2[unique:14176520:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] != const:0:4))` | may | 22 |

## Independent machine oracle

### MUST

- The payload LOAD is projected to the caller object view with a context referencing both guard facts.
- Caller and callee typed predicates remain scoped to their own function manifests.

### MAY

- The conjunction does not prove either predicate globally outside this call route.

### MUST NOT

- Caller and callee guard atoms are flattened into one function scope or treated as OR alternatives.

## Unresolved frontiers

- **unclassified_local_discriminator_guard** at `guard_composition_callee/V7` / G1 / bits [0,64): Same-object discriminator and caller-context analysis returned an open frontier.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `guard_composition_callee/V5` / G0 / bits [0,32): An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: caller context does not imply a required source guard.


## Guard projection oracle

The projected +0x10 payload access is valid only under caller kind == 1 AND callee enabled != 0. The context composition table links the projected context to two function-scoped typed guard rows.
