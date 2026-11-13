# S3_14CloneInlineWrapperProvenance

Two address-distinct functions contain cloned Low P-code field readers. A third function wraps one clone, and a dispatcher also contains the same field LOAD inline. The semantic model must preserve every machine access and call boundary while sharing only the compatible observed layout shape.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.14_clone_inline_wrapper_provenance` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 4 / 22 / 32 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 0 |
| Relations / fields / type uses / frontiers | 54 / 7 / 55 / 0 |
| Source instructions / exact encodings / observed bytes | 21 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s3_14_forwarding_wrapper` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `s3_14_clone_b` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `s3_14_clone_a` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `s3_14_dispatch_shapes` | 0 / 11 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `s3_14_forwarding_wrapper` at `ram:0xa44300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s3_14_clone_b` at `ram:0xa44200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s3_14_clone_a` at `ram:0xa44100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s3_14_dispatch_shapes` at `ram:0xa44000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s3_14_dispatch_shapes

Entry: `ram:0xa44000`; graph revision: 1; operations: 12; values: 16.

### Independent source-model oracle

```c
struct fx_CommonThing {
    unsigned long long id;
    unsigned int type;
    unsigned int padding;
    unsigned long long state;
};
void fx_dispatch(fx_CommonThing *a, fx_CommonThing *b) {
    fx_clone_a(a);
    fx_clone_b(b);
    fx_wrapper(a);
    observe64(read64((uintptr_t)a + 0x10)); // inlined equivalent; no CALL
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44000 | 0 | COPY | unique:0xa44100:8 | register:0x8:8 |
| ram:0xa44000 | 1 | COPY | unique:0xa44108:8 | register:0x10:8 |
| ram:0xa44001 | 0 | CALL | - | const:0xa44100:8 |
| ram:0xa44002 | 0 | COPY | register:0x8:8 | unique:0xa44108:8 |
| ram:0xa44003 | 0 | CALL | - | const:0xa44200:8 |
| ram:0xa44004 | 0 | COPY | register:0x8:8 | unique:0xa44100:8 |
| ram:0xa44005 | 0 | CALL | - | const:0xa44300:8 |
| ram:0xa44006 | 0 | COPY | register:0x8:8 | unique:0xa44100:8 |
| ram:0xa44007 | 0 | INT_ADD | unique:0xa44120:8 | register:0x8:8, const:0x10:8 |
| ram:0xa44008 | 0 | LOAD | unique:0xa44128:8 | const:0x1:8, unique:0xa44120:8 |
| ram:0xa44009 | 0 | COPY | register:0x0:8 | unique:0xa44128:8 |
| ram:0xa4400a | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
  B_F0_3 -->|e4 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 10 | 8 bytes | read | 16 | yes |

## Function s3_14_clone_a

Entry: `ram:0xa44100`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
void fx_clone_a(fx_CommonThing *p) {
    observe64(read64((uintptr_t)p + 0x10));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44100 | 0 | INT_ADD | unique:0xa44200:8 | register:0x8:8, const:0x10:8 |
| ram:0xa44101 | 0 | LOAD | unique:0xa44208:8 | const:0x1:8, unique:0xa44200:8 |
| ram:0xa44102 | 0 | COPY | register:0x0:8 | unique:0xa44208:8 |
| ram:0xa44103 | 0 | RETURN | - | const:0x0:8 |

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

## Function s3_14_clone_b

Entry: `ram:0xa44200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void fx_clone_b(fx_CommonThing *p) {
    observe64(read64((uintptr_t)p + 0x10)); // cloned Low P-code shape, distinct instructions
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44200 | 0 | INT_ADD | unique:0xa44300:8 | register:0x8:8, const:0x10:8 |
| ram:0xa44201 | 0 | LOAD | unique:0xa44308:8 | const:0x1:8, unique:0xa44300:8 |
| ram:0xa44202 | 0 | COPY | register:0x0:8 | unique:0xa44308:8 |
| ram:0xa44203 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 16 | no |

## Function s3_14_forwarding_wrapper

Entry: `ram:0xa44300`; graph revision: 4; operations: 2; values: 2.

### Independent source-model oracle

```c
void fx_wrapper(fx_CommonThing *p) {
    fx_clone_a(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44300 | 0 | CALL | - | const:0xa44100:8 |
| ram:0xa44301 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / unconditional| B_F3_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O9 (F1/V2), O10 (F1/V3) |
| 1 | O20 (F2/V2), O21 (F2/V3) |
| 2 | O38 (F3/V1), O41 (F3/V4), O42 (F3/V5), O46 (F3/V9) |
| 3 | O39 (F3/V2), O40 (F3/V3), O47 (F3/V10) |
| 4 | O44 (F3/V7), O45 (F3/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O10 | `copy.same-width.bits.v1` |
| 1 | O20, O21 | `copy.same-width.bits.v1` |
| 2 | O38, O41, O42, O46 | `copy.same-width.bits.v1` |
| 3 | O39, O40, O47 | `copy.same-width.bits.v1` |
| 4 | O44, O45 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O9 / delta 0 |
| G2 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4 / original machine field #1 / source guard context C1 `true` via call O7 / actual O4 / delta 0 |
| G2 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G11 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O3 / delta 0 |
| G12 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O1 / actual O9223372036854775862 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G2, G11, G12 | 1 | yes | +0x10/8B / R | F0, F1, F2, F3, F4, F5, F6 |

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
| G12 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O11 (s3_14_clone_b / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (s3_14_clone_b / op2)` |
| `O11 (s3_14_clone_b / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (s3_14_clone_b / op2)` |
| `O8 (s3_14_clone_b / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (s3_14_clone_b / op2)` |
| `O8 (s3_14_clone_b / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (s3_14_clone_b / op2)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (s3_14_clone_a / op2)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (s3_14_clone_a / op2)` |
| `O19 (s3_14_clone_a / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (s3_14_clone_a / op2)` |
| `O19 (s3_14_clone_a / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (s3_14_clone_a / op2)` |
| `O46 (s3_14_dispatch_shapes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O35 (s3_14_dispatch_shapes / op10)` |
| `O46 (s3_14_dispatch_shapes / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O35 (s3_14_dispatch_shapes / op10)` |
| `O43 (s3_14_dispatch_shapes / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O35 (s3_14_dispatch_shapes / op10)` |
| `O43 (s3_14_dispatch_shapes / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O35 (s3_14_dispatch_shapes / op10)` |
| `O2 (s3_14_forwarding_wrapper / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O0 (s3_14_forwarding_wrapper / op1)` |
| `O8 (s3_14_clone_b / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (s3_14_clone_b / op2)` |
| `O19 (s3_14_clone_a / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (s3_14_clone_a / op2)` |
| `O43 (s3_14_dispatch_shapes / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O35 (s3_14_dispatch_shapes / op10)` |
| `O48 (s3_14_dispatch_shapes / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O28 (s3_14_dispatch_shapes / op3)` |
| `O49 (s3_14_dispatch_shapes / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O30 (s3_14_dispatch_shapes / op5)` |
| `O50 (s3_14_dispatch_shapes / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O32 (s3_14_dispatch_shapes / op7)` |
| `O40 (s3_14_dispatch_shapes / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` | `O30 (s3_14_dispatch_shapes / op5)` |
| `O54 (s3_14_forwarding_wrapper / V9223372036854775862)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | `O0 (s3_14_forwarding_wrapper / op1)` |
| `O46 (s3_14_dispatch_shapes / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | `O28 (s3_14_dispatch_shapes / op3)` |
| `O38 (s3_14_dispatch_shapes / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O26 (s3_14_dispatch_shapes / op1)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | `O28 (s3_14_dispatch_shapes / op3)` |
| `O42 (s3_14_dispatch_shapes / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O35 (s3_14_dispatch_shapes / op10)` |
| `O11 (s3_14_clone_b / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (s3_14_clone_b / op2)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (s3_14_clone_a / op2)` |
| `O42 (s3_14_dispatch_shapes / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O35 (s3_14_dispatch_shapes / op10)` |
| `O39 (s3_14_dispatch_shapes / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` | `O29 (s3_14_dispatch_shapes / op4)` |
| `O41 (s3_14_dispatch_shapes / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` | `O32 (s3_14_dispatch_shapes / op7)` |
| `O41 (s3_14_dispatch_shapes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O31 (s3_14_dispatch_shapes / op6)` |
| `O42 (s3_14_dispatch_shapes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O33 (s3_14_dispatch_shapes / op8)` |
| `O19 (s3_14_clone_a / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O16 (s3_14_clone_a / op2)` |
| `O38 (s3_14_dispatch_shapes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O33 (s3_14_dispatch_shapes / op8)` |
| `O40 (s3_14_dispatch_shapes / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` | `O30 (s3_14_dispatch_shapes / op5)` |
| `O54 (s3_14_forwarding_wrapper / V9223372036854775862)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | `O0 (s3_14_forwarding_wrapper / op1)` |
| `O46 (s3_14_dispatch_shapes / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | `O28 (s3_14_dispatch_shapes / op3)` |
| `O38 (s3_14_dispatch_shapes / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O33 (s3_14_dispatch_shapes / op8)` |
| `O47 (s3_14_dispatch_shapes / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` | `O27 (s3_14_dispatch_shapes / op2)` |
| `O38 (s3_14_dispatch_shapes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` | `O31 (s3_14_dispatch_shapes / op6)` |
| `O54 (s3_14_forwarding_wrapper / V9223372036854775862)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` | `O32 (s3_14_dispatch_shapes / op7)` |
| `O39 (s3_14_dispatch_shapes / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` | `O29 (s3_14_dispatch_shapes / op4)` |
| `O41 (s3_14_dispatch_shapes / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` | `O32 (s3_14_dispatch_shapes / op7)` |
| `O46 (s3_14_dispatch_shapes / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O26 (s3_14_dispatch_shapes / op1)` |
| `O46 (s3_14_dispatch_shapes / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` | `O26 (s3_14_dispatch_shapes / op1)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | `O0 (s3_14_forwarding_wrapper / op1)` |
| `O47 (s3_14_dispatch_shapes / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` | `O27 (s3_14_dispatch_shapes / op2)` |
| `O38 (s3_14_dispatch_shapes / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` | `O31 (s3_14_dispatch_shapes / op6)` |
| `O46 (s3_14_dispatch_shapes / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` | `O26 (s3_14_dispatch_shapes / op1)` |
| `O19 (s3_14_clone_a / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | `O15 (s3_14_clone_a / op1)` |
| `O19 (s3_14_clone_a / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | `O15 (s3_14_clone_a / op1)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | `O15 (s3_14_clone_a / op1)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | `O15 (s3_14_clone_a / op1)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | `O15 (s3_14_clone_a / op1)` |
| `O22 (s3_14_clone_a / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | `O15 (s3_14_clone_a / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / s3_14_clone_b / G0 +0x10 / 8 bytes / operation s3_14_clone_b O2 / constant address / original guard C0 `true` | field #3 / s3_14_dispatch_shapes / G11 +0x10 / 8 bytes (delta +0x0, may; constant address; context C10: true) | s3_14_dispatch_shapes O3 -> s3_14_clone_b O4 | C5 / s3_14_dispatch_shapes / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` |
| field #1 / local observation / s3_14_clone_a / G1 +0x10 / 8 bytes / operation s3_14_clone_a O2 / constant address / original guard C1 `true` | field #4 / s3_14_forwarding_wrapper / G12 +0x10 / 8 bytes (delta +0x0, may; constant address; context C11: true) | s3_14_forwarding_wrapper O9223372036854775862 -> s3_14_clone_a O4 | C3 / s3_14_forwarding_wrapper / `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` |
| field #1 / local observation / s3_14_clone_a / G1 +0x10 / 8 bytes / operation s3_14_clone_a O2 / constant address / original guard C1 `true` | field #5 / s3_14_dispatch_shapes / G2 +0x10 / 8 bytes (delta +0x0, may; constant address; context C12: true) | s3_14_dispatch_shapes O9 -> s3_14_clone_a O4 | C4 / s3_14_dispatch_shapes / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` |
| field #4 / immediate parent #1 / s3_14_forwarding_wrapper / G12 +0x10 / 8 bytes / operation s3_14_clone_a O2 / constant address / original guard C1 `true` | field #6 / s3_14_dispatch_shapes / G2 +0x10 / 8 bytes (delta +0x0, may; constant address; context C13: true) | s3_14_dispatch_shapes O4 -> s3_14_forwarding_wrapper O9223372036854775862 | C6 / s3_14_dispatch_shapes / `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O22 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F3 | O22 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F3 | O11 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F3 | O54 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C0 | s3_14_clone_b / F1 | `true` |
| C10 | C5 | s3_14_dispatch_shapes / F3 | `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=5) && (true)` |
| C11 | C1 | s3_14_clone_a / F2 | `true` |
| C11 | C3 | s3_14_forwarding_wrapper / F0 | `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` |
| C12 | C1 | s3_14_clone_a / F2 | `true` |
| C12 | C4 | s3_14_dispatch_shapes / F3 | `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` |
| C13 | C6 | s3_14_dispatch_shapes / F3 | `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=7) && (true)` |
| C13 | C11 | function-neutral | `projected F0 AND(context#3, context#1)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O54 | F0 | `register:0x8:8` |
```mermaid
flowchart LR
  O8["F1 / V1"]
  O9["F1 / V2"]
  O10["F1 / V3"]
  O11["F1 / V4"]
  O12["F1 / V5"]
  O13["F1 / V6"]
  O19["F2 / V1"]
  O20["F2 / V2"]
  O21["F2 / V3"]
  O22["F2 / V4"]
  O23["F2 / V5"]
  O24["F2 / V6"]
  O38["F3 / V1"]
  O39["F3 / V2"]
  O40["F3 / V3"]
  O41["F3 / V4"]
  O42["F3 / V5"]
  O43["F3 / V6"]
  O44["F3 / V7"]
  O45["F3 / V8"]
  O46["F3 / V9"]
  O47["F3 / V10"]
  O51["F3 / V14"]
  O52["F3 / V15"]
  O54["F0 / implicit input register:0x8:8"]
  O11 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O8
  O22 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O19
  O42 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O43
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O8
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O8
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O9
  O9 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6| O10
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O19
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O19
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O20
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O20
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O17| O21
  O46 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O26| O38
  O47 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27| O39
  O39 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O29| O40
  O38 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O31| O41
  O38 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O33| O42
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O43
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O43
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O44
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O44
  O44 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O36| O45
  O54 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O0| O22
  O54 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O0| O22
  O46 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O22
  O46 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O22
  O40 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O11
  O40 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O11
  O41 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O32| O54
  O41 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O32| O54
  O46 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O26| O38
  O47 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O27| O39
  O39 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O29| O40
  O38 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O31| O41
  O38 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O33| O42
  O54 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O0| O22
  O46 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O22
  O40 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O30| O11
  O41 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O32| O54
  O11 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O8
  O22 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O19
  O42 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O43
  O11 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O8
  O22 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O19
  O22 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O19
  O22 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O15| O19
  O42 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O43
  O11 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O8
  O22 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O19
  O22 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O19
  O22 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O15| O19
  O42 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O43
  O20 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O44
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O11 | unspecified | O8 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 1 | `true` | must | 16 |
| address expression / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 2 | `true` | must | 35 |
| computed dependency | address calculation | O11 | unspecified | O8 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O12 | unspecified | O8 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O13 | unspecified | O9 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O9 | [0,64) | O10 | [0,64) | - | `true` | must | 6 |
| computed dependency | address calculation | O22 | unspecified | O19 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O23 | unspecified | O19 | unspecified | - | `true` | may | 15 |
| computed dependency | memory load | O24 | unspecified | O20 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O19 | unspecified | O20 | unspecified | - | `true` | may | 16 |
| exact bits | exact identity | O20 | [0,64) | O21 | [0,64) | - | `true` | must | 17 |
| exact bits | exact identity | O46 | [0,64) | O38 | [0,64) | - | `true` | must | 26 |
| exact bits | exact identity | O47 | [0,64) | O39 | [0,64) | - | `true` | must | 27 |
| exact bits | exact identity | O39 | [0,64) | O40 | [0,64) | - | `true` | must | 29 |
| exact bits | exact identity | O38 | [0,64) | O41 | [0,64) | - | `true` | must | 31 |
| exact bits | exact identity | O38 | [0,64) | O42 | [0,64) | - | `true` | must | 33 |
| computed dependency | address calculation | O42 | unspecified | O43 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O51 | unspecified | O43 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O52 | unspecified | O44 | unspecified | - | `true` | may | 35 |
| computed dependency | memory load | O43 | unspecified | O44 | unspecified | - | `true` | may | 35 |
| exact bits | exact identity | O44 | [0,64) | O45 | [0,64) | - | `true` | must | 36 |
| call argument | call argument transfer | O54 | [0,64) | O22 | [0,64) | 3 | `true` | may | 0 |
| exact bits | call argument transfer | O54 | [0,64) | O22 | [0,64) | 3 | `true` | may | 0 |
| call argument | call argument transfer | O46 | [0,64) | O22 | [0,64) | 4 | `true` | may | 28 |
| exact bits | call argument transfer | O46 | [0,64) | O22 | [0,64) | 4 | `true` | may | 28 |
| call argument | call argument transfer | O40 | [0,64) | O11 | [0,64) | 5 | `true` | may | 30 |
| exact bits | call argument transfer | O40 | [0,64) | O11 | [0,64) | 5 | `true` | may | 30 |
| call argument | call argument transfer | O41 | [0,64) | O54 | [0,64) | 6 | `true` | may | 32 |
| exact bits | call argument transfer | O41 | [0,64) | O54 | [0,64) | 6 | `true` | may | 32 |
| same object | exact identity | O46 | [0,64) | O38 | [0,64) | - | `true` | must | 26 |
| same object | exact identity | O47 | [0,64) | O39 | [0,64) | - | `true` | must | 27 |
| same object | exact identity | O39 | [0,64) | O40 | [0,64) | - | `true` | must | 29 |
| same object | exact identity | O38 | [0,64) | O41 | [0,64) | - | `true` | must | 31 |
| same object | exact identity | O38 | [0,64) | O42 | [0,64) | - | `true` | must | 33 |
| same object | call argument transfer | O54 | [0,64) | O22 | [0,64) | 3 | `true` | may | 0 |
| same object | call argument transfer | O46 | [0,64) | O22 | [0,64) | 4 | `true` | may | 28 |
| same object | call argument transfer | O40 | [0,64) | O11 | [0,64) | 5 | `true` | may | 30 |
| same object | call argument transfer | O41 | [0,64) | O54 | [0,64) | 6 | `true` | may | 32 |
| subobject / delta +16 bytes | address calculation | O11 | unspecified | O8 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 1 | `true` | must | 16 |
| subobject / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 2 | `true` | must | 35 |
| address expression / delta +16 bytes | address calculation | O11 | unspecified | O8 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 3 | `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | may | 15 |
| address expression / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 4 | `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | may | 15 |
| address expression / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 2 | `true` | must | 34 |
| subobject / delta +16 bytes | address calculation | O11 | unspecified | O8 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 1 | `true` | must | 15 |
| subobject / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 3 | `callsite(psm-function-sha256-v1-49fbf984fe6ddb4127fbe6ec9a645d194b7869faf778d009ab6aa69b7a9ba7b2,op=1) && (true)` | may | 15 |
| subobject / delta +16 bytes | address calculation | O22 | unspecified | O19 | unspecified | 4 | `callsite(psm-function-sha256-v1-e4db0e53dd9c1db8d4b07f765d285a6dea30c41b234d56dbf9298429d92f2421,op=3) && (true)` | may | 15 |
| subobject / delta +16 bytes | address calculation | O42 | unspecified | O43 | unspecified | 2 | `true` | must | 34 |
| compatible type | unspecified | O20 | unspecified | O44 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The caller's RCX and RDX values reach separate +0x10/8-byte LOAD observations in clone A and clone B.
- The wrapper contains one real direct CALL to clone A; the inline-equivalent LOAD remains in the caller without a synthetic call boundary.
- All three exact machine reads retain distinct operation-occurrence provenance and compatible layout shape.

### MAY

- The matching clone shapes are a shared observed-layout candidate.

### MUST NOT

- Equal Low P-code shape proves equal source methods, nominal types, or runtime object identity.
- Clone A and clone B field observations are collapsed into one machine-provenance row.
- The inline-expanded LOAD creates a synthetic CALL or CALLIND.

## Unresolved frontiers

No unresolved frontiers were returned.
