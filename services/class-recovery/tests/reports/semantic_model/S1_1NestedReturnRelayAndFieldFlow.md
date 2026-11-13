# S1_1NestedReturnRelayAndFieldFlow

One RCX object is read, returned through two call-only relay functions, written by the top caller, and read again by the user. The report exposes matched call/return movement and keeps the three field access provenance sites separate.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-s1-1-return-relay-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 14 / 23 |
| Symbolic implicit-entry ports | 3 |
| Memory accesses / transparent queries | 3 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 2 |
| Relations / fields / type uses / frontiers | 47 / 6 / 52 / 1 |
| Source instructions / exact encodings / observed bytes | 14 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fx_relay_leaf` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `fx_relay_user` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `fx_relay_top` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `fx_relay_middle` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fx_relay_leaf` at `ram:0x851300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fx_relay_user` at `ram:0x851000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fx_relay_top` at `ram:0x851100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fx_relay_middle` at `ram:0x851200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function fx_relay_leaf

Entry: `ram:0x851300`; graph revision: 1; operations: 4; values: 7.

### Independent source-model oracle

```c
struct fx_RelayThing { unsigned long long id; unsigned int flags; unsigned int padding; unsigned long long energy; unsigned long long last_tick; };
fx_RelayThing *fx_relay_leaf(fx_RelayThing *p) { observe64(read64((addr)p + 0x10)); return p; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851300 | 0 | INT_ADD | unique:0x851400:8 | register:0x8:8, const:0x10:8 |
| ram:0x851301 | 0 | LOAD | unique:0x851408:8 | const:0x1:8, unique:0x851400:8 |
| ram:0x851302 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x851303 | 0 | RETURN | - | const:0x0:8 |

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

## Function fx_relay_middle

Entry: `ram:0x851200`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
fx_RelayThing *fx_relay_middle(fx_RelayThing *p) { return fx_relay_leaf(p); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851200 | 0 | CALL | - | const:0x851300:8 |
| ram:0x851201 | 0 | RETURN | - | const:0x0:8 |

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

## Function fx_relay_top

Entry: `ram:0x851100`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
fx_RelayThing *fx_relay_top(fx_RelayThing *p) { fx_RelayThing *r = fx_relay_middle(p); write64((addr)r + 0x18, 0x777); return r; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851100 | 0 | CALL | - | const:0x851200:8 |
| ram:0x851101 | 0 | INT_ADD | unique:0x851200:8 | register:0x0:8, const:0x18:8 |
| ram:0x851102 | 0 | STORE | - | const:0x1:8, unique:0x851200:8, const:0x777:8 |
| ram:0x851103 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | write | 24 | yes |

## Function fx_relay_user

Entry: `ram:0x851000`; graph revision: 4; operations: 4; values: 7.

### Independent source-model oracle

```c
void fx_relay_user(fx_RelayThing *p) { fx_RelayThing *q = fx_relay_top(p); observe32(read32((addr)q + 0x08)); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x851000 | 0 | CALL | - | const:0x851100:8 |
| ram:0x851001 | 0 | INT_ADD | unique:0x851100:8 | register:0x0:8, const:0x8:8 |
| ram:0x851002 | 0 | LOAD | unique:0x851108:4 | const:0x1:8, unique:0x851100:8 |
| ram:0x851003 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / unconditional| B_F3_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 8 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O6 (F0/V3), O7 (F0/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O6, O7 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 24 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G7 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3 / original machine field #0 / source guard context C0 `true` via call O1 / actual O9223372036854775845 / delta 0 |
| G8 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4 / original machine field #0 / source guard context C0 `true` via call O1 / actual O9223372036854775846 / delta 0 |
| G9 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O1 / actual O9223372036854775847 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G7, G8, G9 | 1 | yes | +0x10/8B / R | F0, F3, F4, F5 |
| S1 | G1 | 1 | yes | +0x8/4B / R | F1 |
| S2 | G2 | 1 | yes | +0x18/8B / W | F2 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_relay_leaf / op2)` |
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_relay_leaf / op2)` |
| `O4 (fx_relay_leaf / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_relay_leaf / op2)` |
| `O4 (fx_relay_leaf / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_relay_leaf / op2)` |
| `O15 (fx_relay_user / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (fx_relay_user / op3)` |
| `O15 (fx_relay_user / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (fx_relay_user / op3)` |
| `O16 (fx_relay_user / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (fx_relay_user / op3)` |
| `O16 (fx_relay_user / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O13 (fx_relay_user / op3)` |
| `O26 (fx_relay_top / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (fx_relay_top / op3)` |
| `O26 (fx_relay_top / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (fx_relay_top / op3)` |
| `O27 (fx_relay_top / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (fx_relay_top / op3)` |
| `O27 (fx_relay_top / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (fx_relay_top / op3)` |
| `O4 (fx_relay_leaf / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_relay_leaf / op2)` |
| `O16 (fx_relay_user / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (fx_relay_user / op3)` |
| `O18 (fx_relay_user / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O11 (fx_relay_user / op1)` |
| `O27 (fx_relay_top / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O24 (fx_relay_top / op3)` |
| `O28 (fx_relay_top / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O22 (fx_relay_top / op1)` |
| `O35 (fx_relay_middle / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O33 (fx_relay_middle / op1)` |
| `O6 (fx_relay_leaf / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (fx_relay_leaf / op3)` |
| `O39 (fx_relay_middle / V9223372036854775847)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-c2f6d21c7dc9f17e6e1ea5212ea854fa158f32af0d118857adf0ad98ff30faa6,op=1) && (true)` | `O33 (fx_relay_middle / op1)` |
| `O6 (fx_relay_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O11 (fx_relay_user / op1)` |
| `O6 (fx_relay_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O22 (fx_relay_top / op1)` |
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_relay_leaf / op2)` |
| `O15 (fx_relay_user / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O13 (fx_relay_user / op3)` |
| `O26 (fx_relay_top / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O24 (fx_relay_top / op3)` |
| `O15 (fx_relay_user / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O11 (fx_relay_user / op1)` |
| `O26 (fx_relay_top / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O22 (fx_relay_top / op1)` |
| `O37 (fx_relay_top / V9223372036854775845)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && (true)` | `O22 (fx_relay_top / op1)` |
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O2 (fx_relay_leaf / op3)` |
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O2 (fx_relay_leaf / op3)` |
| `O39 (fx_relay_middle / V9223372036854775847)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-c2f6d21c7dc9f17e6e1ea5212ea854fa158f32af0d118857adf0ad98ff30faa6,op=1) && (true)` | `O33 (fx_relay_middle / op1)` |
| `O6 (fx_relay_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O11 (fx_relay_user / op1)` |
| `O6 (fx_relay_leaf / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O22 (fx_relay_top / op1)` |
| `O16 (fx_relay_user / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O13 (fx_relay_user / op3)` |
| `O27 (fx_relay_top / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O24 (fx_relay_top / op3)` |
| `O38 (fx_relay_user / V9223372036854775846)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && (true)` | `O11 (fx_relay_user / op1)` |
| `O37 (fx_relay_top / V9223372036854775845)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && (true)` | `O22 (fx_relay_top / op1)` |
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O2 (fx_relay_leaf / op3)` |
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O2 (fx_relay_leaf / op3)` |
| `O38 (fx_relay_user / V9223372036854775846)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && (true)` | `O11 (fx_relay_user / op1)` |
| `O39 (fx_relay_middle / V9223372036854775847)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C7 / `callsite(psm-function-sha256-v1-c2f6d21c7dc9f17e6e1ea5212ea854fa158f32af0d118857adf0ad98ff30faa6,op=1) && (true)` | `O33 (fx_relay_middle / op1)` |
| `O37 (fx_relay_top / V9223372036854775845)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && (true)` | `O22 (fx_relay_top / op1)` |
| `O38 (fx_relay_user / V9223372036854775846)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && (true)` | `O11 (fx_relay_user / op1)` |
| `O4 (fx_relay_leaf / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O0 (fx_relay_leaf / op1)` |
| `O4 (fx_relay_leaf / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O0 (fx_relay_leaf / op1)` |
| `O16 (fx_relay_user / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O12 (fx_relay_user / op2)` |
| `O15 (fx_relay_user / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O12 (fx_relay_user / op2)` |
| `O27 (fx_relay_top / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O23 (fx_relay_top / op2)` |
| `O26 (fx_relay_top / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O23 (fx_relay_top / op2)` |
| `O7 (fx_relay_leaf / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O0 (fx_relay_leaf / op1)` |
| `O15 (fx_relay_user / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | `O12 (fx_relay_user / op2)` |
| `O26 (fx_relay_top / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | `O23 (fx_relay_top / op2)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / fx_relay_leaf / G0 +0x10 / 8 bytes / operation fx_relay_leaf O2 / constant address / original guard C0 `true` | field #3 / fx_relay_middle / G9 +0x10 / 8 bytes (delta +0x0, may; constant address; context C11: true) | fx_relay_middle O9223372036854775847 -> fx_relay_leaf O4 | C7 / fx_relay_middle / `callsite(psm-function-sha256-v1-c2f6d21c7dc9f17e6e1ea5212ea854fa158f32af0d118857adf0ad98ff30faa6,op=1) && (true)` |
| field #1 / local observation / fx_relay_user / G1 +0x8 / 4 bytes / operation fx_relay_user O3 / constant address / original guard C1 `true` | — | fx_relay_leaf O3 -> fx_relay_user O1 | C4 / fx_relay_user / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` |
| field #2 / local observation / fx_relay_top / G2 +0x18 / 8 bytes / operation fx_relay_top O3 / constant address / original guard C2 `true` | — | fx_relay_leaf O3 -> fx_relay_top O1 | C6 / fx_relay_top / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` |
| field #3 / immediate parent #0 / fx_relay_middle / G9 +0x10 / 8 bytes / operation fx_relay_leaf O2 / constant address / original guard C0 `true` | field #4 / fx_relay_top / G7 +0x10 / 8 bytes (delta +0x0, may; constant address; context C12: true) | fx_relay_top O9223372036854775845 -> fx_relay_middle O9223372036854775847 | C5 / fx_relay_top / `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && (true)` |
| field #4 / immediate parent #3 / fx_relay_top / G7 +0x10 / 8 bytes / operation fx_relay_leaf O2 / constant address / original guard C0 `true` | field #5 / fx_relay_user / G8 +0x10 / 8 bytes (delta +0x0, may; constant address; context C13: true) | fx_relay_user O9223372036854775846 -> fx_relay_top O9223372036854775845 | C3 / fx_relay_user / `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O37 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O15 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O39 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F2 | O26 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F3 | O7 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C11 | C0 | fx_relay_leaf / F0 | `true` |
| C11 | C7 | fx_relay_middle / F3 | `callsite(psm-function-sha256-v1-c2f6d21c7dc9f17e6e1ea5212ea854fa158f32af0d118857adf0ad98ff30faa6,op=1) && (true)` |
| C12 | C5 | fx_relay_top / F2 | `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && (true)` |
| C12 | C11 | function-neutral | `projected F3 AND(context#7, context#0)` |
| C13 | C3 | fx_relay_user / F1 | `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && (true)` |
| C13 | C12 | function-neutral | `projected F2 AND(context#5, context#11)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O37 | F2 | `register:0x8:8` |
| O38 | F1 | `register:0x8:8` |
| O39 | F3 | `register:0x8:8` |
```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O9["F0 / V6"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O19["F1 / V5"]
  O20["F1 / V6"]
  O26["F2 / V1"]
  O27["F2 / V2"]
  O29["F2 / V4"]
  O37["F2 / implicit input register:0x8:8"]
  O38["F1 / implicit input register:0x8:8"]
  O39["F3 / implicit input register:0x8:8"]
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O16
  O26 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O27
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O7 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O16
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O16
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O17
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O27
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O27
  O38 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O11| O37
  O38 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O11| O37
  O6 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O11| O15
  O6 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O11| O15
  O37 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O22| O39
  O37 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O22| O39
  O6 -.->|call return / call return transfer / 0..64 to 0..64 / c6 / boundary O22| O26
  O6 -.->|exact bits / call return transfer / 0..64 to 0..64 / c6 / boundary O22| O26
  O39 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O33| O7
  O39 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O33| O7
  O7 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O38 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O11| O37
  O6 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O11| O15
  O37 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O22| O39
  O6 -.->|same object / call return transfer / 0..64 to 0..64 / c6 / boundary O22| O26
  O39 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O33| O7
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O16
  O26 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O27
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O7 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O4
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O16
  O15 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O12| O16
  O26 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O27
  O26 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c6 / boundary O23| O27
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O7 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O7 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O4
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O16
  O15 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O12| O16
  O26 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O27
  O26 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c6 / boundary O23| O27
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `true` | must | 13 |
| address expression / delta +24 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 24 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O7 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| computed dependency | address calculation | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O19 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O20 | unspecified | O17 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O26 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O29 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| call argument | call argument transfer | O38 | [0,64) | O37 | [0,64) | 3 | `true` | may | 11 |
| exact bits | call argument transfer | O38 | [0,64) | O37 | [0,64) | 3 | `true` | may | 11 |
| call return | call return transfer | O6 | [0,64) | O15 | [0,64) | 4 | `(target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | may | 11 |
| exact bits | call return transfer | O6 | [0,64) | O15 | [0,64) | 4 | `(target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | may | 11 |
| call argument | call argument transfer | O37 | [0,64) | O39 | [0,64) | 5 | `true` | may | 22 |
| exact bits | call argument transfer | O37 | [0,64) | O39 | [0,64) | 5 | `true` | may | 22 |
| call return | call return transfer | O6 | [0,64) | O26 | [0,64) | 6 | `(target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))` | may | 22 |
| exact bits | call return transfer | O6 | [0,64) | O26 | [0,64) | 6 | `(target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))` | may | 22 |
| call argument | call argument transfer | O39 | [0,64) | O7 | [0,64) | 7 | `true` | may | 33 |
| exact bits | call argument transfer | O39 | [0,64) | O7 | [0,64) | 7 | `true` | may | 33 |
| same object | exact identity | O7 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| same object | call argument transfer | O38 | [0,64) | O37 | [0,64) | 3 | `true` | may | 11 |
| same object | call return transfer | O6 | [0,64) | O15 | [0,64) | 4 | `(target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | may | 11 |
| same object | call argument transfer | O37 | [0,64) | O39 | [0,64) | 5 | `true` | may | 22 |
| same object | call return transfer | O6 | [0,64) | O26 | [0,64) | 6 | `(target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))` | may | 22 |
| same object | call argument transfer | O39 | [0,64) | O7 | [0,64) | 7 | `true` | may | 33 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `true` | must | 13 |
| subobject / delta +24 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 24 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | may | 0 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 6 | `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | may | 0 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O16 | unspecified | 4 | `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | may | 12 |
| address expression / delta +24 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +24 bytes | address calculation | O26 | unspecified | O27 | unspecified | 6 | `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | may | 23 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | may | 0 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O4 | unspecified | 6 | `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | may | 0 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O16 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O16 | unspecified | 4 | `callsite(psm-function-sha256-v1-64b2aa7cd68fb6ec75333edc64e0945ee862c34559cf6ea2edbffffb22fb790f,op=1) && ((target(fx_relay_top@ram:8720640) && (target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152))))` | may | 12 |
| subobject / delta +24 bytes | address calculation | O26 | unspecified | O27 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +24 bytes | address calculation | O26 | unspecified | O27 | unspecified | 6 | `callsite(psm-function-sha256-v1-b650373be81344a34c162a08c7744681784eef61f7e3cd719f93e9841251a3ac,op=1) && ((target(fx_relay_middle@ram:8720896) && target(fx_relay_leaf@ram:8721152)))` | may | 23 |

## Independent machine oracle

### MUST

- The same candidate object views connect the leaf read at +0x10, top write at +0x18, and user read at +0x08 through the matched nested RAX returns.
- Each access keeps its own context-qualified owner group and distinct operation provenance.
- Transit functions have no RAX self-copy; call-output resolution carries their nested callee result.

### MAY

- The owner is a pointer-based aggregate candidate; source-language class identity remains an interpretation.

### MUST NOT

- RETURN's control-address operand is not used as a returned object value.
- The three access sites are not collapsed into one observation.

## Unresolved frontiers

- **unknown_call_or_memory_history** at `fx_relay_user/O3` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
