# HundredThousandIndependentSameShapedObjectGroupsShareOneCandidate

100000 independent Low-P-code functions read the same +0x20 four-byte field from distinct RCX entries. One observed-layout candidate summarizes their compatible shape while object groups and type identities remain independent.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `same-shape-independent-one-hundred-thousand-v1` |
| Model identity | `psm-model-sha256-v24-54689566a540cf56c5f73054bab91086722ab472cfb09579b43fd963c4ea5e79` |
| Rule set | `program-semantic-model.rules.v44` |
| Global DFG target epoch | 391 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 100000 / 400000 / 700000 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 100000 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 900000 / 100000 / 600000 / 0 |
| Source instructions / exact encodings / observed bytes | 100000 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l6_same_shape_reader_094898` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_087102` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_044151` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_047157` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_050269` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_092542` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_051715` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_078530` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_048666` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_009445` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_013259` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_099616` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_088593` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_059379` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_089541` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l6_same_shape_reader_098974` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 100000; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l6_same_shape_reader_094898` at `ram:0x5a2e5640` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_087102` at `ram:0x5a2a87c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_044151` at `ram:0x5a158ee0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_047157` at `ram:0x5a1706a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_050269` at `ram:0x5a188ba0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_092542` at `ram:0x5a2d2fc0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_051715` at `ram:0x5a194060` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_078530` at `ram:0x5a265840` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_048666` at `ram:0x5a17c340` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_009445` at `ram:0x5a049ca0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_013259` at `ram:0x5a067960` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_099616` at `ram:0x5a30a400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_088593` at `ram:0x5a2b4220` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_059379` at `ram:0x5a1cfe60` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_089541` at `ram:0x5a2bb8a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l6_same_shape_reader_098974` at `ram:0x5a3053c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 16 evenly sampled rows out of 100000; model counts and test assertions cover the complete result._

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

## Function l6_same_shape_reader_050000

Entry: `ram:0x5a186a00`; graph revision: 50001; operations: 4; values: 7.

### Independent source-model oracle

```c
struct SameShape050000 { unsigned char reserved[0x20]; unsigned int observed; };
unsigned int l6_same_shape_reader_050000(SameShape050000 *p) { unsigned int ignored = p->observed; (void)ignored; return 0; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x5a186a00 | 0 | INT_ADD | unique:0x5a186b00:8 | register:0x8:8, const:0x20:8 |
| ram:0x5a186a00 | 1 | LOAD | unique:0x5a186b08:4 | const:0x1:8, unique:0x5a186b00:8 |
| ram:0x5a186a00 | 2 | COPY | register:0x0:4 | unique:0x5a186b08:4 |
| ram:0x5a186a00 | 3 | RETURN | - | const:0x0:8 |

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

## Function l6_same_shape_reader_099999

Entry: `ram:0x5a30d3e0`; graph revision: 100000; operations: 4; values: 7.

### Independent source-model oracle

```c
struct SameShape099999 { unsigned char reserved[0x20]; unsigned int observed; };
unsigned int l6_same_shape_reader_099999(SameShape099999 *p) { unsigned int ignored = p->observed; (void)ignored; return 0; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x5a30d3e0 | 0 | INT_ADD | unique:0x5a30d4e0:8 | register:0x8:8, const:0x20:8 |
| ram:0x5a30d3e0 | 1 | LOAD | unique:0x5a30d4e8:4 | const:0x1:8, unique:0x5a30d4e0:8 |
| ram:0x5a30d3e0 | 2 | COPY | register:0x0:4 | unique:0x5a30d4e8:4 |
| ram:0x5a30d3e0 | 3 | RETURN | - | const:0x0:8 |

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
| 6666 | O73331 (F6666/V2), O73332 (F6666/V3) |
| 13333 | O146668 (F13333/V2), O146669 (F13333/V3) |
| 19999 | O219994 (F19999/V2), O219995 (F19999/V3) |
| 26666 | O293331 (F26666/V2), O293332 (F26666/V3) |
| 33333 | O366668 (F33333/V2), O366669 (F33333/V3) |
| 39999 | O439994 (F39999/V2), O439995 (F39999/V3) |
| 46666 | O513331 (F46666/V2), O513332 (F46666/V3) |
| 53332 | O586657 (F53332/V2), O586658 (F53332/V3) |
| 59999 | O659994 (F59999/V2), O659995 (F59999/V3) |
| 66666 | O733331 (F66666/V2), O733332 (F66666/V3) |
| 73332 | O806657 (F73332/V2), O806658 (F73332/V3) |
| 79999 | O879994 (F79999/V2), O879995 (F79999/V3) |
| 86665 | O953320 (F86665/V2), O953321 (F86665/V3) |
| 93332 | O1026657 (F93332/V2), O1026658 (F93332/V3) |
| 99999 | O1099994 (F99999/V2), O1099995 (F99999/V3) |

_Showing 16 evenly sampled rows out of 100000; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 6666 | O73331, O73332 | `copy.same-width.bits.v1` |
| 13333 | O146668, O146669 | `copy.same-width.bits.v1` |
| 19999 | O219994, O219995 | `copy.same-width.bits.v1` |
| 26666 | O293331, O293332 | `copy.same-width.bits.v1` |
| 33333 | O366668, O366669 | `copy.same-width.bits.v1` |
| 39999 | O439994, O439995 | `copy.same-width.bits.v1` |
| 46666 | O513331, O513332 | `copy.same-width.bits.v1` |
| 53332 | O586657, O586658 | `copy.same-width.bits.v1` |
| 59999 | O659994, O659995 | `copy.same-width.bits.v1` |
| 66666 | O733331, O733332 | `copy.same-width.bits.v1` |
| 73332 | O806657, O806658 | `copy.same-width.bits.v1` |
| 79999 | O879994, O879995 | `copy.same-width.bits.v1` |
| 86665 | O953320, O953321 | `copy.same-width.bits.v1` |
| 93332 | O1026657, O1026658 | `copy.same-width.bits.v1` |
| 99999 | O1099994, O1099995 | `copy.same-width.bits.v1` |

_Showing 16 evenly sampled rows out of 100000; model counts and test assertions cover the complete result._

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G6666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G13333 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G19999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G26666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G33333 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G39999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G46666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G53332 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G59999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G66666 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G73332 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G79999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G86665 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G93332 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G99999 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

_Showing 16 evenly sampled rows out of 100000; model counts and test assertions cover the complete result._

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | 100000 groups; sampled 16: G0, G6666, G13333, G19999, G26666, G33333, G39999, G46666, G53332, G59999, G66666, G73332, G79999, G86665, G93332, G99999, ... | 1 | yes | +0x20/4B / R | 100000 supporting field rows; sampled 16: F0, F6666, F13333, F19999, F26666, F33333, F39999, F46666, F53332, F59999, F66666, F73332, F79999, F86665, F93332, F99999, ... |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G13333 | unknown origin | - | - | unknown |
| G26666 | unknown origin | - | - | unknown |
| G39999 | unknown origin | - | - | unknown |
| G53333 | unknown origin | - | - | unknown |
| G66666 | unknown origin | - | - | unknown |
| G79999 | unknown origin | - | - | unknown |
| G93332 | unknown origin | - | - | unknown |
| G106666 | unknown origin | - | - | unknown |
| G119999 | unknown origin | - | - | unknown |
| G133332 | unknown origin | - | - | unknown |
| G146665 | unknown origin | - | - | unknown |
| G159999 | unknown origin | - | - | unknown |
| G173332 | unknown origin | - | - | unknown |
| G186665 | unknown origin | - | - | unknown |
| G199999 | unknown origin | - | - | unknown |

_Showing 16 evenly sampled rows out of 200000; model counts and test assertions cover the complete result._

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O7 (F0 / V4)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (F0 / op2)` |
| `O109993 (F9999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C9999 / `true` | `O109990 (F9999 / op2)` |
| `O219993 (F19999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C19999 / `true` | `O219990 (F19999 / op2)` |
| `O329993 (F29999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C29999 / `true` | `O329990 (F29999 / op2)` |
| `O439993 (F39999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C39999 / `true` | `O439990 (F39999 / op2)` |
| `O549993 (F49999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C49999 / `true` | `O549990 (F49999 / op2)` |
| `O659993 (F59999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C59999 / `true` | `O659990 (F59999 / op2)` |
| `O769993 (F69999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C69999 / `true` | `O769990 (F69999 / op2)` |
| `O879993 (F79999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C79999 / `true` | `O879990 (F79999 / op2)` |
| `O989993 (F89999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C89999 / `true` | `O989990 (F89999 / op2)` |
| `O1099993 (F99999 / V1)` | data pointer | 64 bits | upper requirement | none | must | C99999 / `true` | `O1099990 (F99999 / op2)` |
| `O439993 (F39999 / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C39999 / `true` | `O439990 (F39999 / op2)` |
| `O879993 (F79999 / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C79999 / `true` | `O879990 (F79999 / op2)` |
| `O219996 (F19999 / V4)` | data pointer | 64 bits | upper requirement | read pointee | must | C19999 / `true` | `O219990 (F19999 / op2)` |
| `O659996 (F59999 / V4)` | data pointer | 64 bits | upper requirement | read pointee | must | C59999 / `true` | `O659990 (F59999 / op2)` |
| `O1099996 (F99999 / V4)` | data pointer | 64 bits | upper requirement | read pointee | must | C99999 / `true` | `O1099990 (F99999 / op2)` |

_Showing 16 evenly sampled rows out of 600000; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

_Showing 16 evenly sampled rows out of 200000; model counts and test assertions cover the complete result._

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 900000; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O7["F0 / V4"]
  O43994["F3999 / V2"]
  O43995["F3999 / V3"]
  O175994["F15999 / V2"]
  O175995["F15999 / V3"]
  O219993["F19999 / V1"]
  O219996["F19999 / V4"]
  O307994["F27999 / V2"]
  O307995["F27999 / V3"]
  O439993["F39999 / V1"]
  O439994["F39999 / V2"]
  O439995["F39999 / V3"]
  O439996["F39999 / V4"]
  O571994["F51999 / V2"]
  O571995["F51999 / V3"]
  O659993["F59999 / V1"]
  O659996["F59999 / V4"]
  O703994["F63999 / V2"]
  O703995["F63999 / V3"]
  O835994["F75999 / V2"]
  O835995["F75999 / V3"]
  O879993["F79999 / V1"]
  O879996["F79999 / V4"]
  O967994["F87999 / V2"]
  O967995["F87999 / V3"]
  O1099993["F99999 / V1"]
  O1099994["F99999 / V2"]
  O1099995["F99999 / V3"]
  O1099996["F99999 / V4"]
  O7 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O659996 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c59999 / boundary O659990| O659993
  O43994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O43991| O43995
  O175994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O175991| O175995
  O307994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O307991| O307995
  O439994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O439991| O439995
  O571994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O571991| O571995
  O703994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O703991| O703995
  O835994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O835991| O835995
  O967994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O967991| O967995
  O1099994 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O1099991| O1099995
  O659996 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c59999 / boundary O659990| O659993
  O219996 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c19999 / boundary O219989| O219993
  O879996 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c79999 / boundary O879989| O879993
  O439996 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c39999 / boundary O439989| O439993
  O1099996 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c99999 / boundary O1099989| O1099993
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O659996 | unspecified | O659993 | unspecified | 59999 | `true` | must | 659990 |
| exact bits | exact identity | O43994 | [0,32) | O43995 | [0,32) | - | `true` | must | 43991 |
| exact bits | exact identity | O175994 | [0,32) | O175995 | [0,32) | - | `true` | must | 175991 |
| exact bits | exact identity | O307994 | [0,32) | O307995 | [0,32) | - | `true` | must | 307991 |
| exact bits | exact identity | O439994 | [0,32) | O439995 | [0,32) | - | `true` | must | 439991 |
| exact bits | exact identity | O571994 | [0,32) | O571995 | [0,32) | - | `true` | must | 571991 |
| exact bits | exact identity | O703994 | [0,32) | O703995 | [0,32) | - | `true` | must | 703991 |
| exact bits | exact identity | O835994 | [0,32) | O835995 | [0,32) | - | `true` | must | 835991 |
| exact bits | exact identity | O967994 | [0,32) | O967995 | [0,32) | - | `true` | must | 967991 |
| exact bits | exact identity | O1099994 | [0,32) | O1099995 | [0,32) | - | `true` | must | 1099991 |
| subobject / delta +32 bytes | address calculation | O659996 | unspecified | O659993 | unspecified | 59999 | `true` | must | 659990 |
| address expression / delta +32 bytes | address calculation | O219996 | unspecified | O219993 | unspecified | 19999 | `true` | must | 219989 |
| address expression / delta +32 bytes | address calculation | O879996 | unspecified | O879993 | unspecified | 79999 | `true` | must | 879989 |
| subobject / delta +32 bytes | address calculation | O439996 | unspecified | O439993 | unspecified | 39999 | `true` | must | 439989 |
| subobject / delta +32 bytes | address calculation | O1099996 | unspecified | O1099993 | unspecified | 99999 | `true` | must | 1099989 |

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

The model contains **100000** separate function-local receiver groups and **100000** field observations. All groups reference one deduplicated observed-layout candidate; the candidate does not merge nominal types or object identities. The diagram samples the first, middle, and final groups.

```mermaid
flowchart LR
SHAPE["Observed shape #0<br/>field +0x20 / 4 bytes / read"]
G0["Object group #45142<br/>l6_same_shape_reader_000000"] -->|candidate shape only| SHAPE
G1["Object group #33744<br/>l6_same_shape_reader_050000"] -->|candidate shape only| SHAPE
G2["Object group #65548<br/>l6_same_shape_reader_099999"] -->|candidate shape only| SHAPE
```
