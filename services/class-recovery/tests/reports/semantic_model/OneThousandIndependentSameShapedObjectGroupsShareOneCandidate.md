# OneThousandIndependentSameShapedObjectGroupsShareOneCandidate

1000 independent Low-P-code functions read the same +0x20 four-byte field from distinct RCX entries. One observed-layout candidate summarizes their compatible shape while object groups and type identities remain independent.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `same-shape-independent-one-thousand-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1000 / 4000 / 7000 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1000 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 9000 / 1000 / 6000 / 0 |
| Source instructions / exact encodings / observed bytes | 1000 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l6_same_shape_reader_000330` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000240` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000740` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000386` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000662` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000220` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000862` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000195` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000153` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000590` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000672` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000931` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000545` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000164` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000442` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_000317` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 1000; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l6_same_shape_reader_000330` at `ram:0x5a002940` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000240` at `ram:0x5a001e00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000740` at `ram:0x5a005c80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000386` at `ram:0x5a003040` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000662` at `ram:0x5a0052c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000220` at `ram:0x5a001b80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000862` at `ram:0x5a006bc0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000195` at `ram:0x5a001860` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000153` at `ram:0x5a001320` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000590` at `ram:0x5a0049c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000672` at `ram:0x5a005400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000931` at `ram:0x5a007460` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000545` at `ram:0x5a004420` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000164` at `ram:0x5a001480` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000442` at `ram:0x5a003740` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_000317` at `ram:0x5a0027a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 16 evenly sampled rows out of 1000; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function l6_same_shape_reader_000000

Entry: `ram:0x5a000000`; graph revision: 1; operations: 4; values: 7.

### Independent source-model oracle

```c
struct SameShape000000 { unsigned char reserved[0x20]; unsigned int observed; };
unsigned int l6_same_shape_reader_000000(SameShape000000 *p) { unsigned int ignored = p->observed; (void)ignored; return 0; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x5a000000 | 0 | INT_ADD | unique:0x5a000100:8 | register:0x8:8, const:0x20:8 |
| ram:0x5a000000 | 1 | LOAD | unique:0x5a000108:4 | const:0x1:8, unique:0x5a000100:8 |
| ram:0x5a000000 | 2 | COPY | register:0x0:4 | unique:0x5a000108:4 |
| ram:0x5a000000 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function l6_same_shape_reader_000500

Entry: `ram:0x5a003e80`; graph revision: 501; operations: 4; values: 7.

### Independent source-model oracle

```c
struct SameShape000500 { unsigned char reserved[0x20]; unsigned int observed; };
unsigned int l6_same_shape_reader_000500(SameShape000500 *p) { unsigned int ignored = p->observed; (void)ignored; return 0; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x5a003e80 | 0 | INT_ADD | unique:0x5a003f80:8 | register:0x8:8, const:0x20:8 |
| ram:0x5a003e80 | 1 | LOAD | unique:0x5a003f88:4 | const:0x1:8, unique:0x5a003f80:8 |
| ram:0x5a003e80 | 2 | COPY | register:0x0:4 | unique:0x5a003f88:4 |
| ram:0x5a003e80 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function l6_same_shape_reader_000999

Entry: `ram:0x5a007ce0`; graph revision: 1000; operations: 4; values: 7.

### Independent source-model oracle

```c
struct SameShape000999 { unsigned char reserved[0x20]; unsigned int observed; };
unsigned int l6_same_shape_reader_000999(SameShape000999 *p) { unsigned int ignored = p->observed; (void)ignored; return 0; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x5a007ce0 | 0 | INT_ADD | unique:0x5a007de0:8 | register:0x8:8, const:0x20:8 |
| ram:0x5a007ce0 | 1 | LOAD | unique:0x5a007de8:4 | const:0x1:8, unique:0x5a007de0:8 |
| ram:0x5a007ce0 | 2 | COPY | register:0x0:4 | unique:0x5a007de8:4 |
| ram:0x5a007ce0 | 3 | RETURN | - | const:0x0:8 |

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
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 66 | O731 (F66/V2), O732 (F66/V3) |
| 133 | O1468 (F133/V2), O1469 (F133/V3) |
| 199 | O2194 (F199/V2), O2195 (F199/V3) |
| 266 | O2931 (F266/V2), O2932 (F266/V3) |
| 333 | O3668 (F333/V2), O3669 (F333/V3) |
| 399 | O4394 (F399/V2), O4395 (F399/V3) |
| 466 | O5131 (F466/V2), O5132 (F466/V3) |
| 532 | O5857 (F532/V2), O5858 (F532/V3) |
| 599 | O6594 (F599/V2), O6595 (F599/V3) |
| 666 | O7331 (F666/V2), O7332 (F666/V3) |
| 732 | O8057 (F732/V2), O8058 (F732/V3) |
| 799 | O8794 (F799/V2), O8795 (F799/V3) |
| 865 | O9520 (F865/V2), O9521 (F865/V3) |
| 932 | O10257 (F932/V2), O10258 (F932/V3) |
| 999 | O10994 (F999/V2), O10995 (F999/V3) |

_Showing 16 evenly sampled rows out of 1000; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 66 | O731, O732 | `copy.same-width.bits.v1` |
| 133 | O1468, O1469 | `copy.same-width.bits.v1` |
| 199 | O2194, O2195 | `copy.same-width.bits.v1` |
| 266 | O2931, O2932 | `copy.same-width.bits.v1` |
| 333 | O3668, O3669 | `copy.same-width.bits.v1` |
| 399 | O4394, O4395 | `copy.same-width.bits.v1` |
| 466 | O5131, O5132 | `copy.same-width.bits.v1` |
| 532 | O5857, O5858 | `copy.same-width.bits.v1` |
| 599 | O6594, O6595 | `copy.same-width.bits.v1` |
| 666 | O7331, O7332 | `copy.same-width.bits.v1` |
| 732 | O8057, O8058 | `copy.same-width.bits.v1` |
| 799 | O8794, O8795 | `copy.same-width.bits.v1` |
| 865 | O9520, O9521 | `copy.same-width.bits.v1` |
| 932 | O10257, O10258 | `copy.same-width.bits.v1` |
| 999 | O10994, O10995 | `copy.same-width.bits.v1` |

_Showing 16 evenly sampled rows out of 1000; model counts and test assertions cover the complete result._

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G66 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G133 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G199 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G266 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G333 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G399 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G466 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G532 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G599 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G732 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G799 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G865 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G932 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

_Showing 16 evenly sampled rows out of 1000; model counts and test assertions cover the complete result._

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | 1000 groups; sampled 16: G0, G66, G133, G199, G266, G333, G399, G466, G532, G599, G666, G732, G799, G865, G932, G999, ... | 1 | yes | +0x20/4B / R | 1000 supporting field rows; sampled 16: F0, F66, F133, F199, F266, F333, F399, F466, F532, F599, F666, F732, F799, F865, F932, F999, ... |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G133 | unknown origin | - | - | unknown |
| G266 | unknown origin | - | - | unknown |
| G399 | unknown origin | - | - | unknown |
| G533 | unknown origin | - | - | unknown |
| G666 | unknown origin | - | - | unknown |
| G799 | unknown origin | - | - | unknown |
| G932 | unknown origin | - | - | unknown |
| G1066 | unknown origin | - | - | unknown |
| G1199 | unknown origin | - | - | unknown |
| G1332 | unknown origin | - | - | unknown |
| G1465 | unknown origin | - | - | unknown |
| G1599 | unknown origin | - | - | unknown |
| G1732 | unknown origin | - | - | unknown |
| G1865 | unknown origin | - | - | unknown |
| G1999 | unknown origin | - | - | unknown |

_Showing 16 evenly sampled rows out of 2000; model counts and test assertions cover the complete result._

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (F0 / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (F0 / op2)` |
| `O1093 (F99 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C99 / `true` | `O1090 (F99 / op2)` |
| `O2193 (F199 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C199 / `true` | `O2190 (F199 / op2)` |
| `O3293 (F299 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C299 / `true` | `O3290 (F299 / op2)` |
| `O4393 (F399 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C399 / `true` | `O4390 (F399 / op2)` |
| `O5493 (F499 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C499 / `true` | `O5490 (F499 / op2)` |
| `O6593 (F599 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C599 / `true` | `O6590 (F599 / op2)` |
| `O7693 (F699 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C699 / `true` | `O7690 (F699 / op2)` |
| `O8793 (F799 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C799 / `true` | `O8790 (F799 / op2)` |
| `O9893 (F899 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C899 / `true` | `O9890 (F899 / op2)` |
| `O10993 (F999 / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C999 / `true` | `O10990 (F999 / op2)` |
| `O4393 (F399 / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C399 / `true` | `O4390 (F399 / op2)` |
| `O8793 (F799 / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C799 / `true` | `O8790 (F799 / op2)` |
| `O2196 (F199 / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C199 / `true` | `O2190 (F199 / op2)` |
| `O6596 (F599 / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C599 / `true` | `O6590 (F599 / op2)` |
| `O10996 (F999 / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C999 / `true` | `O10990 (F999 / op2)` |

_Showing 16 evenly sampled rows out of 6000; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

_Showing 16 evenly sampled rows out of 2000; model counts and test assertions cover the complete result._

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 9000; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O7["F0 / V4"]
  O434["F39 / V2"]
  O435["F39 / V3"]
  O1754["F159 / V2"]
  O1755["F159 / V3"]
  O2193["F199 / V1"]
  O2196["F199 / V4"]
  O3074["F279 / V2"]
  O3075["F279 / V3"]
  O4393["F399 / V1"]
  O4394["F399 / V2"]
  O4395["F399 / V3"]
  O4396["F399 / V4"]
  O5714["F519 / V2"]
  O5715["F519 / V3"]
  O6593["F599 / V1"]
  O6596["F599 / V4"]
  O7034["F639 / V2"]
  O7035["F639 / V3"]
  O8354["F759 / V2"]
  O8355["F759 / V3"]
  O8793["F799 / V1"]
  O8796["F799 / V4"]
  O9674["F879 / V2"]
  O9675["F879 / V3"]
  O10993["F999 / V1"]
  O10994["F999 / V2"]
  O10995["F999 / V3"]
  O10996["F999 / V4"]
  O7 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O6596 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c599 / boundary O6590| O6593
  O434 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O431| O435
  O1754 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O1751| O1755
  O3074 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O3071| O3075
  O4394 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O4391| O4395
  O5714 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O5711| O5715
  O7034 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7031| O7035
  O8354 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O8351| O8355
  O9674 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O9671| O9675
  O10994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O10991| O10995
  O6596 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c599 / boundary O6590| O6593
  O2196 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c199 / boundary O2189| O2193
  O8796 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c799 / boundary O8789| O8793
  O4396 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c399 / boundary O4389| O4393
  O10996 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c999 / boundary O10989| O10993
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O6596 | unspecified | O6593 | unspecified | 599 | `true` | must | 6590 |
| exact bits | exact identity | O434 | [0,32) | O435 | [0,32) | - | `true` | must | 431 |
| exact bits | exact identity | O1754 | [0,32) | O1755 | [0,32) | - | `true` | must | 1751 |
| exact bits | exact identity | O3074 | [0,32) | O3075 | [0,32) | - | `true` | must | 3071 |
| exact bits | exact identity | O4394 | [0,32) | O4395 | [0,32) | - | `true` | must | 4391 |
| exact bits | exact identity | O5714 | [0,32) | O5715 | [0,32) | - | `true` | must | 5711 |
| exact bits | exact identity | O7034 | [0,32) | O7035 | [0,32) | - | `true` | must | 7031 |
| exact bits | exact identity | O8354 | [0,32) | O8355 | [0,32) | - | `true` | must | 8351 |
| exact bits | exact identity | O9674 | [0,32) | O9675 | [0,32) | - | `true` | must | 9671 |
| exact bits | exact identity | O10994 | [0,32) | O10995 | [0,32) | - | `true` | must | 10991 |
| subobject / delta +32 bytes | address calculation | O6596 | unspecified | O6593 | unspecified | 599 | `true` | must | 6590 |
| address expression / delta +32 bytes | address calculation | O2196 | unspecified | O2193 | unspecified | 199 | `true` | must | 2189 |
| address expression / delta +32 bytes | address calculation | O8796 | unspecified | O8793 | unspecified | 799 | `true` | must | 8789 |
| subobject / delta +32 bytes | address calculation | O4396 | unspecified | O4393 | unspecified | 399 | `true` | must | 4389 |
| subobject / delta +32 bytes | address calculation | O10996 | unspecified | O10993 | unspecified | 999 | `true` | must | 10989 |

## Independent machine oracle

### MUST

- Every function contributes its own exact +0x20/4-byte LOAD and object group.

### MAY

- The independent groups share one deduplicated observed-layout shape candidate.

### MUST NOT

- Matching byte layout proves SameType or SameObject.
- The shared candidate replaces the per-function object-group identities.

## Unresolved frontiers

No unresolved frontiers were returned.

## L6: one shared shape, independent object groups

The model contains **1000** separate function-local receiver groups and **1000** field observations. All groups reference one deduplicated observed-layout candidate; the candidate does not merge nominal types or object identities. The diagram samples the first, middle, and final groups.

```mermaid
flowchart LR
SHAPE["Observed shape #0<br/>field +0x20 / 4 bytes / read"]
G0["Object group #454<br/>l6_same_shape_reader_000000"] -->|candidate shape only| SHAPE
G1["Object group #972<br/>l6_same_shape_reader_000500"] -->|candidate shape only| SHAPE
G2["Object group #303<br/>l6_same_shape_reader_000999"] -->|candidate shape only| SHAPE
```
