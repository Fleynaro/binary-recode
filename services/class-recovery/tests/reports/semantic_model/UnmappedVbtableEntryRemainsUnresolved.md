# UnmappedVbtableEntryRemainsUnresolved

An exact vbptr relocation points to an external address, but no bytes for its signed vbtable entry are installed. The service must preserve the address dependency and mark the derived field owner unresolved.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `unmapped-vbtable-entry-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | partial |
| Functions / operations / values | 1 / 10 / 14 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 29 / 3 / 21 / 1 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `unmapped_vbtable_entry_stays_symbolic` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-459c2e401bc9cd81...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-ebf63437fa2473f6...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-7b40cc5de2dfed04...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 16 B / 1 / 1 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x830000 (absolute fallback)` | 16 B | `gdf-machine-data-region-sha256-v1-374708fff7719dd5...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-4ad93ba01709e333...` | read-only, non-executable | little-endian | absolute fallback |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x830008 (absolute fallback)` | 8 B | absolute | `ram:0x870000 (absolute fallback)` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| unmapped_vbtable_entry_stays_symbolic | `ram:0x830000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| unmapped_vbtable_entry_stays_symbolic | `ram:0x830008` | 8 bytes | absolute | `ram:0x870000` | 0 |

## Static image reads for address and value resolution

These rows show exact machine-image bytes consumed by bounded address/value evaluation. Read-only permissions and relocation formulas describe the captured image and do not prove runtime immutability.


| Read | Value expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|
| F0/O3 | bounded local expression | `ram:0x830008` | 8 bytes | 8 / 8 bytes | read-only, non-executable | absolute | `sha256:97cbc298b174...` | absolute relocation |
| F0/O5 | bounded local expression | `ram:0x870004` | 4 bytes | 0 / 4 bytes | not read-only, non-executable | none | `sha256:75bf6df7376d...` | unresolved |
## Function unmapped_vbtable_entry_stays_symbolic

Entry: `ram:0xd40000`; graph revision: 1; operations: 10; values: 14.

### Independent source-model oracle

