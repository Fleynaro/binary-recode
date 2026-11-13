# RegularTypeGraphTransitiveCycleSafeFieldProjection

Three functions form the recursive call cycle A -> B -> C -> A. Each reads a local marker and forwards the same receiver. A field observed in C must be visible in B and then A through two distinct callsite views, while the recursive SCC boundary prevents a third lap. The report keeps each view connected to the original machine LOAD and labels its immediate call provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `field-projection-recursive-cycle-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 12 / 21 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 47 / 9 / 45 / 0 |
| Source instructions / exact encodings / observed bytes | 12 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `projection_cycle_C` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `projection_cycle_A` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `projection_cycle_B` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `projection_cycle_C` at `ram:0x9d6000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `projection_cycle_A` at `ram:0x9d4000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `projection_cycle_B` at `ram:0x9d5000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function projection_cycle_A

Entry: `ram:0x9d4000`; graph revision: 1; operations: 4; values: 7.

### Independent source-model oracle

```c
void projection_cycle_A(Node *p) { read p->marker; projection_cycle_B(p); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d4000 | 0 | INT_ADD | unique:0x9d4100:8 | register:0x8:8, const:0x20:8 |
| ram:0x9d4001 | 0 | LOAD | unique:0x9d4108:4 | const:0x1:8, unique:0x9d4100:8 |
| ram:0x9d4002 | 0 | CALL | - | const:0x9d5000:8 |
| ram:0x9d4003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function projection_cycle_B

Entry: `ram:0x9d5000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
void projection_cycle_B(Node *p) { read p->marker; projection_cycle_C(p); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d5000 | 0 | INT_ADD | unique:0x9d5100:8 | register:0x8:8, const:0x20:8 |
| ram:0x9d5001 | 0 | LOAD | unique:0x9d5108:4 | const:0x1:8, unique:0x9d5100:8 |
| ram:0x9d5002 | 0 | CALL | - | const:0x9d6000:8 |
| ram:0x9d5003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function projection_cycle_C

Entry: `ram:0x9d6000`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void projection_cycle_C(Node *p) { read p->marker; projection_cycle_A(p); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d6000 | 0 | INT_ADD | unique:0x9d6100:8 | register:0x8:8, const:0x20:8 |
| ram:0x9d6001 | 0 | LOAD | unique:0x9d6108:4 | const:0x1:8, unique:0x9d6100:8 |
| ram:0x9d6002 | 0 | CALL | - | const:0x9d4000:8 |
| ram:0x9d6003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O3 / delta 0 |
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5 / original machine field #2 / source guard context C2 `true` via call O3 / actual O3 / delta 0 |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3 / original machine field #0 / source guard context C0 `true` via call O3 / actual O3 / delta 0 |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O3 / actual O3 / delta 0 |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O3 / actual O3 / delta 0 |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4 / original machine field #1 / source guard context C1 `true` via call O3 / actual O3 / delta 0 |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G2 | 1 | yes | +0x20/4B / R | F0, F1, F2, F3, F4, F5, F6, F7, F8 |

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
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (projection_cycle_C / op2)` |
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (projection_cycle_C / op2)` |
| `O4 (projection_cycle_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (projection_cycle_C / op2)` |
| `O4 (projection_cycle_C / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (projection_cycle_C / op2)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (projection_cycle_A / op2)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (projection_cycle_A / op2)` |
| `O15 (projection_cycle_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (projection_cycle_A / op2)` |
| `O15 (projection_cycle_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (projection_cycle_A / op2)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (projection_cycle_B / op2)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (projection_cycle_B / op2)` |
| `O26 (projection_cycle_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (projection_cycle_B / op2)` |
| `O26 (projection_cycle_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (projection_cycle_B / op2)` |
| `O4 (projection_cycle_C / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (projection_cycle_C / op2)` |
| `O9 (projection_cycle_C / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (projection_cycle_C / op3)` |
| `O15 (projection_cycle_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (projection_cycle_A / op2)` |
| `O20 (projection_cycle_A / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (projection_cycle_A / op3)` |
| `O26 (projection_cycle_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (projection_cycle_B / op2)` |
| `O31 (projection_cycle_B / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O24 (projection_cycle_B / op3)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | `O2 (projection_cycle_C / op3)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | `O24 (projection_cycle_B / op3)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | `O13 (projection_cycle_A / op3)` |
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | `O2 (projection_cycle_C / op3)` |
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | `O24 (projection_cycle_B / op3)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | `O13 (projection_cycle_A / op3)` |
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (projection_cycle_C / op2)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (projection_cycle_A / op2)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (projection_cycle_B / op2)` |
| `O15 (projection_cycle_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O12 (projection_cycle_A / op2)` |
| `O26 (projection_cycle_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O23 (projection_cycle_B / op2)` |
| `O4 (projection_cycle_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (projection_cycle_C / op2)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | `O24 (projection_cycle_B / op3)` |
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | `O2 (projection_cycle_C / op3)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | `O13 (projection_cycle_A / op3)` |
| `O4 (projection_cycle_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | `O0 (projection_cycle_C / op1)` |
| `O4 (projection_cycle_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | `O0 (projection_cycle_C / op1)` |
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | `O0 (projection_cycle_C / op1)` |
| `O15 (projection_cycle_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | `O11 (projection_cycle_A / op1)` |
| `O15 (projection_cycle_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | `O11 (projection_cycle_A / op1)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | `O11 (projection_cycle_A / op1)` |
| `O26 (projection_cycle_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | `O22 (projection_cycle_B / op1)` |
| `O26 (projection_cycle_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | `O22 (projection_cycle_B / op1)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | `O22 (projection_cycle_B / op1)` |
| `O6 (projection_cycle_C / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | `O0 (projection_cycle_C / op1)` |
| `O17 (projection_cycle_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | `O11 (projection_cycle_A / op1)` |
| `O28 (projection_cycle_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | `O22 (projection_cycle_B / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / projection_cycle_C / G0 +0x20 / 4 bytes / operation projection_cycle_C O2 / constant address / original guard C0 `true` | field #3 / projection_cycle_B / G2 +0x20 / 4 bytes (delta +0x0, may; constant address; context C9: true) | projection_cycle_B O3 -> projection_cycle_C O3 | C5 / projection_cycle_B / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` |
| field #1 / local observation / projection_cycle_A / G1 +0x20 / 4 bytes / operation projection_cycle_A O2 / constant address / original guard C1 `true` | field #4 / projection_cycle_C / G0 +0x20 / 4 bytes (delta +0x0, may; constant address; context C10: true) | projection_cycle_C O3 -> projection_cycle_A O3 | C3 / projection_cycle_C / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` |
| field #2 / local observation / projection_cycle_B / G2 +0x20 / 4 bytes / operation projection_cycle_B O2 / constant address / original guard C2 `true` | field #5 / projection_cycle_A / G1 +0x20 / 4 bytes (delta +0x0, may; constant address; context C11: true) | projection_cycle_A O3 -> projection_cycle_B O3 | C4 / projection_cycle_A / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` |
| field #3 / immediate parent #0 / projection_cycle_B / G2 +0x20 / 4 bytes / operation projection_cycle_C O2 / constant address / original guard C0 `true` | field #6 / projection_cycle_A / G1 +0x20 / 4 bytes (delta +0x0, may; constant address; context C12: true) | projection_cycle_A O3 -> projection_cycle_B O3 | C4 / projection_cycle_A / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` |
| field #4 / immediate parent #1 / projection_cycle_C / G0 +0x20 / 4 bytes / operation projection_cycle_A O2 / constant address / original guard C1 `true` | field #7 / projection_cycle_B / G2 +0x20 / 4 bytes (delta +0x0, may; constant address; context C13: true) | projection_cycle_B O3 -> projection_cycle_C O3 | C5 / projection_cycle_B / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` |
| field #5 / immediate parent #2 / projection_cycle_A / G1 +0x20 / 4 bytes / operation projection_cycle_B O2 / constant address / original guard C2 `true` | field #8 / projection_cycle_C / G0 +0x20 / 4 bytes (delta +0x0, may; constant address; context C14: true) | projection_cycle_C O3 -> projection_cycle_A O3 | C3 / projection_cycle_C / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` |
| field #6 / immediate parent #3 / projection_cycle_A / G1 +0x20 / 4 bytes / operation projection_cycle_C O2 / constant address / original guard C0 `true` | — | projection_cycle_C O3 -> projection_cycle_A O3 | C3 / projection_cycle_C / `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` |
| field #7 / immediate parent #4 / projection_cycle_B / G2 +0x20 / 4 bytes / operation projection_cycle_A O2 / constant address / original guard C1 `true` | — | projection_cycle_A O3 -> projection_cycle_B O3 | C4 / projection_cycle_A / `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` |
| field #8 / immediate parent #5 / projection_cycle_C / G0 +0x20 / 4 bytes / operation projection_cycle_B O2 / constant address / original guard C2 `true` | — | projection_cycle_B O3 -> projection_cycle_C O3 | C5 / projection_cycle_B / `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O17 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O28 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O6 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C0 | projection_cycle_C / F0 | `true` |
| C9 | C5 | projection_cycle_B / F2 | `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` |
| C10 | C1 | projection_cycle_A / F1 | `true` |
| C10 | C3 | projection_cycle_C / F0 | `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` |
| C11 | C2 | projection_cycle_B / F2 | `true` |
| C11 | C4 | projection_cycle_A / F1 | `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` |
| C12 | C4 | projection_cycle_A / F1 | `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` |
| C12 | C9 | function-neutral | `projected F2 AND(context#5, context#0)` |
| C13 | C5 | projection_cycle_B / F2 | `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` |
| C13 | C10 | function-neutral | `projected F0 AND(context#3, context#1)` |
| C14 | C3 | projection_cycle_C / F0 | `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` |
| C14 | C11 | function-neutral | `projected F1 AND(context#4, context#2)` |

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
  O26["F2 / V1"]
  O27["F2 / V2"]
  O28["F2 / V3"]
  O29["F2 / V4"]
  O30["F2 / V5"]
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O26
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O6 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O17
  O6 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O17
  O17 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O13| O28
  O17 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O13| O28
  O28 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O24| O6
  O28 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O24| O6
  O6 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O2| O17
  O17 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O13| O28
  O28 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O24| O6
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O26
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O4
  O6 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O4
  O17 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O15
  O17 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O11| O15
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O26
  O28 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O22| O26
  O28 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O22| O26
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O4
  O6 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O4
  O17 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O15
  O17 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O11| O15
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O26
  O28 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O22| O26
  O28 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O22| O26
  O5 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O16
  O5 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O27
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 2 | `true` | must | 23 |
| computed dependency | address calculation | O6 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O8 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O17 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O19 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O28 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O29 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O30 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| call argument | call argument transfer | O6 | [0,64) | O17 | [0,64) | 3 | `true` | may | 2 |
| exact bits | call argument transfer | O6 | [0,64) | O17 | [0,64) | 3 | `true` | may | 2 |
| call argument | call argument transfer | O17 | [0,64) | O28 | [0,64) | 4 | `true` | may | 13 |
| exact bits | call argument transfer | O17 | [0,64) | O28 | [0,64) | 4 | `true` | may | 13 |
| call argument | call argument transfer | O28 | [0,64) | O6 | [0,64) | 5 | `true` | may | 24 |
| exact bits | call argument transfer | O28 | [0,64) | O6 | [0,64) | 5 | `true` | may | 24 |
| same object | call argument transfer | O6 | [0,64) | O17 | [0,64) | 3 | `true` | may | 2 |
| same object | call argument transfer | O17 | [0,64) | O28 | [0,64) | 4 | `true` | may | 13 |
| same object | call argument transfer | O28 | [0,64) | O6 | [0,64) | 5 | `true` | may | 24 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 5 | `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | may | 11 |
| address expression / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 4 | `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | may | 11 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 4 | `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | may | 22 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 5 | `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | may | 22 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 5 | `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 3 | `callsite(psm-function-sha256-v1-1f5a4a4b0f680a132a14c434181cd2e1d69f29ce3d18b4887d1e53e048b08c96,op=3) && (true)` | may | 11 |
| subobject / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 4 | `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | may | 11 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 4 | `callsite(psm-function-sha256-v1-aba548b0c03b08b2d7d4d697c3a2a52a6335cca83a783211b684552a882aa6cc,op=3) && (true)` | may | 22 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O26 | unspecified | 5 | `callsite(psm-function-sha256-v1-c1137e4e08998bed1971945184e2942d00b71278301f5053acc5dbaf0c26885d,op=3) && (true)` | may | 22 |
| compatible type | unspecified | O5 | unspecified | O16 | unspecified | - | `true` | may | - |
| compatible type | unspecified | O5 | unspecified | O27 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- Function C's original marker LOAD is projected through B into A with one provenance link per callsite.
- All caller views retain the original C operation, object-relative offset, and weakest route certainty.
- Snapshot serialization preserves the complete ordered chain and reload validates every call boundary.
- The regular type graph resolves the outer view to the root machine operation and preserves its original context when present.

### MAY

- Projected field rows are contextual views; they do not fabricate additional machine LOAD operations.

### MUST NOT

- Do not conjoin independent function-local guard predicates or circulate contextual rows around a call SCC.

## Unresolved frontiers

No unresolved frontiers were returned.
