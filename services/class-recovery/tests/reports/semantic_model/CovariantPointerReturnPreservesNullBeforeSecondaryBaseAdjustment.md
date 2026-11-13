# CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment

A covariant-return thunk converts a derived pointer to a secondary-base view. The raw Low P-code tests the pointer for zero, adjusts only the non-null path by +0x10, merges both paths, and lets the caller read the base field at +0x08.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `covariant-null-preserving-return-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 15 / 20 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 2 |
| Relations / fields / type uses / frontiers | 35 / 1 / 35 / 0 |
| Source instructions / exact encodings / observed bytes | 7 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `covariant_secondary_base_return_thunk` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `covariant_secondary_base_return_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `covariant_derived_implementation` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `covariant_secondary_base_return_thunk` at `ram:0xd21000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `covariant_secondary_base_return_caller` at `ram:0xd22000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `covariant_derived_implementation` at `ram:0xd20000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function covariant_derived_implementation

Entry: `ram:0xd20000`; graph revision: 1; operations: 2; values: 3.

### Independent source-model oracle

```c
struct fx_Derived { unsigned long long primary; unsigned long long prefix; unsigned long long base_id; };
fx_Derived *derived_factory(fx_Derived *complete) { return complete; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd20000 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0xd20001 | 0 | RETURN | - | const:0x0:8 |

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

## Function covariant_secondary_base_return_thunk

Entry: `ram:0xd21000`; graph revision: 2; operations: 8; values: 9.

### Independent source-model oracle

```c
struct fx_Base { unsigned long long reserved; unsigned int id; };
struct fx_Derived { unsigned long long primary; unsigned long long prefix; fx_Base base; };
fx_Base *covariant_thunk(fx_Derived *complete) {
    fx_Derived *result = derived_factory(complete);
    return result != nullptr ? (fx_Base *)((char *)result + 0x10) : nullptr;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd21000 | 0 | CALL | - | const:0xd20000:8 |
| ram:0xd21000 | 1 | INT_NOTEQUAL | unique:0xd21108:1 | register:0x0:8, const:0x0:8 |
| ram:0xd21000 | 2 | CBRANCH | - | const:0xd21003:8, unique:0xd21108:1 |
| ram:0xd21001 | 0 | BRANCH | - | const:0xd21002:8 |
| ram:0xd21002 | 0 | RETURN | - | const:0x0:8 |
| ram:0xd21003 | 0 | INT_ADD | unique:0xd21100:8 | register:0x0:8, const:0x10:8 |
| ram:0xd21003 | 1 | COPY | register:0x0:8 | unique:0xd21100:8 |
| ram:0xd21003 | 2 | BRANCH | - | const:0xd21002:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  B_F1_4["block 4"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_4
  B_F1_1 -->|e3 / guarded| B_F1_2
  B_F1_2 -->|e4 / unconditional| B_F1_3
  B_F1_4 -->|e5 / unconditional| B_F1_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `value:v1[register:0:8] != const:0:8` | no |
| 3 | 1 | 2 | `value:v1[register:0:8] == const:0:8` | no |
| 4 | 2 | 3 | `true` | no |
| 5 | 4 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function covariant_secondary_base_return_caller

Entry: `ram:0xd22000`; graph revision: 3; operations: 5; values: 8.

### Independent source-model oracle

```c
unsigned int read_covariant_id(fx_Derived *complete) {
    fx_Base *base = covariant_thunk(complete);
    return base->id;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd22000 | 0 | CALL | - | const:0xd21000:8 |
| ram:0xd22000 | 1 | INT_ADD | unique:0xd22100:8 | register:0x0:8, const:0x8:8 |
| ram:0xd22000 | 2 | LOAD | unique:0xd22108:4 | const:0x1:8, unique:0xd22100:8 |
| ram:0xd22000 | 3 | COPY | register:0x0:4 | unique:0xd22108:4 |
| ram:0xd22000 | 4 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 4 bytes | read | 8 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O10 (F0/V3), O11 (F0/V4) |
| 1 | O24 (F1/V3), O25 (F1/V4) |
| 2 | O32 (F2/V1), O33 (F2/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O8, O10, O11 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1 | O24, O25 | `copy.same-width.bits.v1` |
| 2 | O32, O33 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O22 (covariant_secondary_base_return_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O19 (covariant_secondary_base_return_caller / op3)` |
| `O22 (covariant_secondary_base_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O19 (covariant_secondary_base_return_caller / op3)` |
| `O23 (covariant_secondary_base_return_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O19 (covariant_secondary_base_return_caller / op3)` |
| `O23 (covariant_secondary_base_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O19 (covariant_secondary_base_return_caller / op3)` |
| `O9 (covariant_secondary_base_return_thunk / V2)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O1 (covariant_secondary_base_return_thunk / op2)` |
| `O8 (covariant_secondary_base_return_thunk / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O1 (covariant_secondary_base_return_thunk / op2)` |
| `O9 (covariant_secondary_base_return_thunk / V2)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O2 (covariant_secondary_base_return_thunk / op3)` |
| `O10 (covariant_secondary_base_return_thunk / V3)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O5 (covariant_secondary_base_return_thunk / op6)` |
| `O8 (covariant_secondary_base_return_thunk / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O5 (covariant_secondary_base_return_thunk / op6)` |
| `O12 (covariant_secondary_base_return_thunk / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O0 (covariant_secondary_base_return_thunk / op1)` |
| `O23 (covariant_secondary_base_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O19 (covariant_secondary_base_return_caller / op3)` |
| `O26 (covariant_secondary_base_return_caller / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O11 (covariant_secondary_base_return_thunk / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))` | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O32 (covariant_derived_implementation / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) &#124;&#124; (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560))))` | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O22 (covariant_secondary_base_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O19 (covariant_secondary_base_return_caller / op3)` |
| `O10 (covariant_secondary_base_return_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))` | `O6 (covariant_secondary_base_return_thunk / op7)` |
| `O33 (covariant_derived_implementation / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) &#124;&#124; (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560))))` | `O30 (covariant_derived_implementation / op1)` |
| `O11 (covariant_secondary_base_return_thunk / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))` | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O32 (covariant_derived_implementation / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) &#124;&#124; (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560))))` | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O35 (covariant_secondary_base_return_thunk / V9223372036854775843)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (true)` | `O0 (covariant_secondary_base_return_thunk / op1)` |
| `O10 (covariant_secondary_base_return_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))` | `O6 (covariant_secondary_base_return_thunk / op7)` |
| `O33 (covariant_derived_implementation / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) &#124;&#124; (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560))))` | `O30 (covariant_derived_implementation / op1)` |
| `O36 (covariant_secondary_base_return_caller / V9223372036854775844)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && (true)` | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O35 (covariant_secondary_base_return_thunk / V9223372036854775843)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (true)` | `O0 (covariant_secondary_base_return_thunk / op1)` |
| `O36 (covariant_secondary_base_return_caller / V9223372036854775844)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && (true)` | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O32 (covariant_derived_implementation / V1)` | integer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (target(covariant_derived_implementation@ram:13762560))` | `O0 (covariant_secondary_base_return_thunk / op1)` |
| `O11 (covariant_secondary_base_return_thunk / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O6 (covariant_secondary_base_return_thunk / op7)` |
| `O33 (covariant_derived_implementation / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (target(covariant_derived_implementation@ram:13762560))` | `O30 (covariant_derived_implementation / op1)` |
| `O22 (covariant_secondary_base_return_caller / V1)` | integer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))` | `O17 (covariant_secondary_base_return_caller / op1)` |
| `O8 (covariant_secondary_base_return_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `(callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))) && ((true && value:v1[register:0:8] != const:0:8))` | `O5 (covariant_secondary_base_return_thunk / op6)` |
| `O8 (covariant_secondary_base_return_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `(callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))) && ((true && value:v1[register:0:8] != const:0:8))` | `O5 (covariant_secondary_base_return_thunk / op6)` |
| `O32 (covariant_derived_implementation / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (target(covariant_derived_implementation@ram:13762560))` | `O0 (covariant_secondary_base_return_thunk / op1)` |
| `O32 (covariant_derived_implementation / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (target(covariant_derived_implementation@ram:13762560))` | `O0 (covariant_secondary_base_return_thunk / op1)` |
| `O33 (covariant_derived_implementation / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (target(covariant_derived_implementation@ram:13762560))` | `O30 (covariant_derived_implementation / op1)` |
| `O33 (covariant_derived_implementation / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-6139e52a892ddae15059b175c10b183e457fcc14821ee4ab66b527a9e0c1eea8,op=1) && (target(covariant_derived_implementation@ram:13762560))` | `O30 (covariant_derived_implementation / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / covariant_secondary_base_return_caller / G0 +0x8 / 4 bytes / operation covariant_secondary_base_return_caller O3 / constant address / original guard C0 `true` | — | covariant_secondary_base_return_thunk O4 -> covariant_secondary_base_return_caller O1 | C4 / covariant_secondary_base_return_caller / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))` |
| field #0 / local observation / covariant_secondary_base_return_caller / G0 +0x8 / 4 bytes / operation covariant_secondary_base_return_caller O3 / constant address / original guard C0 `true` | — | covariant_derived_implementation O1 -> covariant_secondary_base_return_caller O1 | C5 / covariant_secondary_base_return_caller / `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) || (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560))))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | O33 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F0 | O8 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O35 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O22 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O22 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F0 | - | B1 | e2 | `!=` | O8 (64) | O13 (64) | O1 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C7 | C4 | covariant_secondary_base_return_caller / F1 | `callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))` |
| C7 | C6 | covariant_secondary_base_return_thunk / F0 | `(true && value:v1[register:0:8] != const:0:8)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O35 | F0 | `register:0x8:8` |
| O36 | F1 | `register:0x8:8` |
```mermaid
flowchart LR
  O8["F0 / V1"]
  O9["F0 / V2"]
  O10["F0 / V3"]
  O11["F0 / V4"]
  O13["F0 / V6"]
  O16["F0 / V9"]
  O22["F1 / V1"]
  O23["F1 / V2"]
  O24["F1 / V3"]
  O25["F1 / V4"]
  O27["F1 / V6"]
  O28["F1 / V7"]
  O32["F2 / V1"]
  O33["F2 / V2"]
  O35["F0 / implicit input register:0x8:8"]
  O36["F1 / implicit input register:0x8:8"]
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O19| O23
  O8 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O9
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O9
  O8 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O10
  O8 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O5| O10
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O10
  O10 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O11
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O23
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O18| O23
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O19| O24
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O19| O24
  O24 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O20| O25
  O33 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O30| O32
  O35 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1 / boundary O0| O33
  O35 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1 / boundary O0| O33
  O32 -.->|call return / call return transfer / 0..64 to 0..64 / c2 / boundary O0| O8
  O32 -.->|exact bits / call return transfer / 0..64 to 0..64 / c2 / boundary O0| O8
  O36 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O35
  O36 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O35
  O11 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O17| O22
  O11 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O17| O22
  O32 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O17| O22
  O32 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O17| O22
  O10 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O6| O11
  O33 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O30| O32
  O35 -.->|same object / call argument transfer / 0..64 to 0..64 / c1 / boundary O0| O33
  O36 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O17| O35
  O11 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O17| O22
  O32 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O17| O22
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O19| O23
  O8 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O5| O10
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O18| O23
  O32 -.->|same object / call return transfer / 0..64 to 0..64 / c2 / boundary O0| O8
  O8 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O5| O10
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O18| O23
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 19 |
| computed dependency | computed | O8 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O13 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O8 | unspecified | O10 | unspecified | - | `true` | may | 5 |
| semantic quantity | computed | O8 | unspecified | O10 | unspecified | - | `true` | hypothesis | 5 |
| computed dependency | computed | O16 | unspecified | O10 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O10 | [0,64) | O11 | [0,64) | - | `true` | must | 6 |
| computed dependency | address calculation | O22 | unspecified | O23 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O27 | unspecified | O23 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O28 | unspecified | O24 | unspecified | - | `true` | may | 19 |
| computed dependency | memory load | O23 | unspecified | O24 | unspecified | - | `true` | may | 19 |
| exact bits | exact identity | O24 | [0,32) | O25 | [0,32) | - | `true` | must | 20 |
| exact bits | exact identity | O33 | [0,64) | O32 | [0,64) | - | `true` | must | 30 |
| call argument | call argument transfer | O35 | [0,64) | O33 | [0,64) | 1 | `true` | may | 0 |
| exact bits | call argument transfer | O35 | [0,64) | O33 | [0,64) | 1 | `true` | may | 0 |
| call return | call return transfer | O32 | [0,64) | O8 | [0,64) | 2 | `target(covariant_derived_implementation@ram:13762560)` | may | 0 |
| exact bits | call return transfer | O32 | [0,64) | O8 | [0,64) | 2 | `target(covariant_derived_implementation@ram:13762560)` | may | 0 |
| call argument | call argument transfer | O36 | [0,64) | O35 | [0,64) | 3 | `true` | may | 17 |
| exact bits | call argument transfer | O36 | [0,64) | O35 | [0,64) | 3 | `true` | may | 17 |
| call return | call return transfer | O11 | [0,64) | O22 | [0,64) | 4 | `(target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8))` | may | 17 |
| exact bits | call return transfer | O11 | [0,64) | O22 | [0,64) | 4 | `(target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8))` | may | 17 |
| call return | call return transfer | O32 | [0,64) | O22 | [0,64) | 5 | `(target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) || (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560)))` | may | 17 |
| exact bits | call return transfer | O32 | [0,64) | O22 | [0,64) | 5 | `(target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) || (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560)))` | may | 17 |
| same object | exact identity | O10 | [0,64) | O11 | [0,64) | - | `true` | must | 6 |
| same object | exact identity | O33 | [0,64) | O32 | [0,64) | - | `true` | must | 30 |
| same object | call argument transfer | O35 | [0,64) | O33 | [0,64) | 1 | `true` | may | 0 |
| same object | call argument transfer | O36 | [0,64) | O35 | [0,64) | 3 | `true` | may | 17 |
| same object | call return transfer | O11 | [0,64) | O22 | [0,64) | 4 | `(target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8))` | may | 17 |
| same object | call return transfer | O32 | [0,64) | O22 | [0,64) | 5 | `(target(covariant_secondary_base_return_thunk@ram:13766656) && (((true && value:v1[register:0:8] != const:0:8) || (true && value:v1[register:0:8] == const:0:8)) && value:v1[register:0:8] == const:0:8 && target(covariant_derived_implementation@ram:13762560)))` | may | 17 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 19 |
| address expression / delta +16 bytes | address calculation | O8 | unspecified | O10 | unspecified | 7 | `(callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))) && ((true && value:v1[register:0:8] != const:0:8))` | may | 5 |
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 18 |
| same object | call return transfer | O32 | [0,64) | O8 | [0,64) | 2 | `target(covariant_derived_implementation@ram:13762560)` | may | 0 |
| subobject / delta +16 bytes | address calculation | O8 | unspecified | O10 | unspecified | 7 | `(callsite(psm-function-sha256-v1-bb418738e99a207f4112a7f173bbb83a0d1d30a9cef5fe05652576434e5e48e7,op=1) && ((target(covariant_secondary_base_return_thunk@ram:13766656) && (true && value:v1[register:0:8] != const:0:8)))) && ((true && value:v1[register:0:8] != const:0:8))` | may | 5 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 18 |

## Independent machine oracle

### MUST

- The thunk's implementation return is matched to its own callsite and the caller's field read is based on the thunk's returned RAX value.
- The caller's return query retains two guarded alternatives: the unchanged implementation result for null and the +0x10 COPY result only for the non-null arm.
- The secondary-base view carries a +0x10 byte displacement under a typed non-null guard.

### MAY

- A may-strength view can remain when interprocedural target coverage is open.

### MUST NOT

- The null alternative is not adjusted by +0x10.
- The computed return pointer is not ExactBits with the derived pointer.
- The caller's Base-relative +0x08 access is not rebased as a complete-object +0x18 declaration.

## Unresolved frontiers

No unresolved frontiers were returned.
