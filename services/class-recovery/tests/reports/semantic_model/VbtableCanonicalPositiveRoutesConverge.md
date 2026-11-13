# VbtableCanonicalPositiveRoutesConverge

The canonical image places the left and right vbptr slots at complete-object +0x08 and +0x20. Their signed table entries are +0x38 and +0x20, so both routes reach one shared base at +0x40 and read its +0x08 field. The right route appears first in Low P-code to verify discovery order does not choose the identity.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `canonical-vbtable-diamond-positive-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | complete |
| Functions / operations / values | 1 / 19 / 24 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 6 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 66 / 6 / 40 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `canonical_vbtable_diamond_right_route_first` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-34386d6b673b6d7c...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-fe280b226506005f...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-b8d70aea4804ab37...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 96 B / 3 / 2 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x880000 (absolute fallback)` | 80 B | `gdf-machine-data-region-sha256-v1-5b6fb58e61fa4759...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-21800a5beaffcab3...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8a0000 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-e79fe87e71b4b5d4...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-a09d0a91b79e66c2...` | read-only, non-executable | little-endian | absolute fallback |
| `ram:0x8a0100 (absolute fallback)` | 8 B | `gdf-machine-data-region-sha256-v1-f976b84a6792a2ba...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-6e8c15034159b478...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x880008 (absolute fallback)` | 8 B | absolute | `ram:0x8a0000 (absolute fallback)` | 0 |
| `ram:0x880020 (absolute fallback)` | 8 B | absolute | `ram:0x8a0100 (absolute fallback)` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `canonical_vbtable_diamond_right_route_first` at `ram:0xd32000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| canonical_vbtable_diamond_right_route_first | `ram:0x880000` | 80 | `0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` | read-only, non-executable | little-endian |
| canonical_vbtable_diamond_right_route_first | `ram:0x8a0000` | 8 | `0000000038000000` | read-only, non-executable | little-endian |
| canonical_vbtable_diamond_right_route_first | `ram:0x8a0100` | 8 | `0000000020000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| canonical_vbtable_diamond_right_route_first | `ram:0x880008` | 8 bytes | absolute | `ram:0x8a0000` | 0 |
| canonical_vbtable_diamond_right_route_first | `ram:0x880020` | 8 bytes | absolute | `ram:0x8a0100` | 0 |

## Static image reads for address and value resolution

These rows show exact machine-image bytes consumed by bounded address/value evaluation. Read-only permissions and relocation formulas describe the captured image and do not prove runtime immutability.


