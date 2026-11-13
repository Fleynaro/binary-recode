# VbtableRoutesResolveOneSharedVirtualBase

A virtual-inheritance diamond has two distinct base views whose vbptr/vbtable routes resolve to one shared virtual-base address. A virtual call then follows that resolved object's vptr and read-only table slot to a method that reads the shared field; source sketches are explanatory oracles only.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `vbtable-diamond-shared-virtual-base-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 2 / 31 / 38 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 11 / 8 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 101 / 12 / 74 / 10 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `vbtable_diamond_shared_virtual_base` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `virtual_base_shared_value` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-953f14a15ae7c7c8...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-550823089d521444...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-000590e375dc1ecd...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 416 B / 3 / 4 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x820000 (absolute fallback)` | 144 B | `gdf-machine-data-region-sha256-v1-81c611f35bff7949...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-348b50a55ec5ebad...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x860000 (absolute fallback)` | 264 B | `gdf-machine-data-region-sha256-v1-cd6cc9169a0c007c...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-5062384c181a574b...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x860200 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-af5570f5a1810b7a...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-ac43473c7e7faea1...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x820008 (absolute fallback)` | 8 B | absolute | `ram:0x860000 (absolute fallback)` | 0 |
| `ram:0x820040 (absolute fallback)` | 8 B | absolute | `ram:0x860200 (absolute fallback)` | 0 |
| `ram:0x820058 (absolute fallback)` | 8 B | absolute | `ram:0x860100 (absolute fallback)` | 0 |
| `ram:0x860200 (absolute fallback)` | 8 B | absolute | `ram:0xd31000 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `vbtable_diamond_shared_virtual_base` at `ram:0xd30000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `virtual_base_shared_value` at `ram:0xd31000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| vbtable_diamond_shared_virtual_base | `ram:0x820000` | 144 | `000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| vbtable_diamond_shared_virtual_base | `ram:0x860000` | 264 | `0000000038000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e8ffffff` | read-only, non-executable | little-endian |
| vbtable_diamond_shared_virtual_base | `ram:0x860200` | 8 | `0000000000000000` | read-only, non-executable | little-endian |
| virtual_base_shared_value | `ram:0x820000` | 144 | `000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| virtual_base_shared_value | `ram:0x860000` | 264 | `0000000038000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e8ffffff` | read-only, non-executable | little-endian |
| virtual_base_shared_value | `ram:0x860200` | 8 | `0000000000000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| vbtable_diamond_shared_virtual_base | `ram:0x820008` | 8 bytes | absolute | `ram:0x860000` | 0 |
| vbtable_diamond_shared_virtual_base | `ram:0x820058` | 8 bytes | absolute | `ram:0x860100` | 0 |
| vbtable_diamond_shared_virtual_base | `ram:0x820040` | 8 bytes | absolute | `ram:0x860200` | 0 |
| vbtable_diamond_shared_virtual_base | `ram:0x860200` | 8 bytes | absolute | `ram:0xd31000` | 0 |
| virtual_base_shared_value | `ram:0x820008` | 8 bytes | absolute | `ram:0x860000` | 0 |
| virtual_base_shared_value | `ram:0x820058` | 8 bytes | absolute | `ram:0x860100` | 0 |
| virtual_base_shared_value | `ram:0x820040` | 8 bytes | absolute | `ram:0x860200` | 0 |
| virtual_base_shared_value | `ram:0x860200` | 8 bytes | absolute | `ram:0xd31000` | 0 |

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F0/O26 | virtual_base_shared_value | `ram:0xd31000` | 14 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F0/O4 | F0/O26 | `ram:0x820008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:18cd29bf22e4...` | absolute relocation |
| F0/O6 | F0/O26 | `ram:0x860004` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | `sha256:f0c8b8b0cecd...` | read-only bytes |
| F0/O14 | - | `ram:0x820058` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:c4585b311c84...` | absolute relocation |
| F0/O16 | - | `ram:0x860104` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | `sha256:535d1eb8967a...` | read-only bytes |
| F0/O22 | F0/O26 | `ram:0x820040` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:325e99f15c49...` | absolute relocation |
| F0/O24 | F0/O26 | `ram:0x860200` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:6fef340cc889...` | absolute relocation |

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F0/O26"])
  STATIC_FLOW_0_0["vbtable_diamond_shared_virtual_base/O1 / COPY"]
  STATIC_FLOW_0_2["vbtable_diamond_shared_virtual_base/O3 / INT_ADD"]
  STATIC_FLOW_0_0 -->|SSA dependency / must| STATIC_FLOW_0_2
  STATIC_FLOW_0_2["vbtable_diamond_shared_virtual_base/O3 / INT_ADD"]
  STATIC_FLOW_0_3["vbtable_diamond_shared_virtual_base/O4 / LOAD"]
  STATIC_FLOW_0_2 -->|SSA dependency / must| STATIC_FLOW_0_3
  STATIC_FLOW_0_3["vbtable_diamond_shared_virtual_base/O4 / LOAD"]
  STATIC_FLOW_0_4["vbtable_diamond_shared_virtual_base/O5 / INT_ADD"]
  STATIC_FLOW_0_3 -->|SSA dependency / must| STATIC_FLOW_0_4
  STATIC_FLOW_0_4["vbtable_diamond_shared_virtual_base/O5 / INT_ADD"]
  STATIC_FLOW_0_5["vbtable_diamond_shared_virtual_base/O6 / LOAD"]
  STATIC_FLOW_0_4 -->|SSA dependency / must| STATIC_FLOW_0_5
  STATIC_FLOW_0_5["vbtable_diamond_shared_virtual_base/O6 / LOAD"]
  STATIC_FLOW_0_6["vbtable_diamond_shared_virtual_base/O7 / INT_SEXT"]
  STATIC_FLOW_0_5 -->|SSA dependency / must| STATIC_FLOW_0_6
  STATIC_FLOW_0_2["vbtable_diamond_shared_virtual_base/O3 / INT_ADD"]
  STATIC_FLOW_0_7["vbtable_diamond_shared_virtual_base/O8 / INT_ADD"]
  STATIC_FLOW_0_2 -->|SSA dependency / must| STATIC_FLOW_0_7
  STATIC_FLOW_0_6["vbtable_diamond_shared_virtual_base/O7 / INT_SEXT"]
  STATIC_FLOW_0_7["vbtable_diamond_shared_virtual_base/O8 / INT_ADD"]
  STATIC_FLOW_0_6 -->|SSA dependency / must| STATIC_FLOW_0_7
  STATIC_FLOW_0_7["vbtable_diamond_shared_virtual_base/O8 / INT_ADD"]
  STATIC_FLOW_0_20["vbtable_diamond_shared_virtual_base/O21 / INT_ADD"]
  STATIC_FLOW_0_7 -->|SSA dependency / must| STATIC_FLOW_0_20
  STATIC_FLOW_0_19["vbtable_diamond_shared_virtual_base/O20 / STORE"]
  STATIC_FLOW_0_21["vbtable_diamond_shared_virtual_base/O22 / LOAD"]
  STATIC_FLOW_0_19 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_21
  STATIC_FLOW_0_20["vbtable_diamond_shared_virtual_base/O21 / INT_ADD"]
  STATIC_FLOW_0_21["vbtable_diamond_shared_virtual_base/O22 / LOAD"]
  STATIC_FLOW_0_20 -->|SSA dependency / must| STATIC_FLOW_0_21
  STATIC_FLOW_0_21["vbtable_diamond_shared_virtual_base/O22 / LOAD"]
  STATIC_FLOW_0_22["vbtable_diamond_shared_virtual_base/O23 / INT_ADD"]
  STATIC_FLOW_0_21 -->|SSA dependency / must| STATIC_FLOW_0_22
  STATIC_FLOW_0_19["vbtable_diamond_shared_virtual_base/O20 / STORE"]
  STATIC_FLOW_0_23["vbtable_diamond_shared_virtual_base/O24 / LOAD"]
  STATIC_FLOW_0_19 -.->|reaching STORE to LOAD / may| STATIC_FLOW_0_23
  STATIC_FLOW_0_22["vbtable_diamond_shared_virtual_base/O23 / INT_ADD"]
  STATIC_FLOW_0_23["vbtable_diamond_shared_virtual_base/O24 / LOAD"]
  STATIC_FLOW_0_22 -->|SSA dependency / must| STATIC_FLOW_0_23
  STATIC_FLOW_0_23["vbtable_diamond_shared_virtual_base/O24 / LOAD"]
  STATIC_FLOW_0_25["vbtable_diamond_shared_virtual_base/O26 / CALLIND"]
  STATIC_FLOW_0_23 -->|indirect target / must| STATIC_FLOW_0_25
  STATIC_READ_0_0["ram:0x820008 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_0 -->|image bytes consumed by LOAD| STATIC_FLOW_0_3
  STATIC_READ_0_1["ram:0x860004 / 4 byte(s) / read-only bytes"]
  STATIC_READ_0_1 -->|image bytes consumed by LOAD| STATIC_FLOW_0_5
  STATIC_READ_0_2["ram:0x820040 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_2 -->|image bytes consumed by LOAD| STATIC_FLOW_0_21
  STATIC_READ_0_3["ram:0x860200 / 8 byte(s) / absolute relocation"]
  STATIC_READ_0_3 -->|image bytes consumed by LOAD| STATIC_FLOW_0_23
  STATIC_TARGET_0_0(["ram:0xd31000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function vbtable_diamond_shared_virtual_base

Entry: `ram:0xd30000`; graph revision: 1; operations: 27; values: 31.

### Independent source-model oracle

```c
struct fx_VirtualBase { virtual unsigned int get_shared_value(void); unsigned int shared_value; };
struct fx_Left : virtual fx_VirtualBase { unsigned long long left_value; };
struct fx_Right : virtual fx_VirtualBase { unsigned long long right_value; };
struct fx_Diamond : fx_Left, fx_Right { unsigned int tail; };
void inspect_diamond(void) {
    fx_Diamond *complete = (fx_Diamond *)0x820000;
    // The left and right signed vbtable routes converge on one virtual base at complete+0x40.
    fx_VirtualBase *from_left = (fx_VirtualBase *)((char *)complete + 0x08 + 0x38);
    fx_VirtualBase *from_right = (fx_VirtualBase *)((char *)complete + 0x50 + 0x08 - 0x18);
    unsigned int read_value = from_left->get_shared_value();
    from_right->shared_value = 0x777;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd30000 | 0 | COPY | unique:0xd30100:8 | const:0x820000:8 |
| ram:0xd30000 | 1 | LOAD | unique:0xd30108:4 | const:0x1:8, unique:0xd30100:8 |
| ram:0xd30000 | 2 | INT_ADD | unique:0xd30110:8 | unique:0xd30100:8, const:0x8:8 |
| ram:0xd30000 | 3 | LOAD | unique:0xd30118:8 | const:0x1:8, unique:0xd30110:8 |
| ram:0xd30000 | 4 | INT_ADD | unique:0xd30120:8 | unique:0xd30118:8, const:0x4:8 |
| ram:0xd30000 | 5 | LOAD | unique:0xd30128:4 | const:0x1:8, unique:0xd30120:8 |
| ram:0xd30000 | 6 | INT_SEXT | unique:0xd30130:8 | unique:0xd30128:4 |
| ram:0xd30000 | 7 | INT_ADD | unique:0xd30138:8 | unique:0xd30110:8, unique:0xd30130:8 |
| ram:0xd30000 | 8 | INT_ADD | unique:0xd30140:8 | unique:0xd30138:8, const:0x8:8 |
| ram:0xd30000 | 9 | LOAD | unique:0xd30148:4 | const:0x1:8, unique:0xd30140:8 |
| ram:0xd30000 | 10 | INT_ADD | unique:0xd30150:8 | unique:0xd30100:8, const:0x50:8 |
| ram:0xd30000 | 11 | LOAD | unique:0xd30158:4 | const:0x1:8, unique:0xd30150:8 |
| ram:0xd30000 | 12 | INT_ADD | unique:0xd30160:8 | unique:0xd30150:8, const:0x8:8 |
| ram:0xd30000 | 13 | LOAD | unique:0xd30168:8 | const:0x1:8, unique:0xd30160:8 |
| ram:0xd30000 | 14 | INT_ADD | unique:0xd30170:8 | unique:0xd30168:8, const:0x4:8 |
| ram:0xd30000 | 15 | LOAD | unique:0xd30178:4 | const:0x1:8, unique:0xd30170:8 |
| ram:0xd30000 | 16 | INT_SEXT | unique:0xd30180:8 | unique:0xd30178:4 |
| ram:0xd30000 | 17 | INT_ADD | unique:0xd30188:8 | unique:0xd30160:8, unique:0xd30180:8 |
| ram:0xd30000 | 18 | INT_ADD | unique:0xd30190:8 | unique:0xd30188:8, const:0x8:8 |
| ram:0xd30000 | 19 | STORE | - | const:0x1:8, unique:0xd30190:8, const:0x777:4 |
| ram:0xd30000 | 20 | INT_ADD | unique:0xd301a0:8 | unique:0xd30138:8, const:0x0:8 |
| ram:0xd30000 | 21 | LOAD | unique:0xd30198:8 | const:0x1:8, unique:0xd301a0:8 |
| ram:0xd30000 | 22 | INT_ADD | unique:0xd301a0:8 | unique:0xd30198:8, const:0x0:8 |
| ram:0xd30000 | 23 | LOAD | unique:0xd301a8:8 | const:0x1:8, unique:0xd301a0:8 |
| ram:0xd30000 | 24 | COPY | register:0x8:8 | unique:0xd30138:8 |
| ram:0xd30000 | 25 | CALLIND | - | unique:0xd301a8:8 |
| ram:0xd30000 | 26 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 4 | 8 bytes | read | 8 | no |
| 3 | 6 | 4 bytes | read | 4 | no |
| 4 | 10 | 4 bytes | read | unknown | no |
| 5 | 12 | 4 bytes | read | 80 | no |
| 6 | 14 | 8 bytes | read | 88 | no |
| 7 | 16 | 4 bytes | read | 4 | no |
| 8 | 20 | 4 bytes | write | unknown | no |
| 9 | 22 | 8 bytes | read | unknown | no |
| 10 | 24 | 8 bytes | read | 0 | no |

## Function virtual_base_shared_value

Entry: `ram:0xd31000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned int fx_VirtualBase::get_shared_value(void) {
    return ((fx_VirtualBase *)this)->shared_value;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd31000 | 0 | INT_ADD | unique:0xd31100:8 | register:0x8:8, const:0x8:8 |
| ram:0xd31000 | 1 | LOAD | unique:0xd31108:4 | const:0x1:8, unique:0xd31100:8 |
| ram:0xd31000 | 2 | COPY | register:0x0:4 | unique:0xd31108:4 |
| ram:0xd31000 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O27 (F0/V1), O51 (F0/V25) |
| 1 | O34 (F0/V8), O50 (F0/V24) |
| 2 | O63 (F1/V2), O64 (F1/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O27, O51 | `copy.same-width.bits.v1` |
| 1 | O34, O50 | `copy.same-width.bits.v1` |
| 2 | O63, O64 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 80 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 88 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #10 / original machine field #10 / source guard context C1 `true` via call O26 / actual O24 / delta 0 |
| G2 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G3 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 0 | 8 bytes | whole access |  | read | code pointer (unspecified width, must) | `true` | must | machine observation |
| G5 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x0/4B / R<br>+0x8/8B / R / data pointer<br>+0x50/4B / R<br>+0x58/8B / R / data pointer | F0, F1, F4, F5 |
| S1 | G1, G3 | 1 | yes | +0x4/4B / R | F2, F6 |
| S2 | G2 | 2 | yes | +0x0/8B / R / data pointer<br>+0x8/4B / RW | F3, F7, F8, F11 |
| S3 | G4 | 1 | yes | +0x0/8B / R / code pointer | F9 |
| S4 | G5 | 1 | yes | +0x8/4B / R | F10 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0x820000 | - | must |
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
| G15 | unknown origin | - | - | unknown |
| G16 | unknown origin | - | - | unknown |
| G17 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O27 (vbtable_diamond_shared_virtual_base / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (vbtable_diamond_shared_virtual_base / op2)` |
| `O27 (vbtable_diamond_shared_virtual_base / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (vbtable_diamond_shared_virtual_base / op2)` |
| `O29 (vbtable_diamond_shared_virtual_base / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (vbtable_diamond_shared_virtual_base / op4)` |
| `O29 (vbtable_diamond_shared_virtual_base / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (vbtable_diamond_shared_virtual_base / op4)` |
| `O30 (vbtable_diamond_shared_virtual_base / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (vbtable_diamond_shared_virtual_base / op6)` |
| `O30 (vbtable_diamond_shared_virtual_base / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (vbtable_diamond_shared_virtual_base / op6)` |
| `O31 (vbtable_diamond_shared_virtual_base / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (vbtable_diamond_shared_virtual_base / op6)` |
| `O31 (vbtable_diamond_shared_virtual_base / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (vbtable_diamond_shared_virtual_base / op6)` |
| `O34 (vbtable_diamond_shared_virtual_base / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (vbtable_diamond_shared_virtual_base / op10)` |
| `O34 (vbtable_diamond_shared_virtual_base / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (vbtable_diamond_shared_virtual_base / op10)` |
| `O35 (vbtable_diamond_shared_virtual_base / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (vbtable_diamond_shared_virtual_base / op10)` |
| `O35 (vbtable_diamond_shared_virtual_base / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (vbtable_diamond_shared_virtual_base / op10)` |
| `O37 (vbtable_diamond_shared_virtual_base / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (vbtable_diamond_shared_virtual_base / op12)` |
| `O37 (vbtable_diamond_shared_virtual_base / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (vbtable_diamond_shared_virtual_base / op12)` |
| `O39 (vbtable_diamond_shared_virtual_base / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O13 (vbtable_diamond_shared_virtual_base / op14)` |
| `O39 (vbtable_diamond_shared_virtual_base / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O13 (vbtable_diamond_shared_virtual_base / op14)` |
| `O40 (vbtable_diamond_shared_virtual_base / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O15 (vbtable_diamond_shared_virtual_base / op16)` |
| `O40 (vbtable_diamond_shared_virtual_base / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O15 (vbtable_diamond_shared_virtual_base / op16)` |
| `O41 (vbtable_diamond_shared_virtual_base / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O15 (vbtable_diamond_shared_virtual_base / op16)` |
| `O41 (vbtable_diamond_shared_virtual_base / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O15 (vbtable_diamond_shared_virtual_base / op16)` |
| `O44 (vbtable_diamond_shared_virtual_base / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O19 (vbtable_diamond_shared_virtual_base / op20)` |
| `O44 (vbtable_diamond_shared_virtual_base / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O19 (vbtable_diamond_shared_virtual_base / op20)` |
| `O45 (vbtable_diamond_shared_virtual_base / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O19 (vbtable_diamond_shared_virtual_base / op20)` |
| `O45 (vbtable_diamond_shared_virtual_base / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O19 (vbtable_diamond_shared_virtual_base / op20)` |
| `O34 (vbtable_diamond_shared_virtual_base / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O21 (vbtable_diamond_shared_virtual_base / op22)` |
| `O34 (vbtable_diamond_shared_virtual_base / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O21 (vbtable_diamond_shared_virtual_base / op22)` |
| `O46 (vbtable_diamond_shared_virtual_base / V20)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O21 (vbtable_diamond_shared_virtual_base / op22)` |
| `O46 (vbtable_diamond_shared_virtual_base / V20)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O21 (vbtable_diamond_shared_virtual_base / op22)` |
| `O47 (vbtable_diamond_shared_virtual_base / V21)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O23 (vbtable_diamond_shared_virtual_base / op24)` |
| `O47 (vbtable_diamond_shared_virtual_base / V21)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O23 (vbtable_diamond_shared_virtual_base / op24)` |
| `O48 (vbtable_diamond_shared_virtual_base / V22)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O23 (vbtable_diamond_shared_virtual_base / op24)` |
| `O48 (vbtable_diamond_shared_virtual_base / V22)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O23 (vbtable_diamond_shared_virtual_base / op24)` |
| `O65 (virtual_base_shared_value / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O59 (virtual_base_shared_value / op2)` |
| `O65 (virtual_base_shared_value / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O59 (virtual_base_shared_value / op2)` |
| `O62 (virtual_base_shared_value / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O59 (virtual_base_shared_value / op2)` |
| `O62 (virtual_base_shared_value / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O59 (virtual_base_shared_value / op2)` |
| `O27 (vbtable_diamond_shared_virtual_base / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (vbtable_diamond_shared_virtual_base / op2)` |
| `O29 (vbtable_diamond_shared_virtual_base / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (vbtable_diamond_shared_virtual_base / op4)` |
| `O31 (vbtable_diamond_shared_virtual_base / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (vbtable_diamond_shared_virtual_base / op6)` |
| `O35 (vbtable_diamond_shared_virtual_base / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (vbtable_diamond_shared_virtual_base / op10)` |
| `O37 (vbtable_diamond_shared_virtual_base / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (vbtable_diamond_shared_virtual_base / op12)` |
| `O39 (vbtable_diamond_shared_virtual_base / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O13 (vbtable_diamond_shared_virtual_base / op14)` |
| `O41 (vbtable_diamond_shared_virtual_base / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O15 (vbtable_diamond_shared_virtual_base / op16)` |
| `O45 (vbtable_diamond_shared_virtual_base / V19)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O19 (vbtable_diamond_shared_virtual_base / op20)` |
| `O46 (vbtable_diamond_shared_virtual_base / V20)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O21 (vbtable_diamond_shared_virtual_base / op22)` |
| `O48 (vbtable_diamond_shared_virtual_base / V22)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O23 (vbtable_diamond_shared_virtual_base / op24)` |
| `O49 (vbtable_diamond_shared_virtual_base / V23)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25 (vbtable_diamond_shared_virtual_base / op26)` |
| `O62 (virtual_base_shared_value / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O59 (virtual_base_shared_value / op2)` |
| `O51 (vbtable_diamond_shared_virtual_base / V25)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O0 (vbtable_diamond_shared_virtual_base / op1)` |
| `O50 (vbtable_diamond_shared_virtual_base / V24)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O24 (vbtable_diamond_shared_virtual_base / op25)` |
| `O50 (vbtable_diamond_shared_virtual_base / V24)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O25 (vbtable_diamond_shared_virtual_base / op26)` |
| `O51 (vbtable_diamond_shared_virtual_base / V25)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (vbtable_diamond_shared_virtual_base / op1)` |
| `O30 (vbtable_diamond_shared_virtual_base / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (vbtable_diamond_shared_virtual_base / op6)` |
| `O34 (vbtable_diamond_shared_virtual_base / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (vbtable_diamond_shared_virtual_base / op10)` |
| `O40 (vbtable_diamond_shared_virtual_base / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O15 (vbtable_diamond_shared_virtual_base / op16)` |
| `O44 (vbtable_diamond_shared_virtual_base / V18)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O19 (vbtable_diamond_shared_virtual_base / op20)` |
| `O47 (vbtable_diamond_shared_virtual_base / V21)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O23 (vbtable_diamond_shared_virtual_base / op24)` |
| `O65 (virtual_base_shared_value / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O59 (virtual_base_shared_value / op2)` |
| `O65 (virtual_base_shared_value / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O25 (vbtable_diamond_shared_virtual_base / op26)` |
| `O34 (vbtable_diamond_shared_virtual_base / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O24 (vbtable_diamond_shared_virtual_base / op25)` |
| `O50 (vbtable_diamond_shared_virtual_base / V24)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O25 (vbtable_diamond_shared_virtual_base / op26)` |
| `O62 (virtual_base_shared_value / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O59 (virtual_base_shared_value / op2)` |
| `O34 (vbtable_diamond_shared_virtual_base / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O24 (vbtable_diamond_shared_virtual_base / op25)` |
| `O35 (vbtable_diamond_shared_virtual_base / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O8 (vbtable_diamond_shared_virtual_base / op9)` |
| `O46 (vbtable_diamond_shared_virtual_base / V20)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O20 (vbtable_diamond_shared_virtual_base / op21)` |
| `O62 (virtual_base_shared_value / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O58 (virtual_base_shared_value / op1)` |
| `O65 (virtual_base_shared_value / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O58 (virtual_base_shared_value / op1)` |
| `O65 (virtual_base_shared_value / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | `O58 (virtual_base_shared_value / op1)` |
| `O30 (vbtable_diamond_shared_virtual_base / V4)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O3 (vbtable_diamond_shared_virtual_base / op4)` |
| `O30 (vbtable_diamond_shared_virtual_base / V4)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O3 (vbtable_diamond_shared_virtual_base / op4)` |
| `O40 (vbtable_diamond_shared_virtual_base / V14)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O13 (vbtable_diamond_shared_virtual_base / op14)` |
| `O40 (vbtable_diamond_shared_virtual_base / V14)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O13 (vbtable_diamond_shared_virtual_base / op14)` |
| `O47 (vbtable_diamond_shared_virtual_base / V21)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O21 (vbtable_diamond_shared_virtual_base / op22)` |
| `O47 (vbtable_diamond_shared_virtual_base / V21)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O21 (vbtable_diamond_shared_virtual_base / op22)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #10 / local observation / virtual_base_shared_value / G5 +0x8 / 4 bytes / operation virtual_base_shared_value O2 / constant address / original guard C1 `true` | field #11 / vbtable_diamond_shared_virtual_base / G2 +0x8 / 4 bytes (delta +0x0, may; constant address; context C13: true) | vbtable_diamond_shared_virtual_base O24 -> virtual_base_shared_value O4 | C2 / vbtable_diamond_shared_virtual_base / `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O65 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C13 | C1 | virtual_base_shared_value / F1 | `true` |
| C13 | C2 | vbtable_diamond_shared_virtual_base / F0 | `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O27["F0 / V1"]
  O28["F0 / V2"]
  O29["F0 / V3"]
  O30["F0 / V4"]
  O31["F0 / V5"]
  O32["F0 / V6"]
  O33["F0 / V7"]
  O34["F0 / V8"]
  O35["F0 / V9"]
  O36["F0 / V10"]
  O37["F0 / V11"]
  O38["F0 / V12"]
  O39["F0 / V13"]
  O40["F0 / V14"]
  O41["F0 / V15"]
  O42["F0 / V16"]
  O43["F0 / V17"]
  O44["F0 / V18"]
  O45["F0 / V19"]
  O46["F0 / V20"]
  O47["F0 / V21"]
  O48["F0 / V22"]
  O49["F0 / V23"]
  O50["F0 / V24"]
  O51["F0 / V25"]
  O52["F0 / V26"]
  O53["F0 / V27"]
  O54["F0 / V28"]
  O55["F0 / V29"]
  O57["F0 / V31"]
  O62["F1 / V1"]
  O63["F1 / V2"]
  O64["F1 / V3"]
  O65["F1 / V4"]
  O66["F1 / V5"]
  O67["F1 / V6"]
  O27 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O29
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O31
  O34 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O35
  O27 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O37
  O27 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O37
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O39
  O40 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O15| O41
  O34 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O44
  O44 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O19| O45
  O34 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O21| O46
  O47 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O23| O48
  O65 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O59| O62
  O51 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c- / boundary O7| O34
  O51 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O51 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O27
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O28
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O28
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O29
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O29
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O30
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O30
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O31
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O31
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O32
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O32
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O33
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O34
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O34
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O35
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O35
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O36
  O35 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O36
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O37
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O37
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O38
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O38
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O39
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O39
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O40
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O40
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O41
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O41
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O42
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O42
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O43
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O44
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O45
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O45
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O46
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O46
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O47
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O47
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O48
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O48
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O49
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O49
  O34 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24| O50
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O62
  O66 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O62
  O67 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O63
  O62 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O63
  O63 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O60| O64
  O50 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O25| O65
  O50 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O25| O65
  O51 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O27
  O34 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O24| O50
  O50 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O25| O65
  O27 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O29
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O31
  O34 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O35
  O27 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O37
  O27 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O37
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O39
  O40 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O15| O41
  O44 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O19| O45
  O65 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O59| O62
  O27 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O29
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O31
  O34 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O35
  O34 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O8| O35
  O27 -->|address expression / delta +80 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O37
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O39
  O40 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O14| O41
  O44 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O18| O45
  O34 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O20| O46
  O34 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O46
  O47 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O48
  O65 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O58| O62
  O65 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O58| O62
  O27 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O29
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O31
  O34 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O35
  O34 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O8| O35
  O27 -->|subobject / delta +80 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O37
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O39
  O40 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O14| O41
  O44 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O18| O45
  O65 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O58| O62
  O65 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O58| O62
  O36 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O63
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O27 | unspecified | O29 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +80 bytes | address calculation | O27 | unspecified | O37 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +80 bytes | address calculation | O27 | unspecified | O37 | unspecified | 0 | `true` | must | 13 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O39 | unspecified | 0 | `true` | must | 13 |
| address expression / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 0 | `true` | must | 15 |
| same object | unspecified | O34 | unspecified | O44 | unspecified | - | `true` | must | - |
| address expression / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 0 | `true` | must | 19 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O46 | unspecified | 0 | `true` | must | 21 |
| address expression / delta +0 bytes | address calculation | O47 | unspecified | O48 | unspecified | 0 | `true` | must | 23 |
| address expression / delta +8 bytes | address calculation | O65 | unspecified | O62 | unspecified | 1 | `true` | must | 59 |
| subobject / delta +64 bytes | address calculation | O51 | unspecified | O34 | unspecified | - | `true` | must | 7 |
| subobject / delta +64 bytes | address calculation | O51 | unspecified | O44 | unspecified | - | `true` | must | 17 |
| exact bits | exact identity | O51 | [0,64) | O27 | [0,64) | - | `true` | must | 0 |
| computed dependency | memory load | O52 | unspecified | O28 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O27 | unspecified | O28 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O27 | unspecified | O29 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O53 | unspecified | O29 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O52 | unspecified | O30 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O29 | unspecified | O30 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O30 | unspecified | O31 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O54 | unspecified | O31 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O52 | unspecified | O32 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O32 | unspecified | O33 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O29 | unspecified | O34 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O33 | unspecified | O34 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O34 | unspecified | O35 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O53 | unspecified | O35 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O52 | unspecified | O36 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O35 | unspecified | O36 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O27 | unspecified | O37 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O55 | unspecified | O37 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O52 | unspecified | O38 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O37 | unspecified | O38 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O37 | unspecified | O39 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O53 | unspecified | O39 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O52 | unspecified | O40 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O39 | unspecified | O40 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O40 | unspecified | O41 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O54 | unspecified | O41 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O52 | unspecified | O42 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O41 | unspecified | O42 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O42 | unspecified | O43 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O39 | unspecified | O44 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O43 | unspecified | O44 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O44 | unspecified | O45 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O53 | unspecified | O45 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O34 | unspecified | O46 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O57 | unspecified | O46 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O52 | unspecified | O47 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O46 | unspecified | O47 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O47 | unspecified | O48 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O57 | unspecified | O48 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O52 | unspecified | O49 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O48 | unspecified | O49 | unspecified | - | `true` | may | 23 |
| exact bits | exact identity | O34 | [0,64) | O50 | [0,64) | - | `true` | must | 24 |
| computed dependency | address calculation | O65 | unspecified | O62 | unspecified | - | `true` | may | 58 |
| computed dependency | address calculation | O66 | unspecified | O62 | unspecified | - | `true` | may | 58 |
| computed dependency | memory load | O67 | unspecified | O63 | unspecified | - | `true` | may | 59 |
| computed dependency | memory load | O62 | unspecified | O63 | unspecified | - | `true` | may | 59 |
| exact bits | exact identity | O63 | [0,32) | O64 | [0,32) | - | `true` | must | 60 |
| call argument | call argument transfer | O50 | [0,64) | O65 | [0,64) | 2 | `true` | may | 25 |
| exact bits | call argument transfer | O50 | [0,64) | O65 | [0,64) | 2 | `true` | may | 25 |
| same object | exact identity | O51 | [0,64) | O27 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O34 | [0,64) | O50 | [0,64) | - | `true` | must | 24 |
| same object | call argument transfer | O50 | [0,64) | O65 | [0,64) | 2 | `true` | may | 25 |
| subobject / delta +8 bytes | address calculation | O27 | unspecified | O29 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +80 bytes | address calculation | O27 | unspecified | O37 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +80 bytes | address calculation | O27 | unspecified | O37 | unspecified | 0 | `true` | must | 13 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O39 | unspecified | 0 | `true` | must | 13 |
| subobject / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 0 | `true` | must | 15 |
| subobject / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 0 | `true` | must | 19 |
| subobject / delta +8 bytes | address calculation | O65 | unspecified | O62 | unspecified | 1 | `true` | must | 59 |
| address expression / delta +8 bytes | address calculation | O27 | unspecified | O29 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 2 | `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | may | 8 |
| address expression / delta +80 bytes | address calculation | O27 | unspecified | O37 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O39 | unspecified | 0 | `true` | must | 12 |
| address expression / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 0 | `true` | must | 14 |
| address expression / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 0 | `true` | must | 18 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O46 | unspecified | 0 | `true` | must | 20 |
| address expression / delta +0 bytes | address calculation | O34 | unspecified | O46 | unspecified | 2 | `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | may | 20 |
| address expression / delta +0 bytes | address calculation | O47 | unspecified | O48 | unspecified | 0 | `true` | must | 22 |
| address expression / delta +8 bytes | address calculation | O65 | unspecified | O62 | unspecified | 1 | `true` | must | 58 |
| address expression / delta +8 bytes | address calculation | O65 | unspecified | O62 | unspecified | 2 | `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | may | 58 |
| subobject / delta +8 bytes | address calculation | O27 | unspecified | O29 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 2 | `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | may | 8 |
| subobject / delta +80 bytes | address calculation | O27 | unspecified | O37 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O39 | unspecified | 0 | `true` | must | 12 |
| subobject / delta +4 bytes | address calculation | O40 | unspecified | O41 | unspecified | 0 | `true` | must | 14 |
| subobject / delta +8 bytes | address calculation | O44 | unspecified | O45 | unspecified | 0 | `true` | must | 18 |
| subobject / delta +8 bytes | address calculation | O65 | unspecified | O62 | unspecified | 1 | `true` | must | 58 |
| subobject / delta +8 bytes | address calculation | O65 | unspecified | O62 | unspecified | 2 | `callsite(psm-function-sha256-v1-2b6d702ec5e641eb06bee014f4efa5d5300b46b0fbcc376ba61d8bf8c20ad247,op=26) && (true)` | may | 58 |
| compatible type | unspecified | O36 | unspecified | O63 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The left route reads signed displacement +0x38 from its vbptr slot at complete+0x08, reaching complete+0x40.
- The right route sign-extends signed displacement -0x18 from its vbptr slot at complete+0x58, also reaching complete+0x40, then writes the same four-byte virtual-base field at +0x08.
- Both computed virtual-base roots resolve to one object group and retain exact table-byte provenance.
- A CALLIND through the shared base's vptr resolves the method slot, binds that exact receiver, and records the method's four-byte field read at virtual-base-relative +0x08.

### MAY

- Each object vbptr resolves through its exact absolute relocation; each displacement comes from the corresponding read-only vbtable bytes, including the right table's little-endian E8 FF FF FF entry.

### MUST NOT

- The left and right intermediate base views are not asserted to be the same object.
- The table-loaded address calculation is not ExactBits identity.
- The vtable slot and receiver field remain separate memory objects even though the vptr routes to code.

## Unresolved frontiers

- **call_target_residual_unknown** at `vbtable_diamond_shared_virtual_base/O26` / context C2: The call has an unresolved target alternative; known targets remain indexed separately.
- **local_store_not_proven_reaching** at `vbtable_diamond_shared_virtual_base/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `vbtable_diamond_shared_virtual_base/O4` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `vbtable_diamond_shared_virtual_base/O6` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **field_memory_address_unresolved** at `vbtable_diamond_shared_virtual_base/O10` / G2 / context C0: The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
- **local_store_not_proven_reaching** at `vbtable_diamond_shared_virtual_base/O12` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `vbtable_diamond_shared_virtual_base/O14` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `vbtable_diamond_shared_virtual_base/O16` / G3 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **field_memory_address_unresolved** at `vbtable_diamond_shared_virtual_base/O22` / G2 / context C0: The ordinary field LOAD lacks an exact normalized address and byte width for reaching-memory lookup.
- **local_store_not_proven_reaching** at `vbtable_diamond_shared_virtual_base/O24` / G4 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
