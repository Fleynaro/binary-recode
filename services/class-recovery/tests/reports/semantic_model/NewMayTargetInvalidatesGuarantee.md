# NewMayTargetInvalidatesGuarantee

One CALLIND executes in a loop. Its writable target slot is initialized from an exact image relocation to the preserving callee; that body writes the mutator address back to the slot. The canonical SSA PHI at the loop header merges the initial RAX target with the target reloaded on the backedge, so the same static callsite can reach the mutator on a later visit. The payload access remains visible under the historical kind == 1 branch, while the target/effect remainder stays open.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `late-may-target-invalidates-guarantee-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 28 / 36 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 8 / 10 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 45 / 8 / 34 / 16 |
| Source instructions / exact encodings / observed bytes | 12 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `late_may_target_mutator_B` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `late_may_target_preserving_A` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `late_may_target_driver` | 0 / 7 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-387c096f425008f7...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-be1e1fe0d467068f...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-99aad8abaf237516...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 16 B / 2 / 1 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x8a0200 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8a0300 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | writable, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8a0200 (absolute fallback)` | 8 B | absolute | `ram:0xd63100 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `late_may_target_mutator_B` at `ram:0xd63200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `late_may_target_preserving_A` at `ram:0xd63100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `late_may_target_driver` at `ram:0xd63000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O13 | late_may_target_mutator_B, late_may_target_preserving_A | `ram:0xd63100`, `ram:0xd63200` | 2 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F2/O7 | F2/O13 | `ram:0x8a0200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:a91650fde1a7...` | absolute relocation |
| F2/O22 | F2/O13 | `ram:0x8a0300` | 8 bytes | 8 / 8 bytes | not read-only, non-executable | none | `sha256:60c218e3385d...` | unresolved |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O13"])
  STATIC_FLOW_0_15["late_may_target_driver/O2 / STORE"]
  STATIC_FLOW_0_20["late_may_target_driver/O7 / LOAD"]
  STATIC_FLOW_0_15 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_20
  STATIC_FLOW_0_21["late_may_target_driver/O8 / STORE"]
  STATIC_FLOW_0_35["late_may_target_driver/O22 / LOAD"]
  STATIC_FLOW_0_21 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_35
  STATIC_READ_0_0["ram:0x8a0200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_20
  STATIC_READ_0_1["ram:0x8a0300 / 8 byte(s) / unresolved"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_35
  STATIC_TARGET_0_0(["ram:0xd63100"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_TARGET_0_1(["ram:0xd63200"])
  STATIC_TARGET_0_1 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function late_may_target_driver

Entry: `ram:0xd63000`; graph revision: 1; operations: 23; values: 27.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int payload; };
void driver(MutableTag *object) {
    object->kind = 1;
    if (object->kind == 1) {
        void **dispatch_slot = (void **)0x8a0300;
        *dispatch_slot = *(void **)0x8a0200; // The image relocation initially selects A.
        do { ((void (*)(MutableTag *))*dispatch_slot)(object); } while (repeat_once);
        consume(object->payload);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd63000 | 0 | INT_ADD | unique:0xd63100:8 | register:0x8:8, const:0x0:8 |
| ram:0xd63000 | 1 | STORE | - | const:0x1:8, unique:0xd63100:8, const:0x1:4 |
| ram:0xd63000 | 2 | LOAD | unique:0xd63108:4 | const:0x1:8, unique:0xd63100:8 |
| ram:0xd63000 | 3 | INT_EQUAL | unique:0xd6310c:1 | unique:0xd63108:4, const:0x1:4 |
| ram:0xd63000 | 4 | CBRANCH | - | const:0xd63003:8, unique:0xd6310c:1 |
| ram:0xd63001 | 0 | RETURN | - | const:0x0:8 |
| ram:0xd63003 | 0 | LOAD | register:0x0:8 | const:0x1:8, const:0x8a0200:8 |
| ram:0xd63003 | 1 | STORE | - | const:0x1:8, const:0x8a0300:8, register:0x0:8 |
| ram:0xd63003 | 2 | COPY | unique:0xd63110:8 | register:0x8:8 |
| ram:0xd63003 | 3 | COPY | register:0x18:8 | const:0x0:8 |
| ram:0xd63003 | 4 | BRANCH | - | const:0xd63004:8 |
| ram:0xd63004 | 0 | COPY | register:0x8:8 | unique:0xd63110:8 |
| ram:0xd63004 | 1 | CALLIND | - | register:0x0:8 |
| ram:0xd63005 | 0 | INT_EQUAL | unique:0xd63130:1 | register:0x18:8, const:0x0:8 |
| ram:0xd63005 | 1 | INT_ADD | unique:0xd63138:8 | register:0x18:8, const:0x1:8 |
| ram:0xd63005 | 2 | COPY | register:0x18:8 | unique:0xd63138:8 |
| ram:0xd63005 | 3 | CBRANCH | - | const:0xd63008:8, unique:0xd63130:1 |
| ram:0xd63006 | 0 | COPY | register:0x8:8 | unique:0xd63110:8 |
| ram:0xd63006 | 1 | INT_ADD | unique:0xd63140:8 | register:0x8:8, const:0x8:8 |
| ram:0xd63006 | 2 | LOAD | unique:0xd63148:4 | const:0x1:8, unique:0xd63140:8 |
| ram:0xd63006 | 3 | RETURN | - | const:0x0:8 |
| ram:0xd63008 | 0 | LOAD | register:0x0:8 | const:0x1:8, const:0x8a0300:8 |
| ram:0xd63008 | 1 | BRANCH | - | const:0xd63004:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4 / loop header"]
  B_F0_5["block 5"]
  B_F0_6["block 6"]
  B_F0_7["block 7"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / unconditional| B_F0_4
  B_F0_4 -->|e5 / unconditional| B_F0_5
  B_F0_5 -->|e6 / guarded| B_F0_7
  B_F0_5 -->|e7 / guarded| B_F0_6
  B_F0_7 -->|e8 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:14037256:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v3[unique:14037256:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |
| 5 | 4 | 5 | `true` | no |
| 6 | 5 | 7 | `value:v1[register:24:8] == const:0:8` | no |
| 7 | 5 | 6 | `value:v1[register:24:8] != const:0:8` | no |
| 8 | 7 | 4 | `true` | yes |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | write | 0 | no |
| 2 | 3 | 4 bytes | read | 0 | no |
| 3 | 7 | 8 bytes | read | 0 | no |
| 4 | 8 | 8 bytes | write | 0 | no |
| 5 | 20 | 4 bytes | read | 8 | yes |
| 6 | 22 | 8 bytes | read | 0 | yes |

## Function late_may_target_preserving_A

Entry: `ram:0xd63100`; graph revision: 2; operations: 2; values: 4.

### Independent source-model oracle

```c
void preserving_target(MutableTag *object) {
    feedback_slot = mutating_target;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd63100 | 0 | STORE | - | const:0x1:8, const:0x8a0300:8, const:0xd63200:8 |
| ram:0xd63101 | 0 | RETURN | - | const:0x0:8 |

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

## Function late_may_target_mutator_B

Entry: `ram:0xd63200`; graph revision: 3; operations: 3; values: 5.

### Independent source-model oracle

```c
void mutating_target_B(MutableTag *object) {
    object->kind = 2;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd63200 | 0 | INT_ADD | unique:0xd63300:8 | register:0x8:8, const:0x0:8 |
| ram:0xd63201 | 0 | STORE | - | const:0x1:8, unique:0xd63300:8, const:0x2:4 |
| ram:0xd63202 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 0 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O42 (F2/V6), O52 (F2/V16) |
| 1 | O43 (F2/V7), O53 (F2/V17) |
| 2 | O44 (F2/V8), O48 (F2/V12), O60 (F2/V24) |
| 3 | O46 (F2/V10), O47 (F2/V11) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O37, O46, O47 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1 | O42, O52 | `copy.same-width.bits.v1` |
| 2 | O43, O53 | `copy.same-width.bits.v1` |
| 3 | O44, O48, O60 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |
| G4 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |
| G5 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `unknown(cfg_path)` | unknown | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/4B / W | F0 |
| S1 | G1 | 1 | yes | +0x0/8B / W | F1, F5 |
| S2 | G2 | 1 | yes | +0x0/4B / RW / integer | F2, F3 |
| S3 | G3, G5 | 1 | no | +0x0/8B / R | F4, F7 |
| S4 | G4 | 1 | no | +0x8/4B / R | F6 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | absolute addressed storage | ram:0x8a0300 | - | must |
| G2 | unknown origin | - | - | unknown |
| G3 | absolute addressed storage | ram:0x8a0200 | - | must |
| G4 | unknown origin | - | - | unknown |
| G5 | absolute addressed storage | ram:0x8a0300 | - | must |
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
| `O4 (late_may_target_mutator_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (late_may_target_mutator_B / op2)` |
| `O4 (late_may_target_mutator_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (late_may_target_mutator_B / op2)` |
| `O3 (late_may_target_mutator_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (late_may_target_mutator_B / op2)` |
| `O3 (late_may_target_mutator_B / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (late_may_target_mutator_B / op2)` |
| `O52 (late_may_target_driver / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O15 (late_may_target_driver / op2)` |
| `O52 (late_may_target_driver / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O15 (late_may_target_driver / op2)` |
| `O38 (late_may_target_driver / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O15 (late_may_target_driver / op2)` |
| `O38 (late_may_target_driver / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O15 (late_may_target_driver / op2)` |
| `O52 (late_may_target_driver / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O16 (late_may_target_driver / op3)` |
| `O52 (late_may_target_driver / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O16 (late_may_target_driver / op3)` |
| `O38 (late_may_target_driver / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O16 (late_may_target_driver / op3)` |
| `O38 (late_may_target_driver / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O16 (late_may_target_driver / op3)` |
| `O60 (late_may_target_driver / V24)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C4 / `unknown(cfg_path)` | `O33 (late_may_target_driver / op20)` |
| `O60 (late_may_target_driver / V24)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C4 / `unknown(cfg_path)` | `O33 (late_may_target_driver / op20)` |
| `O49 (late_may_target_driver / V13)` | data pointer | 64 bits | whole value | lower alternative | none | unknown | C4 / `unknown(cfg_path)` | `O33 (late_may_target_driver / op20)` |
| `O49 (late_may_target_driver / V13)` | data pointer | 64 bits | whole value | upper requirement | none | unknown | C4 / `unknown(cfg_path)` | `O33 (late_may_target_driver / op20)` |
| `O40 (late_may_target_driver / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O17 (late_may_target_driver / op4)` |
| `O39 (late_may_target_driver / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O17 (late_may_target_driver / op4)` |
| `O40 (late_may_target_driver / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O18 (late_may_target_driver / op5)` |
| `O45 (late_may_target_driver / V9)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O27 (late_may_target_driver / op14)` |
| `O37 (late_may_target_driver / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O27 (late_may_target_driver / op14)` |
| `O46 (late_may_target_driver / V10)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O28 (late_may_target_driver / op15)` |
| `O37 (late_may_target_driver / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O28 (late_may_target_driver / op15)` |
| `O45 (late_may_target_driver / V9)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O30 (late_may_target_driver / op17)` |
| `O3 (late_may_target_mutator_B / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (late_may_target_mutator_B / op2)` |
| `O38 (late_may_target_driver / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O15 (late_may_target_driver / op2)` |
| `O38 (late_may_target_driver / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O16 (late_may_target_driver / op3)` |
| `O49 (late_may_target_driver / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | unknown | C4 / `unknown(cfg_path)` | `O33 (late_may_target_driver / op20)` |
| `O61 (late_may_target_driver / V25)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O26 (late_may_target_driver / op13)` |
| `O42 (late_may_target_driver / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O22 (late_may_target_driver / op9)` |
| `O4 (late_may_target_mutator_B / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (late_may_target_mutator_B / op2)` |
| `O52 (late_may_target_driver / V16)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O15 (late_may_target_driver / op2)` |
| `O52 (late_may_target_driver / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O15 (late_may_target_driver / op2)` |
| `O47 (late_may_target_driver / V11)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O29 (late_may_target_driver / op16)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / late_may_target_mutator_B / G0 +0x0 / 4 bytes / operation late_may_target_mutator_B O2 / constant address / original guard C0 `true` | — | late_may_target_driver O8 -> late_may_target_mutator_B O2 | C10 / late_may_target_driver / `callsite(psm-function-sha256-v1-8d8c10fdb7ced5cb839957e44b3260040252fdb8945d811c21fbae57eb0a6324,op=13) && (unknown(widened:(true && value:v3[unique:slot1:4] == const:1:4)))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | - | B1 | e2 | `==` | O39 (32) | O55 (32) | O17 | may |
| C4 | 0 | partial | F2 | - | B1 | e2 | `==` | O39 (32) | O55 (32) | O17 | unknown |
| C4 | 0 | partial | F2 | - | B5 | e7 | `!=` | O37 (64) | O53 (64) | O27 | unknown |
| C4 | 1 | partial | F2 | - | B5 | e7 | `!=` | O37 (64) | O53 (64) | O27 | unknown |
| C5 | 0 | partial | F2 | - | B1 | e2 | `==` | O39 (32) | O55 (32) | O17 | unknown |
| C5 | 0 | partial | F2 | - | B5 | e6 | `==` | O37 (64) | O53 (64) | O27 | unknown |
| C5 | 1 | partial | F2 | - | B5 | e6 | `==` | O37 (64) | O53 (64) | O27 | unknown |
| C6 | 0 | partial | F2 | O60 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | partial | F2 | O60 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | partial | F2 | O61 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | partial | F2 | O61 | - | - | No typed atoms | - | - | - | - |
| C10 | 0 | partial | F2 | O39 | B1 | e2 | `==` | O39 (32) | O55 (32) | O17 | unknown |
| C10 | 1 | partial | F2 | O39 | - | - | No typed atoms | - | - | - | - |
| C11 | 0 | partial | F2 | O39 | B1 | e2 | `==` | O39 (32) | O55 (32) | O17 | unknown |
| C11 | 1 | partial | F2 | O39 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O11["F1 / V2"]
  O12["F1 / V3"]
  O37["F2 / V1"]
  O38["F2 / V2"]
  O39["F2 / V3"]
  O40["F2 / V4"]
  O41["F2 / V5"]
  O42["F2 / V6"]
  O43["F2 / V7"]
  O44["F2 / V8"]
  O45["F2 / V9"]
  O46["F2 / V10"]
  O47["F2 / V11"]
  O48["F2 / V12"]
  O49["F2 / V13"]
  O50["F2 / V14"]
  O51["F2 / V15"]
  O52["F2 / V16"]
  O53["F2 / V17"]
  O54["F2 / V18"]
  O55["F2 / V19"]
  O57["F2 / V21"]
  O58["F2 / V22"]
  O60["F2 / V24"]
  O61["F2 / V25"]
  O63["F2 / V27"]
  O4 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O52 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O15| O38
  O52 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O16| O38
  O11 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O58
  O48 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O33| O49
  O12 -.->|exact bits / memory load / 0..64 to 0..64 / c- / boundary O35| O51
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O38
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O38
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O39
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O39
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O40
  O55 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O40
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O41
  O57 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O41
  O52 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O22| O42
  O53 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O23| O43
  O60 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O25| O44
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O45
  O53 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O45
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O28| O46
  O37 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O28| O46
  O54 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O28| O46
  O46 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O29| O47
  O60 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O31| O48
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O49
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O49
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O33| O50
  O49 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O33| O50
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O51
  O58 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O51
  O42 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c6 / boundary O60| O60
  O60 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c7 / boundary O60| O60
  O41 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c8 / boundary O61| O61
  O51 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c9 / boundary O61| O61
  O44 -.->|call argument / call argument transfer / 0..64 to 0..64 / c10 / boundary O26| O4
  O44 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c10 / boundary O26| O4
  O47 -.->|call return / call return transfer / 0..64 to 0..64 / c11 / boundary O26| O37
  O47 -.->|exact bits / call return transfer / 0..64 to 0..64 / c11 / boundary O26| O37
  O43 -.->|call return / call return transfer / 0..64 to 0..64 / c11 / boundary O26| O37
  O43 -.->|exact bits / call return transfer / 0..64 to 0..64 / c11 / boundary O26| O37
  O52 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O22| O42
  O4 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O52 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O14| O38
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O52 | unspecified | O38 | unspecified | 2 | `true` | must | 15 |
| address expression / delta +0 bytes | address calculation | O52 | unspecified | O38 | unspecified | 2 | `true` | must | 16 |
| same object | unspecified | O11 | unspecified | O58 | unspecified | - | `true` | must | - |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O49 | unspecified | 4 | `unknown(cfg_path)` | unknown | 33 |
| exact bits | memory load | O12 | [0,64) | O51 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 35 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O52 | unspecified | O38 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O53 | unspecified | O38 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O54 | unspecified | O39 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O38 | unspecified | O39 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O39 | unspecified | O40 | unspecified | - | `true` | may | 17 |
| computed dependency | computed | O55 | unspecified | O40 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O54 | unspecified | O41 | unspecified | - | `true` | may | 20 |
| computed dependency | memory load | O57 | unspecified | O41 | unspecified | - | `true` | may | 20 |
| exact bits | exact identity | O52 | [0,64) | O42 | [0,64) | - | `true` | must | 22 |
| exact bits | exact identity | O53 | [0,64) | O43 | [0,64) | - | `true` | must | 23 |
| exact bits | exact identity | O60 | [0,64) | O44 | [0,64) | - | `true` | must | 25 |
| computed dependency | computed | O37 | unspecified | O45 | unspecified | - | `true` | may | 27 |
| computed dependency | computed | O53 | unspecified | O45 | unspecified | - | `true` | may | 27 |
| computed dependency | computed | O37 | unspecified | O46 | unspecified | - | `true` | may | 28 |
| semantic quantity | computed | O37 | unspecified | O46 | unspecified | - | `true` | hypothesis | 28 |
| computed dependency | computed | O54 | unspecified | O46 | unspecified | - | `true` | may | 28 |
| exact bits | exact identity | O46 | [0,64) | O47 | [0,64) | - | `true` | must | 29 |
| exact bits | exact identity | O60 | [0,64) | O48 | [0,64) | - | `true` | must | 31 |
| computed dependency | address calculation | O48 | unspecified | O49 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O63 | unspecified | O49 | unspecified | - | `true` | may | 32 |
| computed dependency | memory load | O54 | unspecified | O50 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O49 | unspecified | O50 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O54 | unspecified | O51 | unspecified | - | `true` | may | 35 |
| computed dependency | memory load | O58 | unspecified | O51 | unspecified | - | `true` | may | 35 |
| PHI alternative | PHI alternative | O42 | unspecified | O60 | unspecified | 6 | `true` | may | 60 |
| PHI alternative | PHI alternative | O60 | unspecified | O60 | unspecified | 7 | `true` | may | 60 |
| PHI alternative | PHI alternative | O41 | unspecified | O61 | unspecified | 8 | `true` | may | 61 |
| PHI alternative | PHI alternative | O51 | unspecified | O61 | unspecified | 9 | `true` | may | 61 |
| call argument | call argument transfer | O44 | [0,64) | O4 | [0,64) | 10 | `unknown(widened:(true && value:v3[unique:slot1:4] == const:1:4))` | unknown | 26 |
| exact bits | call argument transfer | O44 | [0,64) | O4 | [0,64) | 10 | `unknown(widened:(true && value:v3[unique:slot1:4] == const:1:4))` | unknown | 26 |
| call return | call return transfer | O47 | [0,64) | O37 | [0,64) | 11 | `unknown(call_context_guard)` | unknown | 26 |
| exact bits | call return transfer | O47 | [0,64) | O37 | [0,64) | 11 | `unknown(call_context_guard)` | unknown | 26 |
| call return | call return transfer | O43 | [0,64) | O37 | [0,64) | 11 | `unknown(call_context_guard)` | unknown | 26 |
| exact bits | call return transfer | O43 | [0,64) | O37 | [0,64) | 11 | `unknown(call_context_guard)` | unknown | 26 |
| same object | exact identity | O52 | [0,64) | O42 | [0,64) | - | `true` | must | 22 |
| address expression / delta +0 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O52 | unspecified | O38 | unspecified | 2 | `true` | must | 14 |

## Independent machine oracle

### MUST

- The CALLIND target is a canonical PHI value joining the exact first target and the loop-carried reload.
- The one loop-carried CALLIND includes the initially selected preserving target and the later mutator.
- The mutating candidate is discovered automatically from A's interprocedural global STORE.
- The discovered B body writes the discriminator at +0x00/4, while the driver payload read remains at +0x08/4.
- No complete MUST current-state fact promotes the pre-loop kind=1 STORE across the open mutating call.

### MAY

- Known candidates remain MAY because the single loop-carried CALLIND retains residual unknown effects.
- Historical branch context survives even though current discriminator state is unresolved.

### MUST NOT

- The first candidate's preservation is treated as universal after a later mutator is discovered at the same static callsite.
- The tag STORE before dispatch is reported as complete current state after CALLIND.
- The unresolved candidate/effect remainder causes the observed payload field to disappear.

## Unresolved frontiers

- **lifetime_history_join_is_ambiguous** at `late_may_target_driver/O20` / G4 / context C4: The CFG merge combines paths with different possible lifetime-boundary histories. This field view keeps their observations queryable, but object-instance continuity is unknown.
- **field_guard_unresolved** at `late_may_target_driver/O20` / G4 / context C4: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **object_lifetime_may_have_changed** at `late_may_target_driver/O22` / G5 / context C5: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **lifetime_history_join_is_ambiguous** at `late_may_target_driver/O22` / G5 / context C5: The CFG merge combines paths with different possible lifetime-boundary histories. This field view keeps their observations queryable, but object-instance continuity is unknown.
- **field_guard_unresolved** at `late_may_target_driver/O22` / G5 / context C5: The memory access is below an unknown or widened CFG path predicate; its field location is grounded, but execution coverage is not.
- **no_dominating_exact_store** at `late_may_target_driver/O8` / context C3: Backward transparent value flow could not reach a complete source for the stored value.
- **global_memory_order_unknown** at `late_may_target_preserving_A/O1` / context C1: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **residual_call_target** at `late_may_target_driver/O8` / context C3: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **static_dispatch_runtime_memory_incomplete** at `late_may_target_driver/O13`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `late_may_target_driver/O13`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `late_may_target_driver/V1` / context C11 / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **unclassified_local_discriminator_guard** at `late_may_target_driver/V24` / G4 / bits [0,64): Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_memory_endianness** at `late_may_target_driver/O3` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `late_may_target_driver/O7` / G3 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `late_may_target_driver/O20` / G4 / context C4: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `late_may_target_driver/O22` / G5 / context C5: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
