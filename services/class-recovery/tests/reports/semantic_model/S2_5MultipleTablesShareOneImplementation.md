# S2_5MultipleTablesShareOneImplementation

Two object views use different immutable tables and different physical update slots. Both selected slots point to one implementation entry, so the model must preserve table, slot, callsite, and implementation identity without claiming that the receiver types are nominally equal.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S2.5_distinct_tables_shared_implementation` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 3 / 18 / 26 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 5 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 0 |
| Relations / fields / type uses / frontiers | 46 / 7 / 38 / 6 |
| Source instructions / exact encodings / observed bytes | 18 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `dispatch_view_b` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `shared_table_update` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `dispatch_view_a` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-b4b597187ac0493d...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-aa9e0df56a21e8ca...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-683c18ea9e86d6c5...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 64 B / 4 / 8 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0xd41000 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd41008 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd41100 (absolute fallback)` | 24 B | `gdf-machine-data-region-sha256-v1-9d908ecfb6b256de...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1a0c8572f1e47d43...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0xd41200 (absolute fallback)` | 24 B | `gdf-machine-data-region-sha256-v1-9d908ecfb6b256de...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1a0c8572f1e47d43...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0xd41000 (absolute fallback)` | 8 B | absolute | `ram:0xd41100 (absolute fallback)` | 0 |
| `ram:0xd41008 (absolute fallback)` | 8 B | absolute | `ram:0xd41200 (absolute fallback)` | 0 |
| `ram:0xd41100 (absolute fallback)` | 8 B | absolute | `ram:0xd42100 (absolute fallback)` | 0 |
| `ram:0xd41108 (absolute fallback)` | 8 B | absolute | `ram:0xd42000 (absolute fallback)` | 0 |
| `ram:0xd41110 (absolute fallback)` | 8 B | absolute | `ram:0xd42200 (absolute fallback)` | 0 |
| `ram:0xd41200 (absolute fallback)` | 8 B | absolute | `ram:0xd42300 (absolute fallback)` | 0 |
| `ram:0xd41208 (absolute fallback)` | 8 B | absolute | `ram:0xd42000 (absolute fallback)` | 0 |
| `ram:0xd41210 (absolute fallback)` | 8 B | absolute | `ram:0xd42400 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `dispatch_view_b` at `ram:0xd40100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `shared_table_update` at `ram:0xd42000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `dispatch_view_a` at `ram:0xd40000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F0/O5 | shared_table_update | `ram:0xd42000` | 3 | yes | yes |
| F2/O5 | shared_table_update | `ram:0xd42000` | 3 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F0/O1 | F0/O5 | `ram:0xd41008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:0d6887367e8f...` | absolute relocation |
| F0/O3 | F0/O5 | `ram:0xd41208` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:78d00573290a...` | absolute relocation |
| F2/O1 | F2/O5 | `ram:0xd41000` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:9b2891fb056e...` | absolute relocation |
| F2/O3 | F2/O5 | `ram:0xd41108` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:d38b702f3771...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F0/O5"])
  STATIC_FLOW_0_0["dispatch_view_b/O1 / LOAD"]
  STATIC_FLOW_0_1["dispatch_view_b/O2 / INT_ADD"]
  STATIC_FLOW_0_0 -->|SSA dependency / must| STATIC_FLOW_0_1
  STATIC_FLOW_0_1["dispatch_view_b/O2 / INT_ADD"]
  STATIC_FLOW_0_2["dispatch_view_b/O3 / LOAD"]
  STATIC_FLOW_0_1 -->|SSA dependency / must| STATIC_FLOW_0_2
  STATIC_FLOW_0_2["dispatch_view_b/O3 / LOAD"]
  STATIC_FLOW_0_4["dispatch_view_b/O5 / CALLIND"]
  STATIC_FLOW_0_2 -->|indirect target / must| STATIC_FLOW_0_4
  STATIC_READ_0_0["ram:0xd41008 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_0
  STATIC_READ_0_1["ram:0xd41208 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_2
  STATIC_TARGET_0_0(["ram:0xd42000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_1(["CALLIND F2/O5"])
  STATIC_FLOW_1_30["dispatch_view_a/O1 / LOAD"]
  STATIC_FLOW_1_31["dispatch_view_a/O2 / INT_ADD"]
  STATIC_FLOW_1_30 -->|SSA dependency / must| STATIC_FLOW_1_31
  STATIC_FLOW_1_31["dispatch_view_a/O2 / INT_ADD"]
  STATIC_FLOW_1_32["dispatch_view_a/O3 / LOAD"]
  STATIC_FLOW_1_31 -->|SSA dependency / must| STATIC_FLOW_1_32
  STATIC_FLOW_1_32["dispatch_view_a/O3 / LOAD"]
  STATIC_FLOW_1_34["dispatch_view_a/O5 / CALLIND"]
  STATIC_FLOW_1_32 -->|indirect target / must| STATIC_FLOW_1_34
  STATIC_READ_1_0["ram:0xd41000 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_0 -->|image bytes consumed by LOAD| STATIC_FLOW_1_30
  STATIC_READ_1_1["ram:0xd41108 / 8 byte(s) / absolute relocation"]
  STATIC_READ_1_1 -->|image bytes consumed by LOAD| STATIC_FLOW_1_32
  STATIC_TARGET_1_0(["ram:0xd42000"])
  STATIC_TARGET_1_0 --> STATIC_CALL_1
  STATIC_UNKNOWN_1(["residual unknown target"])
  STATIC_CALL_1 -.-> STATIC_UNKNOWN_1
```

## Function dispatch_view_a

Entry: `ram:0xd40000`; graph revision: 1; operations: 6; values: 8.

### Independent source-model oracle

```c
struct fx_VirtualSlotTable {
    codeptr destroy; // +0x00
    codeptr update;  // +0x08
    codeptr self;    // +0x10
};
u64 fx_shared_noop_update(addr self, u32 dt) { return read64(self + 8) + dt; }
static fx_VirtualSlotTable VT_SIBLING_A = {fx_a_destroy, fx_shared_noop_update, fx_a_self};
static fx_VirtualSlotTable VT_SIBLING_B = {fx_b_destroy, fx_shared_noop_update, fx_b_self};
u64 fx_dispatch_sibling_a(void) { return call_indirect(read64(read64(0xD41000) + 8), 0xD41000); }
u64 fx_dispatch_sibling_b(void) { return call_indirect(read64(read64(0xD41008) + 8), 0xD41008); }

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd40000 | 0 | LOAD | unique:0xd40100:8 | const:0x1:8, const:0xd41000:8 |
| ram:0xd40001 | 0 | INT_ADD | unique:0xd40108:8 | unique:0xd40100:8, const:0x8:8 |
| ram:0xd40002 | 0 | LOAD | unique:0xd40110:8 | const:0x1:8, unique:0xd40108:8 |
| ram:0xd40003 | 0 | COPY | register:0x8:8 | const:0xd41000:8 |
| ram:0xd40004 | 0 | CALLIND | - | unique:0xd40110:8 |
| ram:0xd40005 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |
| 2 | 3 | 8 bytes | read | 8 | no |

## Function dispatch_view_b

Entry: `ram:0xd40100`; graph revision: 2; operations: 6; values: 8.

### Independent source-model oracle

```c
u64 fx_dispatch_sibling_b(void) {
    return call_indirect(read64(read64(0xD41008) + 8), 0xD41008);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd40100 | 0 | LOAD | unique:0xd40200:8 | const:0x1:8, const:0xd41008:8 |
| ram:0xd40101 | 0 | INT_ADD | unique:0xd40208:8 | unique:0xd40200:8, const:0x8:8 |
| ram:0xd40102 | 0 | LOAD | unique:0xd40210:8 | const:0x1:8, unique:0xd40208:8 |
| ram:0xd40103 | 0 | COPY | register:0x8:8 | const:0xd41008:8 |
| ram:0xd40104 | 0 | CALLIND | - | unique:0xd40210:8 |
| ram:0xd40105 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |
| 2 | 3 | 8 bytes | read | 8 | no |

## Function shared_table_update

Entry: `ram:0xd42000`; graph revision: 3; operations: 6; values: 10.

### Independent source-model oracle

```c
u64 fx_shared_noop_update(addr self, u32 dt) {
    return read64(self + 8) + dt;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd42000 | 0 | INT_ADD | unique:0xd42100:8 | register:0x8:8, const:0x8:8 |
| ram:0xd42001 | 0 | LOAD | unique:0xd42108:8 | const:0x1:8, unique:0xd42100:8 |
| ram:0xd42002 | 0 | INT_ZEXT | unique:0xd42110:8 | register:0x10:4 |
| ram:0xd42003 | 0 | INT_ADD | unique:0xd42118:8 | unique:0xd42108:8, unique:0xd42110:8 |
| ram:0xd42004 | 0 | COPY | register:0x0:8 | unique:0xd42118:8 |
| ram:0xd42005 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O9 (F0/V4), O11 (F0/V6) |
| 1 | O23 (F1/V4), O24 (F1/V5) |
| 2 | O39 (F2/V4), O41 (F2/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O11 | `copy.same-width.bits.v1` |
| 1 | O23, O24 | `copy.same-width.bits.v1` |
| 2 | O39, O41 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | may | prior row #2 / original machine field #2 / source guard context C1 `true` via call O5 / actual O4 / delta 0 |
| G1 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G2 | 8 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | must | machine observation |
| G3 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C2: true)<br/>data pointer (unspecified width, must, C2: true) | `true` | must | machine observation |
| G3 | 8 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | may | prior row #2 / original machine field #2 / source guard context C1 `true` via call O5 / actual O4 / delta 0 |
| G4 | 8 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G3 | 2 | yes | +0x0/8B / R / data pointer<br>+0x8/8B / R / integer | F0, F3, F5, F6 |
| S1 | G1, G4 | 1 | yes | +0x8/8B / R / code pointer | F1, F4 |
| S2 | G2 | 1 | yes | +0x8/8B / R / integer | F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0xd41008 | - | must |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | absolute addressed storage | ram:0xd41000 | - | must |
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
| `O6 (dispatch_view_b / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (dispatch_view_b / op3)` |
| `O6 (dispatch_view_b / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (dispatch_view_b / op3)` |
| `O7 (dispatch_view_b / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (dispatch_view_b / op3)` |
| `O7 (dispatch_view_b / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (dispatch_view_b / op3)` |
| `O25 (shared_table_update / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (shared_table_update / op2)` |
| `O25 (shared_table_update / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (shared_table_update / op2)` |
| `O20 (shared_table_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O15 (shared_table_update / op2)` |
| `O20 (shared_table_update / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O15 (shared_table_update / op2)` |
| `O36 (dispatch_view_a / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O32 (dispatch_view_a / op3)` |
| `O36 (dispatch_view_a / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O32 (dispatch_view_a / op3)` |
| `O37 (dispatch_view_a / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O32 (dispatch_view_a / op3)` |
| `O37 (dispatch_view_a / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O32 (dispatch_view_a / op3)` |
| `O22 (shared_table_update / V3)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O16 (shared_table_update / op3)` |
| `O28 (shared_table_update / V9)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O16 (shared_table_update / op3)` |
| `O23 (shared_table_update / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O17 (shared_table_update / op4)` |
| `O21 (shared_table_update / V2)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O17 (shared_table_update / op4)` |
| `O22 (shared_table_update / V3)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O17 (shared_table_update / op4)` |
| `O7 (dispatch_view_b / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (dispatch_view_b / op3)` |
| `O8 (dispatch_view_b / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (dispatch_view_b / op5)` |
| `O20 (shared_table_update / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (shared_table_update / op2)` |
| `O37 (dispatch_view_a / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O32 (dispatch_view_a / op3)` |
| `O38 (dispatch_view_a / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O34 (dispatch_view_a / op5)` |
| `O9 (dispatch_view_b / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0888b201631e3b2a2d80db44cf9681a6f1b130e9397effa188143976ae89a05d,op=5) && (true)` | `O4 (dispatch_view_b / op5)` |
| `O39 (dispatch_view_a / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-f031456a17158ffaf287d66d75f1c47d5191b8277cac4683e7df5ec0186dd6a9,op=5) && (true)` | `O34 (dispatch_view_a / op5)` |
| `O6 (dispatch_view_b / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (dispatch_view_b / op3)` |
| `O25 (shared_table_update / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O15 (shared_table_update / op2)` |
| `O36 (dispatch_view_a / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O32 (dispatch_view_a / op3)` |
| `O11 (dispatch_view_b / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-0888b201631e3b2a2d80db44cf9681a6f1b130e9397effa188143976ae89a05d,op=5) && (true)` | `O3 (dispatch_view_b / op4)` |
| `O41 (dispatch_view_a / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-f031456a17158ffaf287d66d75f1c47d5191b8277cac4683e7df5ec0186dd6a9,op=5) && (true)` | `O33 (dispatch_view_a / op4)` |
| `O9 (dispatch_view_b / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-0888b201631e3b2a2d80db44cf9681a6f1b130e9397effa188143976ae89a05d,op=5) && (true)` | `O4 (dispatch_view_b / op5)` |
| `O39 (dispatch_view_a / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-f031456a17158ffaf287d66d75f1c47d5191b8277cac4683e7df5ec0186dd6a9,op=5) && (true)` | `O34 (dispatch_view_a / op5)` |
| `O11 (dispatch_view_b / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-0888b201631e3b2a2d80db44cf9681a6f1b130e9397effa188143976ae89a05d,op=5) && (true)` | `O3 (dispatch_view_b / op4)` |
| `O41 (dispatch_view_a / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-f031456a17158ffaf287d66d75f1c47d5191b8277cac4683e7df5ec0186dd6a9,op=5) && (true)` | `O33 (dispatch_view_a / op4)` |
| `O24 (shared_table_update / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O18 (shared_table_update / op5)` |
| `O6 (dispatch_view_b / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O0 (dispatch_view_b / op1)` |
| `O6 (dispatch_view_b / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O0 (dispatch_view_b / op1)` |
| `O36 (dispatch_view_a / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C2 / `true` | `O30 (dispatch_view_a / op1)` |
| `O36 (dispatch_view_a / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C2 / `true` | `O30 (dispatch_view_a / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / shared_table_update / G2 +0x8 / 8 bytes / operation shared_table_update O2 / constant address / original guard C1 `true` | field #5 / dispatch_view_b / G0 +0x8 / 8 bytes (delta +0x0, may; constant address; context C8: true) | dispatch_view_b O4 -> shared_table_update O6 | C3 / dispatch_view_b / `callsite(psm-function-sha256-v1-0888b201631e3b2a2d80db44cf9681a6f1b130e9397effa188143976ae89a05d,op=5) && (true)` |
| field #2 / local observation / shared_table_update / G2 +0x8 / 8 bytes / operation shared_table_update O2 / constant address / original guard C1 `true` | field #6 / dispatch_view_a / G3 +0x8 / 8 bytes (delta +0x0, may; constant address; context C9: true) | dispatch_view_a O4 -> shared_table_update O6 | C4 / dispatch_view_a / `callsite(psm-function-sha256-v1-f031456a17158ffaf287d66d75f1c47d5191b8277cac4683e7df5ec0186dd6a9,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O25 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O25 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C8 | C1 | shared_table_update / F1 | `true` |
| C8 | C3 | dispatch_view_b / F0 | `callsite(psm-function-sha256-v1-0888b201631e3b2a2d80db44cf9681a6f1b130e9397effa188143976ae89a05d,op=5) && (true)` |
| C9 | C1 | shared_table_update / F1 | `true` |
| C9 | C4 | dispatch_view_a / F2 | `callsite(psm-function-sha256-v1-f031456a17158ffaf287d66d75f1c47d5191b8277cac4683e7df5ec0186dd6a9,op=5) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O44 | F0 | `register:0x10:4` |
| O45 | F2 | `register:0x10:4` |
```mermaid
flowchart LR
  O6["F0 / V1"]
  O7["F0 / V2"]
  O8["F0 / V3"]
  O9["F0 / V4"]
  O10["F0 / V5"]
  O11["F0 / V6"]
  O12["F0 / V7"]
  O20["F1 / V1"]
  O21["F1 / V2"]
  O22["F1 / V3"]
  O23["F1 / V4"]
  O24["F1 / V5"]
  O25["F1 / V6"]
  O26["F1 / V7"]
  O27["F1 / V8"]
  O28["F1 / V9"]
  O36["F2 / V1"]
  O37["F2 / V2"]
  O38["F2 / V3"]
  O39["F2 / V4"]
  O40["F2 / V5"]
  O41["F2 / V6"]
  O42["F2 / V7"]
  O44["F0 / implicit input register:0x10:4"]
  O45["F2 / implicit input register:0x10:4"]
  O6 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O25 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O20
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O32| O37
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O11 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O9
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O15| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O15| O21
  O28 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O16| O22
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O23
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O23
  O23 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O18| O24
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O36
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O36
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O37
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O31| O37
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O38
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O32| O38
  O41 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O33| O39
  O9 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O25
  O9 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O25
  O44 -.->|call argument / call argument transfer / 0..32 to 0..32 / c3 / boundary O4| O28
  O44 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c3 / boundary O4| O28
  O39 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O34| O25
  O39 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O34| O25
  O45 -.->|call argument / call argument transfer / 0..32 to 0..32 / c4 / boundary O34| O28
  O45 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c4 / boundary O34| O28
  O11 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O9
  O41 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O33| O39
  O9 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O25
  O39 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O34| O25
  O6 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O25 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O20
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O32| O37
  O6 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O25 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O20
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O37
  O6 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O25 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O14| O20
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O37
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +8 bytes | address calculation | O25 | unspecified | O20 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O37 | unspecified | 2 | `true` | must | 32 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O12 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O10 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O7 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O11 | [0,64) | O9 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O25 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O26 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O27 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | zero extension | O28 | unspecified | O22 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O21 | unspecified | O23 | unspecified | - | `true` | may | 17 |
| computed dependency | computed | O22 | unspecified | O23 | unspecified | - | `true` | may | 17 |
| exact bits | exact identity | O23 | [0,64) | O24 | [0,64) | - | `true` | must | 18 |
| computed dependency | address calculation | O40 | unspecified | O36 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O41 | unspecified | O36 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O36 | unspecified | O37 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O42 | unspecified | O37 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O40 | unspecified | O38 | unspecified | - | `true` | may | 32 |
| computed dependency | address calculation | O37 | unspecified | O38 | unspecified | - | `true` | may | 32 |
| exact bits | exact identity | O41 | [0,64) | O39 | [0,64) | - | `true` | must | 33 |
| call argument | call argument transfer | O9 | [0,64) | O25 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O9 | [0,64) | O25 | [0,64) | 3 | `true` | may | 4 |
| call argument | call argument transfer | O44 | [0,32) | O28 | [0,32) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O44 | [0,32) | O28 | [0,32) | 3 | `true` | may | 4 |
| call argument | call argument transfer | O39 | [0,64) | O25 | [0,64) | 4 | `true` | may | 34 |
| exact bits | call argument transfer | O39 | [0,64) | O25 | [0,64) | 4 | `true` | may | 34 |
| call argument | call argument transfer | O45 | [0,32) | O28 | [0,32) | 4 | `true` | may | 34 |
| exact bits | call argument transfer | O45 | [0,32) | O28 | [0,32) | 4 | `true` | may | 34 |
| same object | exact identity | O11 | [0,64) | O9 | [0,64) | - | `true` | must | 3 |
| same object | exact identity | O41 | [0,64) | O39 | [0,64) | - | `true` | must | 33 |
| same object | call argument transfer | O9 | [0,64) | O25 | [0,64) | 3 | `true` | may | 4 |
| same object | call argument transfer | O39 | [0,64) | O25 | [0,64) | 4 | `true` | may | 34 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +8 bytes | address calculation | O25 | unspecified | O20 | unspecified | 1 | `true` | must | 15 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O37 | unspecified | 2 | `true` | must | 32 |
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O25 | unspecified | O20 | unspecified | 1 | `true` | must | 14 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O37 | unspecified | 2 | `true` | must | 31 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O25 | unspecified | O20 | unspecified | 1 | `true` | must | 14 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O37 | unspecified | 2 | `true` | must | 31 |

## Independent machine oracle

### MUST

- The object at 0xD41000 reaches table 0xD41100 and its +0x08 slot; the object at 0xD41008 reaches table 0xD41200 and its separate +0x08 slot.
- Both selected relocations resolve to the same installed `shared_table_update` function identity.
- The shared body reads receiver+0x08 and adds the 32-bit delta argument; the receiver-specific call facts remain separately addressable.

### MAY

- Each exact immutable-image path resolves its supported target, while residual unknown remains open for runtime changes or unmodeled dispatch alternatives.

### MUST NOT

- The two physical table identities or their selected slot identities are merged merely because they point to the same code address.
- Shared implementation reuse is treated as proof that both receiver views have the same nominal source type or inheritance relation.
- Two distinct virtual function implementations are invented for the two callsites even though their selected entry address is identical.

## Unresolved frontiers

- **call_target_residual_unknown** at `dispatch_view_b/O5` / context C3: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_residual_unknown** at `dispatch_view_a/O5` / context C4: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `dispatch_view_b/O1` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `dispatch_view_b/O3` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `dispatch_view_a/O1` / G3 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `dispatch_view_a/O3` / G4 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
