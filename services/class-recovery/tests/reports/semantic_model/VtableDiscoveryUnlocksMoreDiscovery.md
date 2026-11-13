# VtableDiscoveryUnlocksMoreDiscovery

An image-backed first CALLIND resolves to A. A writes B's entry address to a global target slot; a later LOAD and CALLIND in the original driver can resolve only after Global DFG evaluates that call under the current immutable target overlay. B then contributes an exact object field observation.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `vtable-feedback-two-step-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 13 / 21 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 24 / 5 / 17 / 7 |
| Source instructions / exact encodings / observed bytes | 11 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `feedback_target_writer_A` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `feedback_field_reader_B` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `feedback_dispatch_driver` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-8071bee47df1bf60...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-4cb7b517e9280fef...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-0f0455206b66cfda...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 16 B / 2 / 1 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x8a0000 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8a0100 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | writable, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8a0000 (absolute fallback)` | 8 B | absolute | `ram:0xd62100 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `feedback_target_writer_A` at `ram:0xd62100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `feedback_field_reader_B` at `ram:0xd62200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `feedback_dispatch_driver` at `ram:0xd62000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O3 | feedback_target_writer_A | `ram:0xd62100` | 1 | yes | yes |
| F2/O6 | feedback_field_reader_B | `ram:0xd62200` | 1 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F2/O2 | F2/O3 | `ram:0x8a0000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:7910e511b86b...` | absolute relocation |
| F2/O5 | F2/O6 | `ram:0x8a0100` | 8 bytes | 8 / 8 bytes | not read-only, non-executable | none | `sha256:ea5ce6498490...` | unresolved |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O3"])
  STATIC_FLOW_0_18["feedback_dispatch_driver/O2 / LOAD"]
  STATIC_FLOW_0_19["feedback_dispatch_driver/O3 / CALLIND"]
  STATIC_FLOW_0_18 -->|indirect target / must| STATIC_FLOW_0_19
  STATIC_READ_0_0["ram:0x8a0000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_18
  STATIC_TARGET_0_0(["ram:0xd62100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F2/O6"])
  STATIC_FLOW_1_21["feedback_dispatch_driver/O5 / LOAD"]
  STATIC_FLOW_1_22["feedback_dispatch_driver/O6 / CALLIND"]
  STATIC_FLOW_1_21 -.->|indirect target / may| STATIC_FLOW_1_22
  STATIC_READ_1_0["ram:0x8a0100 / 8 byte(s) / unresolved"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_21
  STATIC_TARGET_1_0(["ram:0xd62200"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function feedback_dispatch_driver

Entry: `ram:0xd62000`; graph revision: 1; operations: 7; values: 10.

### Independent source-model oracle

```c
unsigned run_dispatches(Object *object) {
    void (*first)(Object *) = *(void (**)(Object *))0x8a0000;
    first(object); // The exact read-only image relocation selects A.
    void (*second)(Object *) = *(void (**)(Object *))0x8a0100;
    second(object); // A stores this slot's target during the first call.
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd62000 | 0 | COPY | register:0x18:8 | register:0x8:8 |
| ram:0xd62000 | 1 | LOAD | unique:0xd62100:8 | const:0x1:8, const:0x8a0000:8 |
| ram:0xd62001 | 0 | CALLIND | - | unique:0xd62100:8 |
| ram:0xd62002 | 0 | COPY | register:0x8:8 | register:0x18:8 |
| ram:0xd62002 | 1 | LOAD | unique:0xd62108:8 | const:0x1:8, const:0x8a0100:8 |
| ram:0xd62003 | 0 | CALLIND | - | unique:0xd62108:8 |
| ram:0xd62004 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 0 | no |
| 2 | 5 | 8 bytes | read | 0 | yes |

## Function feedback_target_writer_A

Entry: `ram:0xd62100`; graph revision: 2; operations: 2; values: 4.

### Independent source-model oracle

```c
void feedback_target_writer_A(void) {
    *(void **)0x8a0100 = feedback_field_reader_B;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd62100 | 0 | STORE | - | const:0x1:8, const:0x8a0100:8, const:0xd62200:8 |
| ram:0xd62101 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | write | 0 | no |

## Function feedback_field_reader_B

Entry: `ram:0xd62200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned feedback_field_reader_B(Object *object) {
    return object->field_0x20;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd62200 | 0 | INT_ADD | unique:0xd62300:8 | register:0x8:8, const:0x20:8 |
| ram:0xd62201 | 0 | LOAD | unique:0xd62308:4 | const:0x1:8, unique:0xd62300:8 |
| ram:0xd62202 | 0 | COPY | unique:0xd62310:4 | unique:0xd62308:4 |
| ram:0xd62203 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O11 (F1/V2), O12 (F1/V3) |
| 1 | O24 (F2/V1), O27 (F2/V4) |
| 2 | O25 (F2/V2), O29 (F2/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O12 | `copy.same-width.bits.v1` |
| 1 | O24, O27 | `copy.same-width.bits.v1` |
| 2 | O25, O29 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | write | code pointer (unspecified width, may) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G8 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O6 / actual O4 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/8B / W / code pointer | F0 |
| S1 | G1, G8 | 1 | yes | +0x20/4B / R | F1, F4 |
| S2 | G2, G3 | 1 | yes | +0x0/8B / R / code pointer | F2, F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0x8a0100 | - | must |
| G1 | unknown origin | - | - | unknown |
| G2 | absolute addressed storage | ram:0x8a0000 | - | must |
| G3 | absolute addressed storage | ram:0x8a0100 | - | must |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O13 (feedback_field_reader_B / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O7 (feedback_field_reader_B / op2)` |
| `O13 (feedback_field_reader_B / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O7 (feedback_field_reader_B / op2)` |
| `O10 (feedback_field_reader_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O7 (feedback_field_reader_B / op2)` |
| `O10 (feedback_field_reader_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O7 (feedback_field_reader_B / op2)` |
| `O10 (feedback_field_reader_B / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O7 (feedback_field_reader_B / op2)` |
| `O26 (feedback_dispatch_driver / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O19 (feedback_dispatch_driver / op3)` |
| `O28 (feedback_dispatch_driver / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O22 (feedback_dispatch_driver / op6)` |
| `O27 (feedback_dispatch_driver / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=6) && (true)` | `O22 (feedback_dispatch_driver / op6)` |
| `O13 (feedback_field_reader_B / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O7 (feedback_field_reader_B / op2)` |
| `O24 (feedback_dispatch_driver / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=6) && (true)` | `O20 (feedback_dispatch_driver / op4)` |
| `O27 (feedback_dispatch_driver / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=6) && (true)` | `O22 (feedback_dispatch_driver / op6)` |
| `O25 (feedback_dispatch_driver / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=3) && (target(feedback_target_writer_A@ram:14033152) && true)` | `O19 (feedback_dispatch_driver / op3)` |
| `O24 (feedback_dispatch_driver / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=6) && (true)` | `O20 (feedback_dispatch_driver / op4)` |
| `O29 (feedback_dispatch_driver / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=3) && (target(feedback_target_writer_A@ram:14033152) && true)` | `O17 (feedback_dispatch_driver / op1)` |
| `O25 (feedback_dispatch_driver / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=3) && (target(feedback_target_writer_A@ram:14033152) && true)` | `O19 (feedback_dispatch_driver / op3)` |
| `O29 (feedback_dispatch_driver / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=3) && (target(feedback_target_writer_A@ram:14033152) && true)` | `O17 (feedback_dispatch_driver / op1)` |
| `O4 (feedback_target_writer_A / V3)` | code pointer | unspecified | whole value | upper requirement | none | may | - | `O21 (feedback_dispatch_driver / op5)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / feedback_field_reader_B / G1 +0x20 / 4 bytes / operation feedback_field_reader_B O2 / constant address / original guard C1 `true` | field #4 / feedback_dispatch_driver / G8 +0x20 / 4 bytes (delta +0x0, may; constant address; context C6: true) | feedback_dispatch_driver O4 -> feedback_field_reader_B O4 | C4 / feedback_dispatch_driver / `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=6) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | O24 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O13 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C1 | feedback_field_reader_B / F1 | `true` |
| C6 | C4 | feedback_dispatch_driver / F2 | `callsite(psm-function-sha256-v1-b2772933b0abba6b52cd5a8cf13aca8a269d2c1317a73191a14cc1f3a32a433e,op=6) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V3"]
  O10["F1 / V1"]
  O11["F1 / V2"]
  O12["F1 / V3"]
  O13["F1 / V4"]
  O14["F1 / V5"]
  O15["F1 / V6"]
  O24["F2 / V1"]
  O25["F2 / V2"]
  O26["F2 / V3"]
  O27["F2 / V4"]
  O28["F2 / V5"]
  O29["F2 / V6"]
  O30["F2 / V7"]
  O31["F2 / V8"]
  O32["F2 / V9"]
  O13 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O10
  O4 -.->|exact bits / memory load / 0..64 to 0..64 / c- / boundary O21| O28
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O10
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O10
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O11
  O10 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O11
  O11 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O8| O12
  O29 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O17| O25
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O26
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O26
  O24 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O27
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O28
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O28
  O25 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O19| O24
  O25 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O19| O24
  O27 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O22| O13
  O27 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O22| O13
  O29 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O17| O25
  O24 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O20| O27
  O25 -.->|same object / call return transfer / 0..64 to 0..64 / c3 / boundary O19| O24
  O27 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O22| O13
  O13 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O10
  O13 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O10
  O13 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O10
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 1 | `true` | must | 7 |
| exact bits | memory load | O4 | [0,64) | O28 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 21 |
| computed dependency | address calculation | O13 | unspecified | O10 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O14 | unspecified | O10 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O15 | unspecified | O11 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O10 | unspecified | O11 | unspecified | - | `true` | may | 7 |
| exact bits | exact identity | O11 | [0,32) | O12 | [0,32) | - | `true` | must | 8 |
| exact bits | exact identity | O29 | [0,64) | O25 | [0,64) | - | `true` | must | 17 |
| computed dependency | address calculation | O30 | unspecified | O26 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O31 | unspecified | O26 | unspecified | - | `true` | may | 18 |
| exact bits | exact identity | O24 | [0,64) | O27 | [0,64) | - | `true` | must | 20 |
| computed dependency | address calculation | O30 | unspecified | O28 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O32 | unspecified | O28 | unspecified | - | `true` | may | 21 |
| call return | call return transfer | O25 | [0,64) | O24 | [0,64) | 3 | `target(feedback_target_writer_A@ram:14033152) && true` | may | 19 |
| exact bits | call return transfer | O25 | [0,64) | O24 | [0,64) | 3 | `target(feedback_target_writer_A@ram:14033152) && true` | may | 19 |
| call argument | call argument transfer | O27 | [0,64) | O13 | [0,64) | 4 | `true` | may | 22 |
| exact bits | call argument transfer | O27 | [0,64) | O13 | [0,64) | 4 | `true` | may | 22 |
| same object | exact identity | O29 | [0,64) | O25 | [0,64) | - | `true` | must | 17 |
| same object | exact identity | O24 | [0,64) | O27 | [0,64) | - | `true` | must | 20 |
| same object | call return transfer | O25 | [0,64) | O24 | [0,64) | 3 | `target(feedback_target_writer_A@ram:14033152) && true` | may | 19 |
| same object | call argument transfer | O27 | [0,64) | O13 | [0,64) | 4 | `true` | may | 22 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 1 | `true` | must | 7 |
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 1 | `true` | must | 6 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 1 | `true` | must | 6 |

## Independent machine oracle

### MUST

- The first target is A from a read-only absolute relocation.
- A's STORE to ram:0x8a0100 supplies the second CALLIND target B in a later productive overlay round.
- B's body is included in the model and its receiver-relative +0x20/4 read is retained.

### MAY

- Both candidate target rows remain MAY with residual unknown because dispatch exhaustiveness is not proven.

### MUST NOT

- B is not installed by an explicit analysis target update or a source-level function-pointer declaration.
- The discovered targets do not mutate the shared Global DFG target registry.

## Unresolved frontiers

- **global_memory_order_unknown** at `feedback_target_writer_A/O1` / context C0: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **static_dispatch_runtime_memory_incomplete** at `feedback_dispatch_driver/O6` / context C4: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `feedback_dispatch_driver/O3` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `feedback_dispatch_driver/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **call_target_residual_unknown** at `feedback_dispatch_driver/O6` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `feedback_dispatch_driver/O2` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `feedback_dispatch_driver/O5` / G3 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