| Read | Value expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F0/O4 | bounded local expression | `ram:0x880020` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:2b10543e1077...` | absolute relocation |
| F0/O6 | bounded local expression | `ram:0x8a0104` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | `sha256:57141d0bcc63...` | read-only bytes |
| F0/O12 | bounded local expression | `ram:0x880008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:510cb92f9bb3...` | absolute relocation |
| F0/O14 | bounded local expression | `ram:0x8a0004` | 4 bytes | 4 / 4 bytes | read-only, non-executable | none | `sha256:add9cd35cf76...` | read-only bytes |
## Function canonical_vbtable_diamond_right_route_first

Entry: `ram:0xd32000`; graph revision: 1; operations: 19; values: 24.

### Independent source-model oracle

```c
struct fx_VBaseImage {
    void *vfptr;
    unsigned int shared_value;
};
struct fx_VLeftImage {
    void *vfptr;
    void *vbptr;
    unsigned long long left_value;
};
struct fx_VRightImage {
    void *vfptr;
    void *vbptr;
    unsigned long long right_value;
};
struct fx_VDiamondImage {
    fx_VLeftImage left;
    fx_VRightImage right;
    unsigned long long own_value;
    unsigned long long reserved;
    fx_VBaseImage shared;
};
void inspect_canonical_diamond(void) {
    fx_VDiamondImage *d = (fx_VDiamondImage *)0x880000;
    int right_delta = *(int *)((char *)*(void ***)((char *)d + 0x20) + 0x04);
    int left_delta = *(int *)((char *)*(void ***)((char *)d + 0x08) + 0x04);
    fx_VBaseImage *right = (fx_VBaseImage *)((char *)d + 0x20 + right_delta);
    fx_VBaseImage *left = (fx_VBaseImage *)((char *)d + 0x08 + left_delta);
    unsigned int right_value = right->shared_value;
    unsigned int left_value = left->shared_value;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd32000 | 0 | COPY | unique:0xd32100:8 | const:0x880000:8 |
| ram:0xd32000 | 1 | INT_ADD | unique:0xd32108:8 | unique:0xd32100:8, const:0x18:8 |
| ram:0xd32000 | 2 | INT_ADD | unique:0xd32110:8 | unique:0xd32108:8, const:0x8:8 |
| ram:0xd32000 | 3 | LOAD | unique:0xd32118:8 | const:0x1:8, unique:0xd32110:8 |
| ram:0xd32000 | 4 | INT_ADD | unique:0xd32120:8 | unique:0xd32118:8, const:0x4:8 |
| ram:0xd32000 | 5 | LOAD | unique:0xd32128:4 | const:0x1:8, unique:0xd32120:8 |
| ram:0xd32000 | 6 | INT_SEXT | unique:0xd32130:8 | unique:0xd32128:4 |
| ram:0xd32000 | 7 | INT_ADD | unique:0xd32138:8 | unique:0xd32110:8, unique:0xd32130:8 |
| ram:0xd32000 | 8 | INT_ADD | unique:0xd32140:8 | unique:0xd32138:8, const:0x8:8 |
| ram:0xd32000 | 9 | LOAD | unique:0xd32148:4 | const:0x1:8, unique:0xd32140:8 |
| ram:0xd32000 | 10 | INT_ADD | unique:0xd32150:8 | unique:0xd32100:8, const:0x8:8 |
| ram:0xd32000 | 11 | LOAD | unique:0xd32158:8 | const:0x1:8, unique:0xd32150:8 |
| ram:0xd32000 | 12 | INT_ADD | unique:0xd32160:8 | unique:0xd32158:8, const:0x4:8 |
| ram:0xd32000 | 13 | LOAD | unique:0xd32168:4 | const:0x1:8, unique:0xd32160:8 |
| ram:0xd32000 | 14 | INT_SEXT | unique:0xd32170:8 | unique:0xd32168:4 |
| ram:0xd32000 | 15 | INT_ADD | unique:0xd32178:8 | unique:0xd32150:8, unique:0xd32170:8 |
| ram:0xd32000 | 16 | INT_ADD | unique:0xd32180:8 | unique:0xd32178:8, const:0x8:8 |
| ram:0xd32000 | 17 | LOAD | unique:0xd32188:4 | const:0x1:8, unique:0xd32180:8 |
| ram:0xd32000 | 18 | RETURN | - | const:0x0:8 |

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
| 1 | 4 | 8 bytes | read | 32 | no |
| 2 | 6 | 4 bytes | read | 4 | no |
| 3 | 10 | 4 bytes | read | unknown | no |
| 4 | 12 | 8 bytes | read | 8 | no |
| 5 | 14 | 4 bytes | read | 4 | no |
| 6 | 18 | 4 bytes | read | unknown | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O19 (F0/V1), O37 (F0/V19) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O19, O37 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 32 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/8B / R / data pointer<br>+0x20/8B / R / data pointer | F0, F3 |
| S1 | G1, G3 | 1 | yes | +0x4/4B / R | F1, F4 |
| S2 | G2 | 1 | yes | +0x8/4B / R | F2, F5 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0x880000 | - | must |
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
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O21 (canonical_vbtable_diamond_right_route_first / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (canonical_vbtable_diamond_right_route_first / op4)` |
| `O21 (canonical_vbtable_diamond_right_route_first / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (canonical_vbtable_diamond_right_route_first / op4)` |
| `O22 (canonical_vbtable_diamond_right_route_first / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (canonical_vbtable_diamond_right_route_first / op6)` |
| `O22 (canonical_vbtable_diamond_right_route_first / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (canonical_vbtable_diamond_right_route_first / op6)` |
| `O23 (canonical_vbtable_diamond_right_route_first / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (canonical_vbtable_diamond_right_route_first / op6)` |
| `O23 (canonical_vbtable_diamond_right_route_first / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (canonical_vbtable_diamond_right_route_first / op6)` |
| `O26 (canonical_vbtable_diamond_right_route_first / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (canonical_vbtable_diamond_right_route_first / op10)` |
| `O26 (canonical_vbtable_diamond_right_route_first / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (canonical_vbtable_diamond_right_route_first / op10)` |
| `O27 (canonical_vbtable_diamond_right_route_first / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (canonical_vbtable_diamond_right_route_first / op10)` |
| `O27 (canonical_vbtable_diamond_right_route_first / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (canonical_vbtable_diamond_right_route_first / op10)` |
| `O29 (canonical_vbtable_diamond_right_route_first / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (canonical_vbtable_diamond_right_route_first / op12)` |
| `O29 (canonical_vbtable_diamond_right_route_first / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (canonical_vbtable_diamond_right_route_first / op12)` |
| `O30 (canonical_vbtable_diamond_right_route_first / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O13 (canonical_vbtable_diamond_right_route_first / op14)` |
| `O30 (canonical_vbtable_diamond_right_route_first / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O13 (canonical_vbtable_diamond_right_route_first / op14)` |
| `O31 (canonical_vbtable_diamond_right_route_first / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O13 (canonical_vbtable_diamond_right_route_first / op14)` |
| `O31 (canonical_vbtable_diamond_right_route_first / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O13 (canonical_vbtable_diamond_right_route_first / op14)` |
| `O34 (canonical_vbtable_diamond_right_route_first / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O17 (canonical_vbtable_diamond_right_route_first / op18)` |
| `O34 (canonical_vbtable_diamond_right_route_first / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O17 (canonical_vbtable_diamond_right_route_first / op18)` |
| `O35 (canonical_vbtable_diamond_right_route_first / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O17 (canonical_vbtable_diamond_right_route_first / op18)` |
| `O35 (canonical_vbtable_diamond_right_route_first / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O17 (canonical_vbtable_diamond_right_route_first / op18)` |
| `O21 (canonical_vbtable_diamond_right_route_first / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (canonical_vbtable_diamond_right_route_first / op4)` |
| `O23 (canonical_vbtable_diamond_right_route_first / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (canonical_vbtable_diamond_right_route_first / op6)` |
| `O27 (canonical_vbtable_diamond_right_route_first / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (canonical_vbtable_diamond_right_route_first / op10)` |
| `O29 (canonical_vbtable_diamond_right_route_first / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (canonical_vbtable_diamond_right_route_first / op12)` |
| `O31 (canonical_vbtable_diamond_right_route_first / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O13 (canonical_vbtable_diamond_right_route_first / op14)` |
| `O35 (canonical_vbtable_diamond_right_route_first / V17)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O17 (canonical_vbtable_diamond_right_route_first / op18)` |
| `O20 (canonical_vbtable_diamond_right_route_first / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (canonical_vbtable_diamond_right_route_first / op4)` |
| `O19 (canonical_vbtable_diamond_right_route_first / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (canonical_vbtable_diamond_right_route_first / op12)` |
| `O20 (canonical_vbtable_diamond_right_route_first / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (canonical_vbtable_diamond_right_route_first / op4)` |
| `O22 (canonical_vbtable_diamond_right_route_first / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (canonical_vbtable_diamond_right_route_first / op6)` |
| `O26 (canonical_vbtable_diamond_right_route_first / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (canonical_vbtable_diamond_right_route_first / op10)` |
| `O19 (canonical_vbtable_diamond_right_route_first / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (canonical_vbtable_diamond_right_route_first / op12)` |
| `O30 (canonical_vbtable_diamond_right_route_first / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O13 (canonical_vbtable_diamond_right_route_first / op14)` |
| `O34 (canonical_vbtable_diamond_right_route_first / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O17 (canonical_vbtable_diamond_right_route_first / op18)` |
| `O37 (canonical_vbtable_diamond_right_route_first / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O0 (canonical_vbtable_diamond_right_route_first / op1)` |
| `O37 (canonical_vbtable_diamond_right_route_first / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (canonical_vbtable_diamond_right_route_first / op1)` |
| `O22 (canonical_vbtable_diamond_right_route_first / V4)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O3 (canonical_vbtable_diamond_right_route_first / op4)` |
| `O22 (canonical_vbtable_diamond_right_route_first / V4)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O3 (canonical_vbtable_diamond_right_route_first / op4)` |
| `O30 (canonical_vbtable_diamond_right_route_first / V12)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O11 (canonical_vbtable_diamond_right_route_first / op12)` |
| `O30 (canonical_vbtable_diamond_right_route_first / V12)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O11 (canonical_vbtable_diamond_right_route_first / op12)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O19["F0 / V1"]
  O20["F0 / V2"]
  O21["F0 / V3"]
  O22["F0 / V4"]
  O23["F0 / V5"]
  O24["F0 / V6"]
  O25["F0 / V7"]
  O26["F0 / V8"]
  O27["F0 / V9"]
  O28["F0 / V10"]
  O29["F0 / V11"]
  O30["F0 / V12"]
  O31["F0 / V13"]
  O32["F0 / V14"]
  O33["F0 / V15"]
  O34["F0 / V16"]
  O35["F0 / V17"]
  O36["F0 / V18"]
  O37["F0 / V19"]
  O38["F0 / V20"]
  O39["F0 / V21"]
  O40["F0 / V22"]
  O41["F0 / V23"]
  O19 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O20
  O20 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O21
  O22 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O23
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O27
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O29
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O31
  O26 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O34
  O34 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O17| O35
  O37 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c- / boundary O7| O26
  O37 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c- / boundary O15| O34
  O37 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O19
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O20
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O20
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O21
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O21
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O22
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O22
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O23
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O23
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O24
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O24
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O25
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O26
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O26
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O27
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O27
  O40 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O28
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O28
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O29
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O29
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O30
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O30
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O31
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O31
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O32
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O32
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O33
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O34
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O34
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O35
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O35
  O40 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O36
  O35 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O36
  O37 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O19
  O19 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O20
  O20 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O21
  O22 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O23
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O27
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O29
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O31
  O34 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O17| O35
  O19 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O20
  O20 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O21
  O22 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O23
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O27
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O29
  O30 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O31
  O34 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O16| O35
  O19 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O20
  O20 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O21
  O22 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O23
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O27
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O29
  O30 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O31
  O34 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O16| O35
  O28 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O36
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +24 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +4 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O29 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 13 |
| same object | unspecified | O26 | unspecified | O34 | unspecified | - | `true` | must | - |
| address expression / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 17 |
| subobject / delta +64 bytes | address calculation | O37 | unspecified | O26 | unspecified | - | `true` | must | 7 |
| subobject / delta +64 bytes | address calculation | O37 | unspecified | O34 | unspecified | - | `true` | must | 15 |
| exact bits | exact identity | O37 | [0,64) | O19 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O19 | unspecified | O20 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O38 | unspecified | O20 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O20 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O39 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O40 | unspecified | O22 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O21 | unspecified | O22 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O22 | unspecified | O23 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O41 | unspecified | O23 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O40 | unspecified | O24 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O23 | unspecified | O24 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O24 | unspecified | O25 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O21 | unspecified | O26 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O25 | unspecified | O26 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O26 | unspecified | O27 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O39 | unspecified | O27 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O40 | unspecified | O28 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O27 | unspecified | O28 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O19 | unspecified | O29 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O39 | unspecified | O29 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O40 | unspecified | O30 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O29 | unspecified | O30 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O30 | unspecified | O31 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O41 | unspecified | O31 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O40 | unspecified | O32 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O32 | unspecified | O33 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O29 | unspecified | O34 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O33 | unspecified | O34 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O34 | unspecified | O35 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O39 | unspecified | O35 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O40 | unspecified | O36 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O35 | unspecified | O36 | unspecified | - | `true` | may | 17 |
| same object | exact identity | O37 | [0,64) | O19 | [0,64) | - | `true` | must | 0 |
| subobject / delta +24 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +4 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O29 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 13 |
| subobject / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 17 |
| address expression / delta +24 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +4 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O29 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 12 |
| address expression / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 16 |
| subobject / delta +24 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O20 | unspecified | O21 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +4 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O27 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O29 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +4 bytes | address calculation | O30 | unspecified | O31 | unspecified | 0 | `true` | must | 12 |
| subobject / delta +8 bytes | address calculation | O34 | unspecified | O35 | unspecified | 0 | `true` | must | 16 |
| compatible type | unspecified | O28 | unspecified | O36 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The right subobject starts at +0x18, so its vbptr slot is complete-object +0x20.
- The right +0x20 displacement and left +0x38 displacement are read from exact signed i32 table entries.
- Both virtual-base roots and both four-byte field observations resolve to the same shared object view.

### MAY

- The raw machine manifest pins the two entry LOAD ordinals and the installed relocation at object+0x20.

### MUST NOT

- The route order does not promote the right or left intermediate base view to the shared base.

## Unresolved frontiers

No unresolved frontiers were returned.
