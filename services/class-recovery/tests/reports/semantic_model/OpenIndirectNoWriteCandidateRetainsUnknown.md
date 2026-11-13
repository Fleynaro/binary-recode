# OpenIndirectNoWriteCandidateRetainsUnknown

The CALLIND target view has three known candidates, including a complete no-write leaf, plus an explicit residual unknown target. The no-write route must preserve the caller's earlier object+8 value with its candidate guard and caller provenance; the residual alternative must still prevent a complete result.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `open-indirect-no-write-stack-route-retains-residual-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 17 / 28 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 79 / 6 / 80 / 4 |
| Source instructions / exact encodings / observed bytes | 17 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `closed_indirect_neighbor_stack_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `closed_indirect_no_write_stack_target` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `closed_indirect_exact_stack_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `closed_indirect_disjoint_stack_owner` | 0 / 10 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `closed_indirect_neighbor_stack_writer` at `ram:0xa21500` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `closed_indirect_no_write_stack_target` at `ram:0xa21600` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `closed_indirect_exact_stack_writer` at `ram:0xa21400` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `closed_indirect_disjoint_stack_owner` at `ram:0xa21300` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F3/O7 | closed_indirect_neighbor_stack_writer, closed_indirect_no_write_stack_target, closed_indirect_exact_stack_writer | `ram:0xa21400`, `ram:0xa21500`, `ram:0xa21600` | 1 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F3/O7"])
  STATIC_FLOW_0_25["closed_indirect_disjoint_stack_owner/O6 / COPY"]
  STATIC_FLOW_0_26["closed_indirect_disjoint_stack_owner/O7 / CALLIND"]
  STATIC_FLOW_0_25 -->|indirect target / must| STATIC_FLOW_0_26
  STATIC_TARGET_0_0(["ram:0xa21400"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_TARGET_0_1(["ram:0xa21500"])
  STATIC_TARGET_0_1 --> STATIC_CALL_0
  STATIC_TARGET_0_2(["ram:0xa21600"])
  STATIC_TARGET_0_2 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function closed_indirect_disjoint_stack_owner

Entry: `ram:0xa21300`; graph revision: 1; operations: 10; values: 15.

### Independent source-model oracle

```c
void closed_indirect_disjoint_stack_owner(void) {
    unsigned char local_object[0x20];
    *(unsigned int *)(local_object + 8) = 0x4a;
    if (target == closed_indirect_exact_stack_writer)
        closed_indirect_exact_stack_writer(local_object);
    else if (target == closed_indirect_neighbor_stack_writer)
        closed_indirect_neighbor_stack_writer(local_object);
    else
        closed_indirect_no_write_stack_target(local_object);
    consume(*(unsigned int *)(local_object + 8));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21300 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21301 | 0 | INT_ADD | unique:0xa21400:8 | register:0x20:8, const:0x18:8 |
| ram:0xa21302 | 0 | INT_ADD | unique:0xa21408:8 | unique:0xa21400:8, const:0x8:8 |
| ram:0xa21303 | 0 | STORE | - | const:0x1:8, unique:0xa21408:8, const:0x4a:4 |
| ram:0xa21304 | 0 | COPY | register:0x8:8 | unique:0xa21400:8 |
| ram:0xa21305 | 0 | COPY | register:0x0:8 | const:0xa21400:8 |
| ram:0xa21306 | 0 | CALLIND | - | register:0x0:8, register:0x8:8 |
| ram:0xa21307 | 0 | LOAD | unique:0xa21410:4 | const:0x1:8, unique:0xa21408:8 |
| ram:0xa21308 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa21309 | 0 | RETURN | - | unique:0xa21410:4 |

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
| 1 | 4 | 4 bytes | write | -24 | no |
| 2 | 8 | 4 bytes | read | -24 | yes |

## Function closed_indirect_exact_stack_writer

Entry: `ram:0xa21400`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void closed_indirect_exact_stack_writer(unsigned char *object) {
    *(unsigned int *)(object + 8) = 0x7c;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21400 | 0 | INT_ADD | unique:0xa21500:8 | register:0x8:8, const:0x8:8 |
| ram:0xa21401 | 0 | STORE | - | const:0x1:8, unique:0xa21500:8, const:0x7c:4 |
| ram:0xa21402 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 8 | no |

## Function closed_indirect_neighbor_stack_writer

Entry: `ram:0xa21500`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void closed_indirect_neighbor_stack_writer(unsigned char *object) {
    *(unsigned int *)(object + 12) = 0x55;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21500 | 0 | INT_ADD | unique:0xa21600:8 | register:0x8:8, const:0xc:8 |
| ram:0xa21501 | 0 | STORE | - | const:0x1:8, unique:0xa21600:8, const:0x55:4 |
| ram:0xa21502 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 12 | no |

## Function closed_indirect_no_write_stack_target

Entry: `ram:0xa21600`; graph revision: 4; operations: 1; values: 1.

### Independent source-model oracle

```c
void closed_indirect_no_write_stack_target(unsigned char *object) {
    // This target does not access memory.
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21600 | 0 | RETURN | - | const:0x0:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O32 (F3/V3), O34 (F3/V5) |
| 1 | O35 (F3/V6), O44 (F3/V15) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O30, O37 | `integer.constant.quantity_update.v1` |
| 1 | O32, O34 | `copy.same-width.bits.v1` |
| 2 | O35, O44 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 12 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O7 / actual O5 / delta -32 |
| G2 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | -20 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O7 / actual O5 / delta -32 |
| G3 | -24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0xc/4B / W | F0 |
| S1 | G1 | 1 | yes | +0x8/4B / W | F1 |
| S2 | G2 | 2 | yes | -0x18/4B / W<br>-0x14/4B / W | F2, F4, F5 |
| S3 | G3 | 1 | no | -0x18/4B / R | F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | stack frame activation | - | F3 / closed_indirect_disjoint_stack_owner | must |
| G3 | stack frame activation | - | F3 / closed_indirect_disjoint_stack_owner | must |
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
| G3 | -0x18 / 4 bytes | `O27 (closed_indirect_disjoint_stack_owner / op8)` | partial alternatives | `O12 (closed_indirect_exact_stack_writer / op2)` = `O18 (closed_indirect_exact_stack_writer / V5)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) (`0x7c`) / may / guard `target(closed_indirect_exact_stack_writer@ram:10621952) && true`<br>`O23 (closed_indirect_disjoint_stack_owner / op4)` = `O43 (closed_indirect_disjoint_stack_owner / V14)` / contexts C2 / source bits [0,32) &rarr; memory bits [0,32) (`0x4a`) / may / guard `target(closed_indirect_neighbor_stack_writer@ram:10622208) && true`<br>`O23 (closed_indirect_disjoint_stack_owner / op4)` = `O43 (closed_indirect_disjoint_stack_owner / V14)` / contexts C2 / source bits [0,32) &rarr; memory bits [0,32) (`0x4a`) / may / guard `target(closed_indirect_no_write_stack_target@ram:10622464) && true` | C2 / `true` | no |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O27 (closed_indirect_disjoint_stack_owner / op8)` | `O12 (closed_indirect_exact_stack_writer / op2)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` | `true` | C15 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address)<br>R25: `O34 (closed_indirect_disjoint_stack_owner / V5)` &rarr; `O15 (closed_indirect_exact_stack_writer / V2)` / may | yes | yes |
| `O27 (closed_indirect_disjoint_stack_owner / op8)` | `O23 (closed_indirect_disjoint_stack_owner / op4)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` | `true` | C15 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | - | memory base `register:0x20:8` -0x18 &rarr; `register:0x8:8` +0x8 (same exact address) | yes | yes |
| `O27 (closed_indirect_disjoint_stack_owner / op8)` | `O23 (closed_indirect_disjoint_stack_owner / op4)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` | `true` | C15 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | - | proven no-write leaf target; pointer mapping is not required | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (closed_indirect_neighbor_stack_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (closed_indirect_neighbor_stack_writer / op2)` |
| `O4 (closed_indirect_neighbor_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (closed_indirect_neighbor_stack_writer / op2)` |
| `O3 (closed_indirect_neighbor_stack_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (closed_indirect_neighbor_stack_writer / op2)` |
| `O3 (closed_indirect_neighbor_stack_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (closed_indirect_neighbor_stack_writer / op2)` |
| `O15 (closed_indirect_exact_stack_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (closed_indirect_exact_stack_writer / op2)` |
| `O15 (closed_indirect_exact_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (closed_indirect_exact_stack_writer / op2)` |
| `O14 (closed_indirect_exact_stack_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (closed_indirect_exact_stack_writer / op2)` |
| `O14 (closed_indirect_exact_stack_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (closed_indirect_exact_stack_writer / op2)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O27 (closed_indirect_disjoint_stack_owner / op8)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O27 (closed_indirect_disjoint_stack_owner / op8)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O27 (closed_indirect_disjoint_stack_owner / op8)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O27 (closed_indirect_disjoint_stack_owner / op8)` |
| `O37 (closed_indirect_disjoint_stack_owner / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O28 (closed_indirect_disjoint_stack_owner / op9)` |
| `O30 (closed_indirect_disjoint_stack_owner / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O28 (closed_indirect_disjoint_stack_owner / op9)` |
| `O3 (closed_indirect_neighbor_stack_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (closed_indirect_neighbor_stack_writer / op2)` |
| `O14 (closed_indirect_exact_stack_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O12 (closed_indirect_exact_stack_writer / op2)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O27 (closed_indirect_disjoint_stack_owner / op8)` |
| `O35 (closed_indirect_disjoint_stack_owner / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O34 (closed_indirect_disjoint_stack_owner / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O4 (closed_indirect_neighbor_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (closed_indirect_neighbor_stack_writer / op2)` |
| `O15 (closed_indirect_exact_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O12 (closed_indirect_exact_stack_writer / op2)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O24 (closed_indirect_disjoint_stack_owner / op5)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O30 (closed_indirect_disjoint_stack_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_exact_stack_writer@ram:10621952) && true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O30 (closed_indirect_disjoint_stack_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_neighbor_stack_writer@ram:10622208) && true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O30 (closed_indirect_disjoint_stack_owner / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_no_write_stack_target@ram:10622464) && true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O34 (closed_indirect_disjoint_stack_owner / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O34 (closed_indirect_disjoint_stack_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (closed_indirect_disjoint_stack_owner / op5)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O34 (closed_indirect_disjoint_stack_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O24 (closed_indirect_disjoint_stack_owner / op5)` |
| `O34 (closed_indirect_disjoint_stack_owner / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O24 (closed_indirect_disjoint_stack_owner / op5)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O24 (closed_indirect_disjoint_stack_owner / op5)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O38 (closed_indirect_disjoint_stack_owner / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O15 (closed_indirect_exact_stack_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O4 (closed_indirect_neighbor_stack_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |
| `O14 (closed_indirect_exact_stack_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O12 (closed_indirect_exact_stack_writer / op2)` |
| `O3 (closed_indirect_neighbor_stack_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (closed_indirect_neighbor_stack_writer / op2)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_exact_stack_writer@ram:10621952) && true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_neighbor_stack_writer@ram:10622208) && true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_no_write_stack_target@ram:10622464) && true)` | `O26 (closed_indirect_disjoint_stack_owner / op7)` |
| `O44 (closed_indirect_disjoint_stack_owner / V15)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25 (closed_indirect_disjoint_stack_owner / op6)` |
| `O3 (closed_indirect_neighbor_stack_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O0 (closed_indirect_neighbor_stack_writer / op1)` |
| `O4 (closed_indirect_neighbor_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O0 (closed_indirect_neighbor_stack_writer / op1)` |
| `O14 (closed_indirect_exact_stack_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O11 (closed_indirect_exact_stack_writer / op1)` |
| `O15 (closed_indirect_exact_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O11 (closed_indirect_exact_stack_writer / op1)` |
| `O4 (closed_indirect_neighbor_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O0 (closed_indirect_neighbor_stack_writer / op1)` |
| `O15 (closed_indirect_exact_stack_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O11 (closed_indirect_exact_stack_writer / op1)` |
| `O32 (closed_indirect_disjoint_stack_owner / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O22 (closed_indirect_disjoint_stack_owner / op3)` |
| `O33 (closed_indirect_disjoint_stack_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | `O22 (closed_indirect_disjoint_stack_owner / op3)` |
| `O37 (closed_indirect_disjoint_stack_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_exact_stack_writer@ram:10621952) && true)` | `O28 (closed_indirect_disjoint_stack_owner / op9)` |
| `O37 (closed_indirect_disjoint_stack_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_neighbor_stack_writer@ram:10622208) && true)` | `O28 (closed_indirect_disjoint_stack_owner / op9)` |
| `O37 (closed_indirect_disjoint_stack_owner / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_no_write_stack_target@ram:10622464) && true)` | `O28 (closed_indirect_disjoint_stack_owner / op9)` |
| `O31 (closed_indirect_disjoint_stack_owner / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `true` | `O23 (closed_indirect_disjoint_stack_owner / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / closed_indirect_neighbor_stack_writer / G0 +0xc / 4 bytes / operation closed_indirect_neighbor_stack_writer O2 / constant address / original guard C0 `true` | field #4 / closed_indirect_disjoint_stack_owner / G2 -0x14 / 4 bytes (delta -0x20, may; constant address; context C13: true) | closed_indirect_disjoint_stack_owner O5 -> closed_indirect_neighbor_stack_writer O2 | C3 / closed_indirect_disjoint_stack_owner / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` |
| field #1 / local observation / closed_indirect_exact_stack_writer / G1 +0x8 / 4 bytes / operation closed_indirect_exact_stack_writer O2 / constant address / original guard C1 `true` | field #5 / closed_indirect_disjoint_stack_owner / G2 -0x18 / 4 bytes (delta -0x20, may; constant address; context C14: true) | closed_indirect_disjoint_stack_owner O5 -> closed_indirect_exact_stack_writer O2 | C3 / closed_indirect_disjoint_stack_owner / `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F3 | O15 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F3 | O30 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F3 | O30 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F3 | O30 | - | - | No typed atoms | - | - | - | - |
| C15 | 0 | yes | F3 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C13 | C0 | closed_indirect_neighbor_stack_writer / F0 | `true` |
| C13 | C3 | closed_indirect_disjoint_stack_owner / F3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` |
| C14 | C1 | closed_indirect_exact_stack_writer / F2 | `true` |
| C14 | C3 | closed_indirect_disjoint_stack_owner / F3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O14["F2 / V1"]
  O15["F2 / V2"]
  O16["F2 / V3"]
  O30["F3 / V1"]
  O31["F3 / V2"]
  O32["F3 / V3"]
  O33["F3 / V4"]
  O34["F3 / V5"]
  O35["F3 / V6"]
  O36["F3 / V7"]
  O37["F3 / V8"]
  O38["F3 / V9"]
  O39["F3 / V10"]
  O40["F3 / V11"]
  O41["F3 / V12"]
  O42["F3 / V13"]
  O44["F3 / V15"]
  O4 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O14
  O38 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O31
  O31 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O32
  O32 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O33
  O38 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O31
  O31 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O32
  O32 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O33
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O14
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O14
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O31
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O31
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O32
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O32
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O33
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O33
  O32 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O34
  O44 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O25| O35
  O42 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O27| O36
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O27| O36
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O28| O37
  O30 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O28| O37
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O28| O37
  O34 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O26| O15
  O34 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O26| O15
  O38 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O26| O31
  O31 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O26| O32
  O34 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O26| O4
  O34 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O26| O4
  O31 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O26| O30
  O31 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O26| O30
  O31 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O26| O30
  O31 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O26| O30
  O31 -.->|call return / call return transfer / 0..64 to 0..64 / c6 / boundary O26| O30
  O31 -.->|exact bits / call return transfer / 0..64 to 0..64 / c6 / boundary O26| O30
  O32 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O24| O34
  O34 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O26| O15
  O34 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O26| O4
  O31 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O26| O30
  O31 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O26| O30
  O31 -.->|same object / call return transfer / 0..64 to 0..64 / c6 / boundary O26| O30
  O4 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O14
  O31 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O38
  O31 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O32
  O32 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O33
  O31 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O38
  O31 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O32
  O32 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O27| O33
  O31 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O26| O38
  O31 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O26| O32
  O4 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O14
  O15 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O14
  O38 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O31
  O38 -.->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O20| O31
  O31 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O32
  O31 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O32
  O32 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O33
  O32 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O33
  O30 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O28| O37
  O30 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O28| O37
  O30 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c6 / boundary O28| O37
  O4 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O14
  O15 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O14
  O31 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O38
  O31 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O20| O38
  O31 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O32
  O31 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O32
  O32 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O33
  O32 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O33
  O30 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O28| O37
  O30 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O28| O37
  O30 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c6 / boundary O28| O37
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +12 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 12 |
| address expression / delta -56 bytes | address calculation | O38 | unspecified | O31 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 23 |
| address expression / delta -56 bytes | address calculation | O38 | unspecified | O31 | unspecified | 2 | `true` | must | 27 |
| address expression / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 2 | `true` | must | 27 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 27 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O15 | unspecified | O14 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O16 | unspecified | O14 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O38 | unspecified | O31 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O39 | unspecified | O31 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O40 | unspecified | O32 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O32 | unspecified | O33 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O41 | unspecified | O33 | unspecified | - | `true` | may | 22 |
| exact bits | exact identity | O32 | [0,64) | O34 | [0,64) | - | `true` | must | 24 |
| exact bits | exact identity | O44 | [0,64) | O35 | [0,64) | - | `true` | must | 25 |
| computed dependency | memory load | O42 | unspecified | O36 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O33 | unspecified | O36 | unspecified | - | `true` | may | 27 |
| computed dependency | computed | O30 | unspecified | O37 | unspecified | - | `true` | may | 28 |
| semantic quantity | computed | O30 | unspecified | O37 | unspecified | - | `true` | hypothesis | 28 |
| computed dependency | computed | O39 | unspecified | O37 | unspecified | - | `true` | may | 28 |
| call argument | call argument transfer | O34 | [0,64) | O15 | [0,64) | 3 | `true` | may | 26 |
| exact bits | call argument transfer | O34 | [0,64) | O15 | [0,64) | 3 | `true` | may | 26 |
| address expression / delta -56 bytes | address calculation | O38 | unspecified | O31 | unspecified | 3 | `true` | may | 26 |
| address expression / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `true` | may | 26 |
| call argument | call argument transfer | O34 | [0,64) | O4 | [0,64) | 3 | `true` | may | 26 |
| exact bits | call argument transfer | O34 | [0,64) | O4 | [0,64) | 3 | `true` | may | 26 |
| call return | call return transfer | O31 | [0,64) | O30 | [0,64) | 4 | `target(closed_indirect_exact_stack_writer@ram:10621952) && true` | may | 26 |
| exact bits | call return transfer | O31 | [0,64) | O30 | [0,64) | 4 | `target(closed_indirect_exact_stack_writer@ram:10621952) && true` | may | 26 |
| call return | call return transfer | O31 | [0,64) | O30 | [0,64) | 5 | `target(closed_indirect_neighbor_stack_writer@ram:10622208) && true` | may | 26 |
| exact bits | call return transfer | O31 | [0,64) | O30 | [0,64) | 5 | `target(closed_indirect_neighbor_stack_writer@ram:10622208) && true` | may | 26 |
| call return | call return transfer | O31 | [0,64) | O30 | [0,64) | 6 | `target(closed_indirect_no_write_stack_target@ram:10622464) && true` | may | 26 |
| exact bits | call return transfer | O31 | [0,64) | O30 | [0,64) | 6 | `target(closed_indirect_no_write_stack_target@ram:10622464) && true` | may | 26 |
| same object | exact identity | O32 | [0,64) | O34 | [0,64) | - | `true` | must | 24 |
| same object | call argument transfer | O34 | [0,64) | O15 | [0,64) | 3 | `true` | may | 26 |
| same object | call argument transfer | O34 | [0,64) | O4 | [0,64) | 3 | `true` | may | 26 |
| same object | call return transfer | O31 | [0,64) | O30 | [0,64) | 4 | `target(closed_indirect_exact_stack_writer@ram:10621952) && true` | may | 26 |
| same object | call return transfer | O31 | [0,64) | O30 | [0,64) | 5 | `target(closed_indirect_neighbor_stack_writer@ram:10622208) && true` | may | 26 |
| same object | call return transfer | O31 | [0,64) | O30 | [0,64) | 6 | `target(closed_indirect_no_write_stack_target@ram:10622464) && true` | may | 26 |
| subobject / delta +12 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O38 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O38 | unspecified | 2 | `true` | must | 27 |
| subobject / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 2 | `true` | must | 27 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 27 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O38 | unspecified | 3 | `true` | may | 26 |
| subobject / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `true` | may | 26 |
| address expression / delta +12 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +12 bytes | address calculation | O4 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 11 |
| address expression / delta -56 bytes | address calculation | O38 | unspecified | O31 | unspecified | 2 | `true` | must | 20 |
| address expression / delta -56 bytes | address calculation | O38 | unspecified | O31 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 20 |
| address expression / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 2 | `true` | must | 21 |
| address expression / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 21 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 22 |
| address expression / delta +56 bytes | address calculation | O30 | unspecified | O37 | unspecified | 4 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_exact_stack_writer@ram:10621952) && true)` | may | 28 |
| address expression / delta +56 bytes | address calculation | O30 | unspecified | O37 | unspecified | 5 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_neighbor_stack_writer@ram:10622208) && true)` | may | 28 |
| address expression / delta +56 bytes | address calculation | O30 | unspecified | O37 | unspecified | 6 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_no_write_stack_target@ram:10622464) && true)` | may | 28 |
| subobject / delta +12 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +12 bytes | address calculation | O4 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O14 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 11 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O38 | unspecified | 2 | `true` | must | 20 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O38 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 20 |
| subobject / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 2 | `true` | must | 21 |
| subobject / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 21 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 3 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (true)` | may | 22 |
| subobject / delta +56 bytes | address calculation | O30 | unspecified | O37 | unspecified | 4 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_exact_stack_writer@ram:10621952) && true)` | may | 28 |
| subobject / delta +56 bytes | address calculation | O30 | unspecified | O37 | unspecified | 5 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_neighbor_stack_writer@ram:10622208) && true)` | may | 28 |
| subobject / delta +56 bytes | address calculation | O30 | unspecified | O37 | unspecified | 6 | `callsite(psm-function-sha256-v1-daadef32df60546063bc0f4cd9953851a3de4c70903f08b81647f2af0c7cf45d,op=7) && (target(closed_indirect_no_write_stack_target@ram:10622464) && true)` | may | 28 |

## Independent machine oracle

### MUST

- The target set contains the writer, disjoint writer, no-write leaf, and residual uncertainty.
- The known no-write route retains the caller's prior STORE value and CALL-site provenance.
- The overall memory query remains partial and exposes an Unknown alternative.

### MAY

- A residual target does not erase independently proven routes for installed candidates.

### MUST NOT

- The no-write candidate is promoted to an unconditional MUST value, or it discharges uncertainty for the unlisted target.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `closed_indirect_disjoint_stack_owner/O8` / G3 / context C2: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **call_target_residual_unknown** at `closed_indirect_disjoint_stack_owner/O7`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `closed_indirect_disjoint_stack_owner/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **unknown_call_or_memory_history** at `closed_indirect_disjoint_stack_owner/O8` / G3 / context C2: Some memory paths or STORE-to-container mappings remain unresolved; retained routes are exact only for the listed source bit intervals.


## Known no-write route beside a residual indirect target

The caller first writes `0x4a` to object+8. The known no-write candidate retains that prior value under its own target guard, while the residual CALLIND target remains an explicit Unknown alternative. The selected no-write route is useful evidence under its target guard, but the complete query remains **partial** (`unknown_call_or_memory_history`). Any MUST value here is conditional on the installed candidate and does not cover the residual target.
