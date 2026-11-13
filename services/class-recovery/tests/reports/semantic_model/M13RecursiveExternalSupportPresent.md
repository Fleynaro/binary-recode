# M13RecursiveExternalSupportPresent

One external function injects a concrete object pointer into an A-to-B-to-C-to-A call component. The report shows the seed edge separately from the three recursive transfers.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `recursive-external-support-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 4 / 15 / 25 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 0 |
| Relations / fields / type uses / frontiers | 50 / 12 / 50 / 0 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `recursive_member_A` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `recursive_member_B` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `recursive_external_support` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `recursive_member_C` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `recursive_member_A` at `ram:0x928100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `recursive_member_B` at `ram:0x928200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `recursive_external_support` at `ram:0x928000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `recursive_member_C` at `ram:0x928300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function recursive_external_support

Entry: `ram:0x928000`; graph revision: 1; operations: 3; values: 4.

### Independent source-model oracle

```c
void seed_component(Token *token) { recursive_member_A(token); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928000 | 0 | COPY | register:0x8:8 | const:0xa12000:8 |
| ram:0x928000 | 1 | CALL | - | const:0x928100:8 |
| ram:0x928000 | 2 | RETURN | - | const:0x0:8 |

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

## Function recursive_member_A

Entry: `ram:0x928100`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
void recursive_member_A(Token *token) { (void)token->field_0x20; recursive_member_B(token); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928100 | 0 | INT_ADD | unique:0x928200:8 | register:0x8:8, const:0x20:8 |
| ram:0x928100 | 1 | LOAD | unique:0x928208:4 | const:0x1:8, unique:0x928200:8 |
| ram:0x928100 | 2 | CALL | - | const:0x928200:8 |
| ram:0x928100 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function recursive_member_B

Entry: `ram:0x928200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void recursive_member_B(Token *token) { (void)token->field_0x28; recursive_member_C(token); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928200 | 0 | INT_ADD | unique:0x928300:8 | register:0x8:8, const:0x28:8 |
| ram:0x928200 | 1 | LOAD | unique:0x928308:4 | const:0x1:8, unique:0x928300:8 |
| ram:0x928200 | 2 | CALL | - | const:0x928300:8 |
| ram:0x928200 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 40 | no |

## Function recursive_member_C

Entry: `ram:0x928300`; graph revision: 4; operations: 4; values: 7.

### Independent source-model oracle

```c
void recursive_member_C(Token *token) { (void)token->field_0x30; recursive_member_A(token); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x928300 | 0 | INT_ADD | unique:0x928400:8 | register:0x8:8, const:0x30:8 |
| ram:0x928300 | 1 | LOAD | unique:0x928408:4 | const:0x1:8, unique:0x928400:8 |
| ram:0x928300 | 2 | CALL | - | const:0x928100:8 |
| ram:0x928300 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  ENTRY_F3 -->|entry e1| B_F3_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 48 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O25 (F2/V1), O26 (F2/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O25, O26 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 40 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O3 / delta 0 |
| G0 | 48 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6 / original machine field #2 / source guard context C2 `true` via call O3 / actual O3 / delta 0 |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4 / original machine field #0 / source guard context C0 `true` via call O3 / actual O3 / delta 0 |
| G1 | 40 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 48 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O3 / actual O3 / delta 0 |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O3 / actual O3 / delta 0 |
| G2 | 40 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5 / original machine field #1 / source guard context C1 `true` via call O3 / actual O3 / delta 0 |
| G2 | 48 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G6 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O2 / actual O1 / delta 0 |
| G6 | 40 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5 / original machine field #1 / source guard context C1 `true` via call O2 / actual O1 / delta 0 |
| G6 | 48 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #10 / original machine field #2 / source guard context C2 `true` via call O2 / actual O1 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G2, G6 | 3 | yes | +0x20/4B / R<br>+0x28/4B / R<br>+0x30/4B / R | F0, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (recursive_member_A / op2)` |
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (recursive_member_A / op2)` |
| `O4 (recursive_member_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (recursive_member_A / op2)` |
| `O4 (recursive_member_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (recursive_member_A / op2)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (recursive_member_B / op2)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (recursive_member_B / op2)` |
| `O15 (recursive_member_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (recursive_member_B / op2)` |
| `O15 (recursive_member_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (recursive_member_B / op2)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (recursive_member_C / op2)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (recursive_member_C / op2)` |
| `O33 (recursive_member_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (recursive_member_C / op2)` |
| `O33 (recursive_member_C / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (recursive_member_C / op2)` |
| `O4 (recursive_member_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (recursive_member_A / op2)` |
| `O9 (recursive_member_A / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (recursive_member_A / op3)` |
| `O15 (recursive_member_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (recursive_member_B / op2)` |
| `O20 (recursive_member_B / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (recursive_member_B / op3)` |
| `O27 (recursive_external_support / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23 (recursive_external_support / op2)` |
| `O33 (recursive_member_C / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (recursive_member_C / op2)` |
| `O38 (recursive_member_C / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O31 (recursive_member_C / op3)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | `O2 (recursive_member_A / op3)` |
| `O25 (recursive_external_support / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` | `O23 (recursive_external_support / op2)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | `O31 (recursive_member_C / op3)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | `O13 (recursive_member_B / op3)` |
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | `O2 (recursive_member_A / op3)` |
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | `O31 (recursive_member_C / op3)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | `O13 (recursive_member_B / op3)` |
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (recursive_member_A / op2)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (recursive_member_B / op2)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (recursive_member_C / op2)` |
| `O15 (recursive_member_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O12 (recursive_member_B / op2)` |
| `O26 (recursive_external_support / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` | `O22 (recursive_external_support / op1)` |
| `O33 (recursive_member_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O30 (recursive_member_C / op2)` |
| `O4 (recursive_member_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (recursive_member_A / op2)` |
| `O25 (recursive_external_support / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` | `O23 (recursive_external_support / op2)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | `O31 (recursive_member_C / op3)` |
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | `O2 (recursive_member_A / op3)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | `O13 (recursive_member_B / op3)` |
| `O26 (recursive_external_support / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` | `O22 (recursive_external_support / op1)` |
| `O4 (recursive_member_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | `O0 (recursive_member_A / op1)` |
| `O4 (recursive_member_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | `O0 (recursive_member_A / op1)` |
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | `O0 (recursive_member_A / op1)` |
| `O15 (recursive_member_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | `O11 (recursive_member_B / op1)` |
| `O15 (recursive_member_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | `O11 (recursive_member_B / op1)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | `O11 (recursive_member_B / op1)` |
| `O33 (recursive_member_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | `O29 (recursive_member_C / op1)` |
| `O33 (recursive_member_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | `O29 (recursive_member_C / op1)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | `O29 (recursive_member_C / op1)` |
| `O6 (recursive_member_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | `O0 (recursive_member_A / op1)` |
| `O17 (recursive_member_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | `O11 (recursive_member_B / op1)` |
| `O35 (recursive_member_C / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | `O29 (recursive_member_C / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / recursive_member_A / G0 +0x20 / 4 bytes / operation recursive_member_A O2 / constant address / original guard C0 `true` | field #3 / recursive_external_support / G6 +0x20 / 4 bytes (delta +0x0, may; constant address; context C10: true) | recursive_external_support O1 -> recursive_member_A O3 | C5 / recursive_external_support / `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` |
| field #0 / local observation / recursive_member_A / G0 +0x20 / 4 bytes / operation recursive_member_A O2 / constant address / original guard C0 `true` | field #4 / recursive_member_C / G2 +0x20 / 4 bytes (delta +0x0, may; constant address; context C11: true) | recursive_member_C O3 -> recursive_member_A O3 | C6 / recursive_member_C / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` |
| field #1 / local observation / recursive_member_B / G1 +0x28 / 4 bytes / operation recursive_member_B O2 / constant address / original guard C1 `true` | field #5 / recursive_member_A / G0 +0x28 / 4 bytes (delta +0x0, may; constant address; context C12: true) | recursive_member_A O3 -> recursive_member_B O3 | C3 / recursive_member_A / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` |
| field #2 / local observation / recursive_member_C / G2 +0x30 / 4 bytes / operation recursive_member_C O2 / constant address / original guard C2 `true` | field #6 / recursive_member_B / G1 +0x30 / 4 bytes (delta +0x0, may; constant address; context C13: true) | recursive_member_B O3 -> recursive_member_C O3 | C4 / recursive_member_B / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` |
| field #4 / immediate parent #0 / recursive_member_C / G2 +0x20 / 4 bytes / operation recursive_member_A O2 / constant address / original guard C0 `true` | field #7 / recursive_member_B / G1 +0x20 / 4 bytes (delta +0x0, may; constant address; context C14: true) | recursive_member_B O3 -> recursive_member_C O3 | C4 / recursive_member_B / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` |
| field #5 / immediate parent #1 / recursive_member_A / G0 +0x28 / 4 bytes / operation recursive_member_B O2 / constant address / original guard C1 `true` | field #8 / recursive_external_support / G6 +0x28 / 4 bytes (delta +0x0, may; constant address; context C15: true) | recursive_external_support O1 -> recursive_member_A O3 | C5 / recursive_external_support / `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` |
| field #5 / immediate parent #1 / recursive_member_A / G0 +0x28 / 4 bytes / operation recursive_member_B O2 / constant address / original guard C1 `true` | field #9 / recursive_member_C / G2 +0x28 / 4 bytes (delta +0x0, may; constant address; context C16: true) | recursive_member_C O3 -> recursive_member_A O3 | C6 / recursive_member_C / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` |
| field #6 / immediate parent #2 / recursive_member_B / G1 +0x30 / 4 bytes / operation recursive_member_C O2 / constant address / original guard C2 `true` | field #10 / recursive_member_A / G0 +0x30 / 4 bytes (delta +0x0, may; constant address; context C17: true) | recursive_member_A O3 -> recursive_member_B O3 | C3 / recursive_member_A / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` |
| field #7 / immediate parent #4 / recursive_member_B / G1 +0x20 / 4 bytes / operation recursive_member_A O2 / constant address / original guard C0 `true` | — | recursive_member_A O3 -> recursive_member_B O3 | C3 / recursive_member_A / `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` |
| field #9 / immediate parent #5 / recursive_member_C / G2 +0x28 / 4 bytes / operation recursive_member_B O2 / constant address / original guard C1 `true` | — | recursive_member_B O3 -> recursive_member_C O3 | C4 / recursive_member_B / `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` |
| field #10 / immediate parent #6 / recursive_member_A / G0 +0x30 / 4 bytes / operation recursive_member_C O2 / constant address / original guard C2 `true` | field #11 / recursive_external_support / G6 +0x30 / 4 bytes (delta +0x0, may; constant address; context C18: true) | recursive_external_support O1 -> recursive_member_A O3 | C5 / recursive_external_support / `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` |
| field #10 / immediate parent #6 / recursive_member_A / G0 +0x30 / 4 bytes / operation recursive_member_C O2 / constant address / original guard C2 `true` | — | recursive_member_C O3 -> recursive_member_A O3 | C6 / recursive_member_C / `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O17 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O35 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O6 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F3 | O6 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C0 | recursive_member_A / F0 | `true` |
| C10 | C5 | recursive_external_support / F2 | `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` |
| C11 | C0 | recursive_member_A / F0 | `true` |
| C11 | C6 | recursive_member_C / F3 | `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` |
| C12 | C1 | recursive_member_B / F1 | `true` |
| C12 | C3 | recursive_member_A / F0 | `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` |
| C13 | C2 | recursive_member_C / F3 | `true` |
| C13 | C4 | recursive_member_B / F1 | `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` |
| C14 | C4 | recursive_member_B / F1 | `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` |
| C14 | C11 | function-neutral | `projected F3 AND(context#6, context#0)` |
| C15 | C5 | recursive_external_support / F2 | `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` |
| C15 | C12 | function-neutral | `projected F0 AND(context#3, context#1)` |
| C16 | C6 | recursive_member_C / F3 | `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` |
| C16 | C12 | function-neutral | `projected F0 AND(context#3, context#1)` |
| C17 | C3 | recursive_member_A / F0 | `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` |
| C17 | C13 | function-neutral | `projected F1 AND(context#4, context#2)` |
| C18 | C5 | recursive_external_support / F2 | `callsite(psm-function-sha256-v1-e6b1d5370fbf5375baadb9268fa6da8a6fab661084218bc45f661c4e6a0f49ad,op=2) && (true)` |
| C18 | C17 | function-neutral | `projected F0 AND(context#3, context#13)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O19["F1 / V5"]
  O25["F2 / V1"]
  O26["F2 / V2"]
  O33["F3 / V1"]
  O34["F3 / V2"]
  O35["F3 / V3"]
  O36["F3 / V4"]
  O37["F3 / V5"]
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O35 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O33
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O26 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O22| O25
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O33
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O33
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O34
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O34
  O6 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O17
  O6 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O17
  O17 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O13| O35
  O17 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O13| O35
  O25 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O23| O6
  O25 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O23| O6
  O35 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O31| O6
  O35 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O31| O6
  O26 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O22| O25
  O6 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O17
  O17 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O13| O35
  O25 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O23| O6
  O35 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O31| O6
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O35 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O33
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O4
  O6 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O4
  O17 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O15
  O17 -.->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c4 / boundary O11| O15
  O35 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O33
  O35 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c4 / boundary O29| O33
  O35 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c6 / boundary O29| O33
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O4
  O6 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O4
  O17 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O15
  O17 -.->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c4 / boundary O11| O15
  O35 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O33
  O35 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c4 / boundary O29| O33
  O35 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c6 / boundary O29| O33
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 2 | `true` | must | 30 |
| computed dependency | address calculation | O6 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O8 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O17 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O19 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O26 | [0,64) | O25 | [0,64) | - | `true` | must | 22 |
| computed dependency | address calculation | O35 | unspecified | O33 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O36 | unspecified | O33 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O37 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O33 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| call argument | call argument transfer | O6 | [0,64) | O17 | [0,64) | 3 | `true` | may | 2 |
| exact bits | call argument transfer | O6 | [0,64) | O17 | [0,64) | 3 | `true` | may | 2 |
| call argument | call argument transfer | O17 | [0,64) | O35 | [0,64) | 4 | `true` | may | 13 |
| exact bits | call argument transfer | O17 | [0,64) | O35 | [0,64) | 4 | `true` | may | 13 |
| call argument | call argument transfer | O25 | [0,64) | O6 | [0,64) | 5 | `true` | may | 23 |
| exact bits | call argument transfer | O25 | [0,64) | O6 | [0,64) | 5 | `true` | may | 23 |
| call argument | call argument transfer | O35 | [0,64) | O6 | [0,64) | 6 | `true` | may | 31 |
| exact bits | call argument transfer | O35 | [0,64) | O6 | [0,64) | 6 | `true` | may | 31 |
| same object | exact identity | O26 | [0,64) | O25 | [0,64) | - | `true` | must | 22 |
| same object | call argument transfer | O6 | [0,64) | O17 | [0,64) | 3 | `true` | may | 2 |
| same object | call argument transfer | O17 | [0,64) | O35 | [0,64) | 4 | `true` | may | 13 |
| same object | call argument transfer | O25 | [0,64) | O6 | [0,64) | 5 | `true` | may | 23 |
| same object | call argument transfer | O35 | [0,64) | O6 | [0,64) | 6 | `true` | may | 31 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 2 | `true` | must | 30 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 3 | `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 6 | `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | may | 0 |
| address expression / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 3 | `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | may | 11 |
| address expression / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 4 | `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | may | 11 |
| address expression / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 2 | `true` | must | 29 |
| address expression / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 4 | `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | may | 29 |
| address expression / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 6 | `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | may | 29 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 3 | `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 6 | `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | may | 0 |
| subobject / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 3 | `callsite(psm-function-sha256-v1-538bef47a17db6a080533b0f5950b80a958dbbe0c839a4392711fa97b48319b4,op=3) && (true)` | may | 11 |
| subobject / delta +40 bytes | address calculation | O17 | unspecified | O15 | unspecified | 4 | `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | may | 11 |
| subobject / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 2 | `true` | must | 29 |
| subobject / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 4 | `callsite(psm-function-sha256-v1-d3a84f9d1c49d27d14e534f18e6c3ea1977380925b464aa4618359f2a718c5e3,op=3) && (true)` | may | 29 |
| subobject / delta +48 bytes | address calculation | O35 | unspecified | O33 | unspecified | 6 | `callsite(psm-function-sha256-v1-fc3321c324bd40fd65cd0817ab0f2441a1855e10bdb229fa20a432cf0ba60d71,op=3) && (true)` | may | 29 |

## Independent machine oracle

### MUST

- The external COPY value reaches member A through a call-argument relation.
- The recursive component contains three independently grounded call transfers.

### MAY

- The field observations remain attached to their function-local receiver evidence.

### MUST NOT

- The recursive component's cyclic edges alone are treated as proof of the removed external source.

## Unresolved frontiers

No unresolved frontiers were returned.
