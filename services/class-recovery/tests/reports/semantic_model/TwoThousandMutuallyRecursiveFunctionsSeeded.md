# TwoThousandMutuallyRecursiveFunctionsSeeded

One outside caller grounds a receiver at the head of a 2,000-function recursive call ring. Every member forwards that receiver to its successor; the final member calls back to member 0. A separate scalar COPY/ADD route provides a compact local traversal example. The report samples four functions while assertions inspect the complete model.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-l5-recursive-support-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2001 / 10003 / 16004 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2001 / 0 |
| Relations / fields / type uses / frontiers | 14003 / 0 / 8001 / 0 |
| Source instructions / exact encodings / observed bytes | 2001 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l5_recursive_member_0060` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1407` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0014` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0011` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1862` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0346` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0467` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0852` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0875` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1718` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0082` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1086` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1211` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1960` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0112` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0222` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 2001; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l5_recursive_member_0060` at `ram:0x720003c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1407` at `ram:0x720057f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0014` at `ram:0x720000e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0011` at `ram:0x720000b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1862` at `ram:0x72007460` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0346` at `ram:0x720015a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0467` at `ram:0x72001d30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0852` at `ram:0x72003540` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0875` at `ram:0x720036b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1718` at `ram:0x72006b60` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0082` at `ram:0x72000520` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1086` at `ram:0x720043e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1211` at `ram:0x72004bb0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1960` at `ram:0x72007a80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0112` at `ram:0x72000700` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0222` at `ram:0x72000de0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 16 evenly sampled rows out of 2001; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function recursive_external_support

Entry: `ram:0x71000000`; graph revision: 1; operations: 3; values: 4.

### Independent source-model oracle

```c
void l5_grounded_seed(Token *p) { l5_recursive_member_0000(p); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x71000000 | 0 | COPY | register:0x8:8 | const:0xa12000:8 |
| ram:0x71000000 | 1 | CALL | - | const:0x72000000:8 |
| ram:0x71000000 | 2 | RETURN | - | const:0x0:8 |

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

## Function l5_recursive_member_0000

Entry: `ram:0x72000000`; graph revision: 2; operations: 5; values: 8.

### Independent source-model oracle

```c
unsigned int l5_recursive_member_0000(Token *p) {
    const unsigned int scratch = 7;
    (void)(scratch + 1U);
    l5_recursive_member_0001(p);
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x72000000 | 0 | COPY | unique:0x720000f0:8 | register:0x8:8 |
| ram:0x72000000 | 1 | COPY | unique:0x72000100:4 | const:0x7:4 |
| ram:0x72000000 | 2 | INT_ADD | unique:0x72000108:4 | unique:0x72000100:4, const:0x1:4 |
| ram:0x72000000 | 3 | CALL | - | const:0x72000010:8 |
| ram:0x72000000 | 4 | RETURN | - | const:0x0:8 |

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

## Function l5_recursive_member_1000

Entry: `ram:0x72003e80`; graph revision: 1002; operations: 5; values: 8.

### Independent source-model oracle

```c
unsigned int l5_recursive_member_1000(Token *p) {
    const unsigned int scratch = 7;
    (void)(scratch + 1U);
    l5_recursive_member_1001(p);
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x72003e80 | 0 | COPY | unique:0x72003f70:8 | register:0x8:8 |
| ram:0x72003e80 | 1 | COPY | unique:0x72003f80:4 | const:0x7:4 |
| ram:0x72003e80 | 2 | INT_ADD | unique:0x72003f88:4 | unique:0x72003f80:4, const:0x1:4 |
| ram:0x72003e80 | 3 | CALL | - | const:0x72003e90:8 |
| ram:0x72003e80 | 4 | RETURN | - | const:0x0:8 |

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

## Function l5_recursive_member_1999

Entry: `ram:0x72007cf0`; graph revision: 2001; operations: 5; values: 8.

### Independent source-model oracle

```c
unsigned int l5_recursive_member_1999(Token *p) {
    const unsigned int scratch = 7;
    (void)(scratch + 1U);
    l5_recursive_member_0000(p);
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x72007cf0 | 0 | COPY | unique:0x72007de0:8 | register:0x8:8 |
| ram:0x72007cf0 | 1 | COPY | unique:0x72007df0:4 | const:0x7:4 |
| ram:0x72007cf0 | 2 | INT_ADD | unique:0x72007df8:4 | unique:0x72007df0:4, const:0x1:4 |
| ram:0x72007cf0 | 3 | CALL | - | const:0x72000000:8 |
| ram:0x72007cf0 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  ENTRY_F3 -->|entry e1| B_F3_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V1), O8 (F0/V4) |
| 266 | O1734 (F133/V1), O1737 (F133/V4) |
| 533 | O3464 (F266/V2), O3467 (F266/V5) |
| 800 | O5205 (F400/V1), O5208 (F400/V4) |
| 1066 | O6934 (F533/V1), O6937 (F533/V4) |
| 1333 | O8664 (F666/V2), O8667 (F666/V5) |
| 1600 | O10405 (F800/V1), O10408 (F800/V4) |
| 1866 | O12129 (F933/V2), O12132 (F933/V5) |
| 2133 | O13870 (F1067/V1), O13873 (F1067/V4) |
| 2400 | O15600 (F1200/V2), O15603 (F1200/V5) |
| 2666 | O17329 (F1333/V2), O17332 (F1333/V5) |
| 2933 | O19070 (F1467/V1), O19073 (F1467/V4) |
| 3200 | O20800 (F1600/V2), O20803 (F1600/V5) |
| 3466 | O22529 (F1733/V2), O22532 (F1733/V5) |
| 3733 | O24270 (F1867/V1), O24273 (F1867/V4) |
| 4000 | O26000 (F2000/V2), O26003 (F2000/V5) |

_Showing 16 evenly sampled rows out of 4001; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O8 | `copy.same-width.bits.v1` |
| 266 | O1734, O1737 | `copy.same-width.bits.v1` |
| 533 | O3464, O3465, O3467 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 800 | O5205, O5208 | `copy.same-width.bits.v1` |
| 1066 | O6934, O6937 | `copy.same-width.bits.v1` |
| 1333 | O8664, O8665, O8667 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1600 | O10405, O10408 | `copy.same-width.bits.v1` |
| 1866 | O12129, O12130, O12132 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 2133 | O13870, O13873 | `copy.same-width.bits.v1` |
| 2400 | O15600, O15601, O15603 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 2666 | O17329, O17330, O17332 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 2933 | O19070, O19073 | `copy.same-width.bits.v1` |
| 3200 | O20800, O20801, O20803 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 3466 | O22529, O22530, O22532 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 3733 | O24270, O24273 | `copy.same-width.bits.v1` |
| 4000 | O26000, O26001, O26003 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

_Showing 16 evenly sampled rows out of 4001; model counts and test assertions cover the complete result._

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| - | No observed-layout signatures | 0 | - | - | - |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| - | No candidate object views | - | - | - |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (F0 / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O2 (F0 / op3)` |
| `O3464 (F266 / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3460 (F266 / op3)` |
| `O6936 (F533 / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O6931 (F533 / op3)` |
| `O10407 (F800 / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O10402 (F800 / op3)` |
| `O13871 (F1067 / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O13867 (F1067 / op3)` |
| `O17343 (F1334 / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O17338 (F1334 / op3)` |
| `O20814 (F1601 / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O20809 (F1601 / op3)` |
| `O24271 (F1867 / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O24267 (F1867 / op3)` |
| `O3469 (F266 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O3461 (F266 / op4)` |
| `O10411 (F800 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10403 (F800 / op4)` |
| `O17334 (F1333 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17326 (F1333 / op4)` |
| `O24263 (F1866 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O24255 (F1866 / op4)` |
| `O5196 (F399 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5188 (F399 / op2)` |
| `O12132 (F933 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O12124 (F933 / op2)` |
| `O19061 (F1466 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O19053 (F1466 / op2)` |
| `O26003 (F2000 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O25995 (F2000 / op2)` |

_Showing 16 evenly sampled rows out of 8001; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | O23545 | - | - | No typed atoms | - | - | - | - |
| C133 | 0 | yes | F133 | O19762 | - | - | No typed atoms | - | - | - | - |
| C266 | 0 | yes | F266 | O20204 | - | - | No typed atoms | - | - | - | - |
| C400 | 0 | yes | F400 | O24481 | - | - | No typed atoms | - | - | - | - |
| C533 | 0 | yes | F533 | O13197 | - | - | No typed atoms | - | - | - | - |
| C666 | 0 | yes | F666 | O16629 | - | - | No typed atoms | - | - | - | - |
| C800 | 0 | yes | F800 | O17344 | - | - | No typed atoms | - | - | - | - |
| C933 | 0 | yes | F933 | O15121 | - | - | No typed atoms | - | - | - | - |
| C1066 | 0 | yes | F1066 | O25729 | - | - | No typed atoms | - | - | - | - |
| C1200 | 0 | yes | F1200 | O24286 | - | - | No typed atoms | - | - | - | - |
| C1333 | 0 | yes | F1333 | O25300 | - | - | No typed atoms | - | - | - | - |
| C1466 | 0 | yes | F1466 | O12170 | - | - | No typed atoms | - | - | - | - |
| C1600 | 0 | yes | F1600 | O17916 | - | - | No typed atoms | - | - | - | - |
| C1733 | 0 | yes | F1733 | O2829 | - | - | No typed atoms | - | - | - | - |
| C1866 | 0 | yes | F1866 | O4857 | - | - | No typed atoms | - | - | - | - |
| C2000 | 0 | yes | F2000 | O2036 | - | - | No typed atoms | - | - | - | - |

_Showing 16 evenly sampled rows out of 2001; model counts and test assertions cover the complete result._

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 14003; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O5["F0 / V1"]
  O8["F0 / V4"]
  O1737["F133 / V4"]
  O2036["F156 / V4"]
  O2424["F186 / V2"]
  O2425["F186 / V3"]
  O4506["F346 / V4"]
  O4855["F373 / V2"]
  O4858["F373 / V5"]
  O5377["F413 / V4"]
  O7285["F560 / V1"]
  O7288["F560 / V4"]
  O7808["F600 / V4"]
  O9704["F746 / V2"]
  O9705["F746 / V3"]
  O12142["F934 / V2"]
  O12145["F934 / V5"]
  O13873["F1067 / V4"]
  O14561["F1120 / V3"]
  O14564["F1120 / V6"]
  O16991["F1307 / V2"]
  O16992["F1307 / V3"]
  O19422["F1494 / V2"]
  O19425["F1494 / V5"]
  O19762["F1520 / V4"]
  O19931["F1533 / V4"]
  O21852["F1681 / V1"]
  O21855["F1681 / V4"]
  O24271["F1867 / V2"]
  O24272["F1867 / V3"]
  O25898["F1992 / V4"]
  O26002["F2000 / V4"]
  O8 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O5
  O2424 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O2420| O2425
  O4858 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O4850| O4855
  O7288 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7280| O7285
  O9704 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9700| O9705
  O12145 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O12137| O12142
  O14564 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O14556| O14561
  O16991 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O16987| O16992
  O19425 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O19417| O19422
  O21855 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O21847| O21852
  O24271 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O24267| O24272
  O1737 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c133 / boundary O1732| O19762
  O7808 -.->|call argument / call argument transfer / 0..64 to 0..64 / c600 / boundary O7803| O25898
  O13873 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1067 / boundary O13868| O4506
  O19931 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1533 / boundary O19926| O5377
  O26002 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2000 / boundary O25997| O2036
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | exact identity | O8 | [0,64) | O5 | [0,64) | - | `true` | must | 0 |
| semantic quantity | computed | O2424 | unspecified | O2425 | unspecified | - | `true` | hypothesis | 2420 |
| exact bits | exact identity | O4858 | [0,32) | O4855 | [0,32) | - | `true` | must | 4850 |
| exact bits | exact identity | O7288 | [0,64) | O7285 | [0,64) | - | `true` | must | 7280 |
| semantic quantity | computed | O9704 | unspecified | O9705 | unspecified | - | `true` | hypothesis | 9700 |
| exact bits | exact identity | O12145 | [0,32) | O12142 | [0,32) | - | `true` | must | 12137 |
| computed dependency | computed | O14564 | unspecified | O14561 | unspecified | - | `true` | may | 14556 |
| semantic quantity | computed | O16991 | unspecified | O16992 | unspecified | - | `true` | hypothesis | 16987 |
| exact bits | exact identity | O19425 | [0,32) | O19422 | [0,32) | - | `true` | must | 19417 |
| exact bits | exact identity | O21855 | [0,64) | O21852 | [0,64) | - | `true` | must | 21847 |
| semantic quantity | computed | O24271 | unspecified | O24272 | unspecified | - | `true` | hypothesis | 24267 |
| exact bits | call argument transfer | O1737 | [0,64) | O19762 | [0,64) | 133 | `true` | may | 1732 |
| call argument | call argument transfer | O7808 | [0,64) | O25898 | [0,64) | 600 | `true` | may | 7803 |
| call argument | call argument transfer | O13873 | [0,64) | O4506 | [0,64) | 1067 | `true` | may | 13868 |
| exact bits | call argument transfer | O19931 | [0,64) | O5377 | [0,64) | 1533 | `true` | may | 19926 |
| exact bits | call argument transfer | O26002 | [0,64) | O2036 | [0,64) | 2000 | `true` | may | 25997 |

## Independent machine oracle

### MUST

- The external COPY value enters recursive member 0 through its exact RCX call-argument relation.
- All 2,000 recursive receiver relations form the expected closed ring.

### MAY

- The cycle may transport possible receiver evidence, but its circular edges do not prove MUST object identity.

### MUST NOT

- Only four function bodies are rendered; complete function and relation counts are checked from the full model.

## Unresolved frontiers

No unresolved frontiers were returned.
