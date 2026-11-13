# S3_1TargetMutationEpoch3_T3_ActionBAndCOpen

S3.1 stage T3_ActionBAndCOpen: T3 removes action_A and adds action_C; its call binding and write/read body evidence replace A's target support, but the open remainder prevents a must-current tag. The four canonical local graphs and their revisions are fixed; only the immutable analysis target overlay changes between fresh model generations.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s3-1-target-mutation-epochs-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 22 / 35 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 7 / 4 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 74 / 10 / 93 / 7 |
| Source instructions / exact encodings / observed bytes | 22 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fx_action_A` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `fx_action_C` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `fx_dynamic_action_dispatch` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `fx_action_B` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fx_action_A` at `ram:0xe31100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fx_action_C` at `ram:0xe31300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fx_dynamic_action_dispatch` at `ram:0xe31000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s3-1-dispatcher-x64-effects-v1; established: yes; return address: unknown B; stack pointer: unknown; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `fx_action_B` at `ram:0xe31200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O8 | fx_action_C, fx_action_B | `ram:0xe31200`, `ram:0xe31300` | 0 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O8"])
  STATIC_TARGET_0_0(["ram:0xe31200"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_TARGET_0_1(["ram:0xe31300"])
  STATIC_TARGET_0_1 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function fx_dynamic_action_dispatch

Entry: `ram:0xe31000`; graph revision: 1; operations: 11; values: 14.

### Independent source-model oracle

```c
struct fx_ActionCtx { unsigned long long id; unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void fx_dynamic_action_dispatch(fx_ActionCtx *p, void (*fn)(fx_ActionCtx *)) {
    ActionCtx *saved_p = p;
    saved_p->kind = 3;
    if (saved_p->kind == 3) {
        fn(p); // One static CALLIND; targets change only in the query-local overlay.
        observe64(saved_p->id);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31000 | 0 | COPY | register:0x38:8 | register:0x8:8 |
| ram:0xe31001 | 0 | INT_ADD | unique:0xe31100:8 | register:0x38:8, const:0x8:8 |
| ram:0xe31002 | 0 | STORE | - | const:0x1:8, unique:0xe31100:8, const:0x3:4 |
| ram:0xe31003 | 0 | LOAD | unique:0xe31120:4 | const:0x1:8, unique:0xe31100:8 |
| ram:0xe31004 | 0 | INT_EQUAL | unique:0xe31128:1 | unique:0xe31120:4, const:0x3:4 |
| ram:0xe31005 | 0 | CBRANCH | - | const:0xe31007:8, unique:0xe31128:1 |
| ram:0xe31006 | 0 | RETURN | - | const:0x0:8 |
| ram:0xe31007 | 0 | CALLIND | - | register:0x10:8 |
| ram:0xe31008 | 0 | INT_ADD | unique:0xe31108:8 | register:0x38:8, const:0x0:8 |
| ram:0xe31009 | 0 | LOAD | unique:0xe31118:8 | const:0x1:8, unique:0xe31108:8 |
| ram:0xe3100a | 0 | RETURN | - | const:0x0:8 |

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
  B_F0_3 -->|e4 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v4[unique:14881056:4] == const:3:4` | no |
| 3 | 1 | 2 | `value:v4[unique:14881056:4] != const:3:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | write | 8 | no |
| 2 | 4 | 4 bytes | read | 8 | no |
| 3 | 10 | 8 bytes | read | 0 | yes |

## Function fx_action_A

Entry: `ram:0xe31100`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void fx_action_A(fx_ActionCtx *p) { observe64(p->a); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31100 | 0 | INT_ADD | unique:0xe31200:8 | register:0x8:8, const:0x10:8 |
| ram:0xe31101 | 0 | LOAD | unique:0xe31208:8 | const:0x1:8, unique:0xe31200:8 |
| ram:0xe31102 | 0 | RETURN | - | const:0x0:8 |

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

## Function fx_action_B

Entry: `ram:0xe31200`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void fx_action_B(fx_ActionCtx *p) { observe64(p->b); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31200 | 0 | INT_ADD | unique:0xe31300:8 | register:0x8:8, const:0x18:8 |
| ram:0xe31201 | 0 | LOAD | unique:0xe31308:8 | const:0x1:8, unique:0xe31300:8 |
| ram:0xe31202 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 24 | no |

## Function fx_action_C

Entry: `ram:0xe31300`; graph revision: 4; operations: 5; values: 9.

### Independent source-model oracle

```c
void fx_action_C(fx_ActionCtx *p) { p->kind = 3; observe64(p->a); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe31300 | 0 | INT_ADD | unique:0xe31410:8 | register:0x8:8, const:0x8:8 |
| ram:0xe31301 | 0 | STORE | - | const:0x1:8, unique:0xe31410:8, const:0x3:4 |
| ram:0xe31302 | 0 | INT_ADD | unique:0xe31400:8 | register:0x8:8, const:0x10:8 |
| ram:0xe31303 | 0 | LOAD | unique:0xe31408:8 | const:0x1:8, unique:0xe31400:8 |
| ram:0xe31304 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 8 | no |
| 2 | 4 | 8 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O35 (F2/V2), O41 (F2/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O35, O41 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `value:v4[unique:14881056:4] == const:3:4` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O8 / actual O8 / delta 0 |
| G2 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v4[unique:14881056:4] == const:3:4` | may | prior row #2 / original machine field #2 / source guard context C1 `true` via call O8 / actual O8 / delta 0 |
| G2 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `value:v4[unique:14881056:4] == const:3:4` | may | prior row #6 / original machine field #6 / source guard context C4 `true` via call O8 / actual O8 / delta 0 |
| G3 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v4[unique:slot1:4] == const:3:4)` | must | machine observation |
| G4 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/8B / R | F0 |
| S1 | G1 | 2 | yes | +0x8/4B / W<br>+0x10/8B / R | F1, F2 |
| S2 | G2 | 3 | yes | +0x8/4B / RW / integer<br>+0x10/8B / R<br>+0x18/8B / R | F3, F4, F7, F8, F9 |
| S3 | G3 | 1 | yes | +0x0/8B / R | F5 |
| S4 | G4 | 1 | yes | +0x18/8B / R | F6 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G3 | +0x8 / 4 bytes | `O32 (fx_dynamic_action_dispatch / op10)` | partial alternatives | `O25 (fx_dynamic_action_dispatch / op3)` = `O44 (fx_dynamic_action_dispatch / V11)` / contexts C2 (`0x3`) / may / guard `((true && value:v4[unique:slot1:4] == const:3:4) && (target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))`<br>`O10 (fx_action_C / op2)` = `O20 (fx_action_C / V7)` / contexts C1 (`0x3`) / may / guard `((true && value:v4[unique:slot1:4] == const:3:4) && (target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | C17 / `(true && value:v4[unique:slot1:4] == const:3:4)` | no |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O32 (fx_dynamic_action_dispatch / op10)` | `O25 (fx_dynamic_action_dispatch / op3)` | `O30 (fx_dynamic_action_dispatch / op8)` | `(true && value:v4[unique:slot1:4] == const:3:4)` | C20 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (true)` | - | no exact call-argument binding | no | no |
| `O32 (fx_dynamic_action_dispatch / op10)` | `O10 (fx_action_C / op2)` | `O30 (fx_dynamic_action_dispatch / op8)` | `(true && value:v4[unique:slot1:4] == const:3:4)` | C20 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (true)` | - | memory base `register:0x38:8` +0x8 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R34: `O41 (fx_dynamic_action_dispatch / V8)` &rarr; `O17 (fx_action_C / V4)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O5 (fx_action_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_action_A / op2)` |
| `O5 (fx_action_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_action_A / op2)` |
| `O3 (fx_action_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_action_A / op2)` |
| `O3 (fx_action_A / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_action_A / op2)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (fx_action_C / op2)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (fx_action_C / op2)` |
| `O14 (fx_action_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (fx_action_C / op2)` |
| `O14 (fx_action_C / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (fx_action_C / op2)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (fx_action_C / op4)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (fx_action_C / op4)` |
| `O15 (fx_action_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (fx_action_C / op4)` |
| `O15 (fx_action_C / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (fx_action_C / op4)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O26 (fx_dynamic_action_dispatch / op4)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O26 (fx_dynamic_action_dispatch / op4)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O26 (fx_dynamic_action_dispatch / op4)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O26 (fx_dynamic_action_dispatch / op4)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O32 (fx_dynamic_action_dispatch / op10)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O32 (fx_dynamic_action_dispatch / op10)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O32 (fx_dynamic_action_dispatch / op10)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O32 (fx_dynamic_action_dispatch / op10)` |
| `O53 (fx_action_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O49 (fx_action_B / op2)` |
| `O53 (fx_action_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O49 (fx_action_B / op2)` |
| `O51 (fx_action_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O49 (fx_action_B / op2)` |
| `O51 (fx_action_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O49 (fx_action_B / op2)` |
| `O38 (fx_dynamic_action_dispatch / V5)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O27 (fx_dynamic_action_dispatch / op5)` |
| `O37 (fx_dynamic_action_dispatch / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O27 (fx_dynamic_action_dispatch / op5)` |
| `O38 (fx_dynamic_action_dispatch / V5)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O28 (fx_dynamic_action_dispatch / op6)` |
| `O3 (fx_action_A / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_action_A / op2)` |
| `O14 (fx_action_C / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (fx_action_C / op2)` |
| `O15 (fx_action_C / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (fx_action_C / op4)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O26 (fx_dynamic_action_dispatch / op4)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O32 (fx_dynamic_action_dispatch / op10)` |
| `O47 (fx_dynamic_action_dispatch / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O51 (fx_action_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O49 (fx_action_B / op2)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O53 (fx_action_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O5 (fx_action_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_action_A / op2)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (fx_action_C / op2)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (fx_action_C / op4)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O25 (fx_dynamic_action_dispatch / op3)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O32 (fx_dynamic_action_dispatch / op10)` |
| `O53 (fx_action_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O49 (fx_action_B / op2)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O51 (fx_action_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `true` | `O49 (fx_action_B / op2)` |
| `O14 (fx_action_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O10 (fx_action_C / op2)` |
| `O15 (fx_action_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O12 (fx_action_C / op4)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O30 (fx_dynamic_action_dispatch / op8)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O32 (fx_dynamic_action_dispatch / op10)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O14 (fx_action_C / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O9 (fx_action_C / op1)` |
| `O15 (fx_action_C / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O11 (fx_action_C / op3)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O9 (fx_action_C / op1)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C14 / `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C15 / `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C14 / `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C15 / `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O51 (fx_action_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O48 (fx_action_B / op1)` |
| `O53 (fx_action_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O48 (fx_action_B / op1)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O9 (fx_action_C / op1)` |
| `O17 (fx_action_C / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O11 (fx_action_C / op3)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O24 (fx_dynamic_action_dispatch / op2)` |
| `O35 (fx_dynamic_action_dispatch / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O24 (fx_dynamic_action_dispatch / op2)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C14 / `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O34 (fx_dynamic_action_dispatch / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C15 / `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O53 (fx_action_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | `O48 (fx_action_B / op1)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O24 (fx_dynamic_action_dispatch / op2)` |
| `O36 (fx_dynamic_action_dispatch / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O24 (fx_dynamic_action_dispatch / op2)` |
| `O39 (fx_dynamic_action_dispatch / V6)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `(true && value:v4[unique:slot1:4] == const:3:4)` | `O31 (fx_dynamic_action_dispatch / op9)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | `O23 (fx_dynamic_action_dispatch / op1)` |
| `O41 (fx_dynamic_action_dispatch / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C7 / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | `O23 (fx_dynamic_action_dispatch / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / fx_action_C / G1 +0x8 / 4 bytes / operation fx_action_C O2 / constant address / original guard C1 `true` | field #7 / fx_dynamic_action_dispatch / G2 +0x8 / 4 bytes (delta +0x0, may; constant address; context C18: value:v4[unique:14881056:4] == const:3:4) | fx_dynamic_action_dispatch O8 -> fx_action_C O4 | C5 / fx_dynamic_action_dispatch / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` |
| field #2 / local observation / fx_action_C / G1 +0x10 / 8 bytes / operation fx_action_C O4 / constant address / original guard C1 `true` | field #8 / fx_dynamic_action_dispatch / G2 +0x10 / 8 bytes (delta +0x0, may; constant address; context C18: value:v4[unique:14881056:4] == const:3:4) | fx_dynamic_action_dispatch O8 -> fx_action_C O4 | C5 / fx_dynamic_action_dispatch / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` |
| field #5 / local observation / fx_dynamic_action_dispatch / G3 +0x0 / 8 bytes / operation fx_dynamic_action_dispatch O10 / constant address / original guard C17 `(true && value:v4[unique:slot1:4] == const:3:4)` | — | fx_dynamic_action_dispatch O2 -> fx_dynamic_action_dispatch O1 | C6 / fx_dynamic_action_dispatch / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` |
| field #5 / local observation / fx_dynamic_action_dispatch / G3 +0x0 / 8 bytes / operation fx_dynamic_action_dispatch O10 / constant address / original guard C17 `(true && value:v4[unique:slot1:4] == const:3:4)` | — | fx_dynamic_action_dispatch O2 -> fx_dynamic_action_dispatch O1 | C7 / fx_dynamic_action_dispatch / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` |
| field #6 / local observation / fx_action_B / G4 +0x18 / 8 bytes / operation fx_action_B O2 / constant address / original guard C4 `true` | field #9 / fx_dynamic_action_dispatch / G2 +0x18 / 8 bytes (delta +0x0, may; constant address; context C19: value:v4[unique:14881056:4] == const:3:4) | fx_dynamic_action_dispatch O8 -> fx_action_B O3 | C5 / fx_dynamic_action_dispatch / `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | - | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C5 | 0 | yes | F2 | O37 | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C6 | 0 | yes | F2 | O37 | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C7 | 0 | yes | F2 | O37 | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C12 | 0 | yes | F2 | - | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C13 | 0 | yes | F2 | - | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C14 | 0 | yes | F2 | - | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C15 | 0 | yes | F2 | - | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C17 | 0 | yes | F2 | O34 | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |
| C20 | 0 | yes | F2 | O37 | B1 | e2 | `==` | O37 (32) | O44 (32) | O27 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C18 | C1 | fx_action_C / F1 | `true` |
| C18 | C5 | fx_dynamic_action_dispatch / F2 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` |
| C19 | C4 | fx_action_B / F3 | `true` |
| C19 | C5 | fx_dynamic_action_dispatch / F2 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O14["F1 / V1"]
  O15["F1 / V2"]
  O16["F1 / V3"]
  O17["F1 / V4"]
  O18["F1 / V5"]
  O19["F1 / V6"]
  O21["F1 / V8"]
  O34["F2 / V1"]
  O35["F2 / V2"]
  O36["F2 / V3"]
  O37["F2 / V4"]
  O38["F2 / V5"]
  O39["F2 / V6"]
  O40["F2 / V7"]
  O41["F2 / V8"]
  O42["F2 / V9"]
  O43["F2 / V10"]
  O44["F2 / V11"]
  O46["F2 / V13"]
  O51["F3 / V1"]
  O52["F3 / V2"]
  O53["F3 / V3"]
  O54["F3 / V4"]
  O55["F3 / V5"]
  O5 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O14
  O17 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O36
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O26| O36
  O34 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c3 / boundary O32| O39
  O53 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O49| O51
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O14
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O14
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O41 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O23| O35
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O36
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O36
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O37
  O36 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O37
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O38
  O44 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O38
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O39
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O39
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O32| O40
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O32| O40
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O51
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O51
  O55 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O49| O52
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O49| O52
  O41 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O53
  O41 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O53
  O41 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O17
  O41 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O17
  O35 -.->|call return / call return transfer / 0..64 to 0..64 / c6 / boundary O30| O34
  O35 -.->|exact bits / call return transfer / 0..64 to 0..64 / c6 / boundary O30| O34
  O35 -.->|call return / call return transfer / 0..64 to 0..64 / c7 / boundary O30| O34
  O35 -.->|exact bits / call return transfer / 0..64 to 0..64 / c7 / boundary O30| O34
  O41 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O23| O35
  O41 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O53
  O41 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O17
  O35 -.->|same object / call return transfer / 0..64 to 0..64 / c6 / boundary O30| O34
  O35 -.->|same object / call return transfer / 0..64 to 0..64 / c7 / boundary O30| O34
  O5 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O14
  O17 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O36
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O26| O36
  O53 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O49| O51
  O5 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O14
  O17 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O9| O14
  O17 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O11| O15
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O36
  O35 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O24| O36
  O35 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O24| O36
  O34 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c13 / boundary O31| O39
  O34 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c14 / boundary O31| O39
  O34 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c15 / boundary O31| O39
  O53 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O48| O51
  O53 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O48| O51
  O5 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O14
  O17 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O9| O14
  O17 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O11| O15
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O36
  O35 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O24| O36
  O35 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O24| O36
  O53 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O48| O51
  O53 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O48| O51
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +16 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `true` | must | 25 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `true` | must | 26 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O39 | unspecified | 3 | `(true && value:v4[unique:slot1:4] == const:3:4)` | must | 32 |
| address expression / delta +24 bytes | address calculation | O53 | unspecified | O51 | unspecified | 4 | `true` | must | 49 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O17 | unspecified | O14 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O18 | unspecified | O14 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O17 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O21 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O19 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O41 | [0,64) | O35 | [0,64) | - | `true` | must | 23 |
| computed dependency | address calculation | O35 | unspecified | O36 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O42 | unspecified | O36 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O43 | unspecified | O37 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O36 | unspecified | O37 | unspecified | - | `true` | may | 26 |
| computed dependency | computed | O37 | unspecified | O38 | unspecified | - | `true` | may | 27 |
| computed dependency | computed | O44 | unspecified | O38 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O34 | unspecified | O39 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O46 | unspecified | O39 | unspecified | - | `true` | may | 31 |
| computed dependency | memory load | O43 | unspecified | O40 | unspecified | - | `true` | may | 32 |
| computed dependency | memory load | O39 | unspecified | O40 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O53 | unspecified | O51 | unspecified | - | `true` | may | 48 |
| computed dependency | address calculation | O54 | unspecified | O51 | unspecified | - | `true` | may | 48 |
| computed dependency | memory load | O55 | unspecified | O52 | unspecified | - | `true` | may | 49 |
| computed dependency | memory load | O51 | unspecified | O52 | unspecified | - | `true` | may | 49 |
| call argument | call argument transfer | O41 | [0,64) | O53 | [0,64) | 5 | `value:v4[unique:slot1:4] == const:3:4` | may | 30 |
| exact bits | call argument transfer | O41 | [0,64) | O53 | [0,64) | 5 | `value:v4[unique:slot1:4] == const:3:4` | may | 30 |
| call argument | call argument transfer | O41 | [0,64) | O17 | [0,64) | 5 | `value:v4[unique:slot1:4] == const:3:4` | may | 30 |
| exact bits | call argument transfer | O41 | [0,64) | O17 | [0,64) | 5 | `value:v4[unique:slot1:4] == const:3:4` | may | 30 |
| call return | call return transfer | O35 | [0,64) | O34 | [0,64) | 6 | `(target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4)` | may | 30 |
| exact bits | call return transfer | O35 | [0,64) | O34 | [0,64) | 6 | `(target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4)` | may | 30 |
| call return | call return transfer | O35 | [0,64) | O34 | [0,64) | 7 | `(target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4)` | may | 30 |
| exact bits | call return transfer | O35 | [0,64) | O34 | [0,64) | 7 | `(target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4)` | may | 30 |
| same object | exact identity | O41 | [0,64) | O35 | [0,64) | - | `true` | must | 23 |
| same object | call argument transfer | O41 | [0,64) | O53 | [0,64) | 5 | `value:v4[unique:slot1:4] == const:3:4` | may | 30 |
| same object | call argument transfer | O41 | [0,64) | O17 | [0,64) | 5 | `value:v4[unique:slot1:4] == const:3:4` | may | 30 |
| same object | call return transfer | O35 | [0,64) | O34 | [0,64) | 6 | `(target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4)` | may | 30 |
| same object | call return transfer | O35 | [0,64) | O34 | [0,64) | 7 | `(target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4)` | may | 30 |
| subobject / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +16 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `true` | must | 25 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `true` | must | 26 |
| subobject / delta +24 bytes | address calculation | O53 | unspecified | O51 | unspecified | 4 | `true` | must | 49 |
| address expression / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 5 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | may | 9 |
| address expression / delta +16 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +16 bytes | address calculation | O17 | unspecified | O15 | unspecified | 5 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | may | 11 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `true` | must | 24 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 6 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | may | 24 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 7 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | may | 24 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O39 | unspecified | 13 | `(true && value:v4[unique:slot1:4] == const:3:4)` | must | 31 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O39 | unspecified | 14 | `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | may | 31 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O39 | unspecified | 15 | `(callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))) && ((true && value:v4[unique:slot1:4] == const:3:4))` | may | 31 |
| address expression / delta +24 bytes | address calculation | O53 | unspecified | O51 | unspecified | 4 | `true` | must | 48 |
| address expression / delta +24 bytes | address calculation | O53 | unspecified | O51 | unspecified | 5 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | may | 48 |
| subobject / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O14 | unspecified | 5 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | may | 9 |
| subobject / delta +16 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +16 bytes | address calculation | O17 | unspecified | O15 | unspecified | 5 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | may | 11 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 2 | `true` | must | 24 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 6 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_B@ram:14881280) && value:v4[unique:slot1:4] == const:3:4))` | may | 24 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O36 | unspecified | 7 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && ((target(fx_action_C@ram:14881536) && value:v4[unique:slot1:4] == const:3:4))` | may | 24 |
| subobject / delta +24 bytes | address calculation | O53 | unspecified | O51 | unspecified | 4 | `true` | must | 48 |
| subobject / delta +24 bytes | address calculation | O53 | unspecified | O51 | unspecified | 5 | `callsite(psm-function-sha256-v1-560c94ed6dcf56465c81941560073df79213a6b61cfdf90a2c5a19b4e6b49ae2,op=8) && (value:v4[unique:slot1:4] == const:3:4)` | may | 48 |

## Independent machine oracle

### MUST

- The model records exactly the installed target candidates for this stage.
- The independent caller read at +0x00 remains present across all seven overlay revisions.

### MAY

- The target row has an open residual alternative.

### MUST NOT

- A removed candidate's call-projected fields or discriminator write survive into a later stage.
- An open residual is treated as proof that the current discriminator is exactly three.

## Unresolved frontiers

- **static_dispatch_symbolic_input** at `fx_dynamic_action_dispatch/O8`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `fx_dynamic_action_dispatch/O8`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `fx_dynamic_action_dispatch/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **unknown_call_or_memory_history** at `fx_dynamic_action_dispatch/V1` / G3 / bits [0,64): Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_memory_endianness** at `fx_dynamic_action_dispatch/O4` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `fx_dynamic_action_dispatch/O10` / G3 / context C17: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **memory_state_invocation_binding_incomplete** at `fx_dynamic_action_dispatch/O8` / G3: A cross-function current-memory STORE route retained its call guard, but one or more exact caller-to-callee argument substitutions could not be rebound.