```c
struct fx_VirtualBase { unsigned long long identity; unsigned int shared_value; };
struct fx_Derived : virtual fx_VirtualBase { unsigned int own_value; };
void inspect_unknown_table(void) {
    fx_Derived *object = (fx_Derived *)0x830000;
    void **vbtable = *(void ***)((char *)object + 0x08);
    int signed_delta = *(int *)((char *)vbtable + 0x04); // The table is outside the captured image.
    fx_VirtualBase *base = (fx_VirtualBase *)((char *)object + 0x08 + signed_delta);
    unsigned int value = base->shared_value;
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd40000 | 0 | COPY | unique:0xd40100:8 | const:0x830000:8 |
| ram:0xd40000 | 1 | INT_ADD | unique:0xd40108:8 | unique:0xd40100:8, const:0x8:8 |
| ram:0xd40000 | 2 | LOAD | unique:0xd40110:8 | const:0x1:8, unique:0xd40108:8 |
| ram:0xd40000 | 3 | INT_ADD | unique:0xd40118:8 | unique:0xd40110:8, const:0x4:8 |
| ram:0xd40000 | 4 | LOAD | unique:0xd40120:4 | const:0x1:8, unique:0xd40118:8 |
| ram:0xd40000 | 5 | INT_SEXT | unique:0xd40128:8 | unique:0xd40120:4 |
| ram:0xd40000 | 6 | INT_ADD | unique:0xd40130:8 | unique:0xd40108:8, unique:0xd40128:8 |
| ram:0xd40000 | 7 | INT_ADD | unique:0xd40138:8 | unique:0xd40130:8, const:0x8:8 |
| ram:0xd40000 | 8 | LOAD | unique:0xd40140:4 | const:0x1:8, unique:0xd40138:8 |
| ram:0xd40000 | 9 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | read | 8 | no |
| 2 | 5 | 4 bytes | read | 4 | no |
| 3 | 9 | 4 bytes | read | unknown | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O10 (F0/V1), O19 (F0/V10) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O10, O19 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/8B / R / data pointer | F0 |
| S1 | G1 | 1 | yes | +0x4/4B / R | F1 |
| S2 | G2 | 1 | no | +0x8/4B / R | F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0x830000 | - | must |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O11 (unmapped_vbtable_entry_stays_symbolic / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (unmapped_vbtable_entry_stays_symbolic / op3)` |
| `O11 (unmapped_vbtable_entry_stays_symbolic / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (unmapped_vbtable_entry_stays_symbolic / op3)` |
| `O12 (unmapped_vbtable_entry_stays_symbolic / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (unmapped_vbtable_entry_stays_symbolic / op5)` |
| `O12 (unmapped_vbtable_entry_stays_symbolic / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (unmapped_vbtable_entry_stays_symbolic / op5)` |
| `O13 (unmapped_vbtable_entry_stays_symbolic / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (unmapped_vbtable_entry_stays_symbolic / op5)` |
| `O13 (unmapped_vbtable_entry_stays_symbolic / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (unmapped_vbtable_entry_stays_symbolic / op5)` |
| `O16 (unmapped_vbtable_entry_stays_symbolic / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O8 (unmapped_vbtable_entry_stays_symbolic / op9)` |
| `O16 (unmapped_vbtable_entry_stays_symbolic / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O8 (unmapped_vbtable_entry_stays_symbolic / op9)` |
| `O17 (unmapped_vbtable_entry_stays_symbolic / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O8 (unmapped_vbtable_entry_stays_symbolic / op9)` |
| `O17 (unmapped_vbtable_entry_stays_symbolic / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O8 (unmapped_vbtable_entry_stays_symbolic / op9)` |
| `O11 (unmapped_vbtable_entry_stays_symbolic / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (unmapped_vbtable_entry_stays_symbolic / op3)` |
| `O13 (unmapped_vbtable_entry_stays_symbolic / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (unmapped_vbtable_entry_stays_symbolic / op5)` |
| `O17 (unmapped_vbtable_entry_stays_symbolic / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O8 (unmapped_vbtable_entry_stays_symbolic / op9)` |
| `O10 (unmapped_vbtable_entry_stays_symbolic / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (unmapped_vbtable_entry_stays_symbolic / op3)` |
| `O10 (unmapped_vbtable_entry_stays_symbolic / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (unmapped_vbtable_entry_stays_symbolic / op3)` |
| `O12 (unmapped_vbtable_entry_stays_symbolic / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (unmapped_vbtable_entry_stays_symbolic / op5)` |
| `O16 (unmapped_vbtable_entry_stays_symbolic / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O8 (unmapped_vbtable_entry_stays_symbolic / op9)` |
| `O19 (unmapped_vbtable_entry_stays_symbolic / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O0 (unmapped_vbtable_entry_stays_symbolic / op1)` |
| `O19 (unmapped_vbtable_entry_stays_symbolic / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (unmapped_vbtable_entry_stays_symbolic / op1)` |
| `O12 (unmapped_vbtable_entry_stays_symbolic / V3)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O2 (unmapped_vbtable_entry_stays_symbolic / op3)` |
| `O12 (unmapped_vbtable_entry_stays_symbolic / V3)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O2 (unmapped_vbtable_entry_stays_symbolic / op3)` |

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
  O10["F0 / V1"]
  O11["F0 / V2"]
  O12["F0 / V3"]
  O13["F0 / V4"]
  O14["F0 / V5"]
  O15["F0 / V6"]
  O16["F0 / V7"]
  O17["F0 / V8"]
  O18["F0 / V9"]
  O19["F0 / V10"]
  O20["F0 / V11"]
  O21["F0 / V12"]
  O22["F0 / V13"]
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O12 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O13
  O16 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O17
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O10
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O12
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O12
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O13
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O13
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O14
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O14
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O15
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O16
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O16
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O17
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O17
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O18
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O18
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O10
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O12 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O13
  O16 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O17
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O12 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O13
  O16 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O17
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O12 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O13
  O16 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O17
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +4 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 8 |
| exact bits | exact identity | O19 | [0,64) | O10 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O20 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O21 | unspecified | O12 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O11 | unspecified | O12 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O12 | unspecified | O13 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O22 | unspecified | O13 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O21 | unspecified | O14 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O13 | unspecified | O14 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O14 | unspecified | O15 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O11 | unspecified | O16 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O15 | unspecified | O16 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O16 | unspecified | O17 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O20 | unspecified | O17 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O21 | unspecified | O18 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O17 | unspecified | O18 | unspecified | - | `true` | may | 8 |
| same object | exact identity | O19 | [0,64) | O10 | [0,64) | - | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +4 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +4 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 7 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +4 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 7 |

## Independent machine oracle

### MUST

- The object vbptr slot resolves to ram:0x870000 through an exact absolute relocation.
- The table-entry LOAD at ram:0x870004 has no captured bytes, so no exact virtual-base address is known.

### MAY

- A virtual-base displacement may exist at runtime, but its value and resulting object identity are unknown.

### MUST NOT

- No fixed virtual-base offset or must-strength SameObject relation is inferred from the missing table entry; the exact field +0x08 remains relative only to the unresolved computed pointer view.

## Unresolved frontiers

- **opaque_address_root** at `unmapped_vbtable_entry_stays_symbolic/O9` / G2 / context C0: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
