# TwoThousandMutuallyRecursiveFunctionsAfterSeedRemoval

The only external caller is removed and the model is rebuilt. The sampled report shows the retained recursive ring; full-model assertions prove all 2,000 call edges remain and the grounded source has gone. A separate scalar COPY/ADD route provides a compact local traversal example.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-l5-recursive-support-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2000 / 10000 / 16000 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2000 / 0 |
| Relations / fields / type uses / frontiers | 14000 / 0 / 8000 / 0 |
| Source instructions / exact encodings / observed bytes | 2000 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l5_recursive_member_0060` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1407` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0014` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0975` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1862` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0346` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1566` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0852` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1677` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1718` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0082` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1086` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1211` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_1960` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0112` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `l5_recursive_member_0222` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 2000; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l5_recursive_member_0060` at `ram:0x720003c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1407` at `ram:0x720057f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0014` at `ram:0x720000e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0975` at `ram:0x72003cf0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1862` at `ram:0x72007460` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0346` at `ram:0x720015a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1566` at `ram:0x720061e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0852` at `ram:0x72003540` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1677` at `ram:0x720068d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1718` at `ram:0x72006b60` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0082` at `ram:0x72000520` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1086` at `ram:0x720043e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1211` at `ram:0x72004bb0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_1960` at `ram:0x72007a80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0112` at `ram:0x72000700` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l5_recursive_member_0222` at `ram:0x72000de0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 16 evenly sampled rows out of 2000; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V1), O8 (F0/V4) |
| 266 | O1734 (F133/V1), O1737 (F133/V4) |
| 533 | O3464 (F266/V2), O3467 (F266/V5) |
| 799 | O5193 (F399/V2), O5196 (F399/V5) |
| 1066 | O6934 (F533/V1), O6937 (F533/V4) |
| 1333 | O8664 (F666/V2), O8667 (F666/V5) |
| 1599 | O10393 (F799/V2), O10396 (F799/V5) |
| 1866 | O12134 (F933/V1), O12137 (F933/V4) |
| 2132 | O13863 (F1066/V1), O13866 (F1066/V4) |
| 2399 | O15593 (F1199/V2), O15596 (F1199/V5) |
| 2666 | O17334 (F1333/V1), O17337 (F1333/V4) |
| 2932 | O19063 (F1466/V1), O19066 (F1466/V4) |
| 3199 | O20793 (F1599/V2), O20796 (F1599/V5) |
| 3465 | O22522 (F1732/V2), O22525 (F1732/V5) |
| 3732 | O24263 (F1866/V1), O24266 (F1866/V4) |
| 3999 | O25993 (F1999/V2), O25996 (F1999/V5) |

_Showing 16 evenly sampled rows out of 4000; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O8 | `copy.same-width.bits.v1` |
| 266 | O1734, O1737 | `copy.same-width.bits.v1` |
| 533 | O3464, O3465, O3467 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 799 | O5193, O5194, O5196 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1066 | O6934, O6937 | `copy.same-width.bits.v1` |
| 1333 | O8664, O8665, O8667 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1599 | O10393, O10394, O10396 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1866 | O12134, O12137 | `copy.same-width.bits.v1` |
| 2132 | O13863, O13866 | `copy.same-width.bits.v1` |
| 2399 | O15593, O15594, O15596 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 2666 | O17334, O17337 | `copy.same-width.bits.v1` |
| 2932 | O19063, O19066 | `copy.same-width.bits.v1` |
| 3199 | O20793, O20794, O20796 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 3465 | O22522, O22523, O22525 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 3732 | O24263, O24266 | `copy.same-width.bits.v1` |
| 3999 | O25993, O25994, O25996 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

_Showing 16 evenly sampled rows out of 4000; model counts and test assertions cover the complete result._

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
| `O10393 (F799 / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O10389 (F799 / op3)` |
| `O13864 (F1066 / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O13860 (F1066 / op3)` |
| `O17336 (F1333 / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O17331 (F1333 / op3)` |
| `O20793 (F1599 / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O20789 (F1599 / op3)` |
| `O24265 (F1866 / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O24260 (F1866 / op3)` |
| `O3469 (F266 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O3461 (F266 / op4)` |
| `O10398 (F799 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10390 (F799 / op4)` |
| `O17327 (F1332 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17319 (F1332 / op4)` |
| `O24256 (F1865 / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O24248 (F1865 / op4)` |
| `O5196 (F399 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5188 (F399 / op2)` |
| `O12125 (F932 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O12117 (F932 / op2)` |
| `O19054 (F1465 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O19046 (F1465 / op2)` |
| `O25996 (F1999 / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O25988 (F1999 / op2)` |

_Showing 16 evenly sampled rows out of 8000; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | O23538 | - | - | No typed atoms | - | - | - | - |
| C133 | 0 | yes | F133 | O19755 | - | - | No typed atoms | - | - | - | - |
| C266 | 0 | yes | F266 | O20197 | - | - | No typed atoms | - | - | - | - |
| C399 | 0 | yes | F399 | O22901 | - | - | No typed atoms | - | - | - | - |
| C533 | 0 | yes | F533 | O13190 | - | - | No typed atoms | - | - | - | - |
| C666 | 0 | yes | F666 | O16622 | - | - | No typed atoms | - | - | - | - |
| C799 | 0 | yes | F799 | O12228 | - | - | No typed atoms | - | - | - | - |
| C932 | 0 | yes | F932 | O15114 | - | - | No typed atoms | - | - | - | - |
| C1066 | 0 | yes | F1066 | O4506 | - | - | No typed atoms | - | - | - | - |
| C1199 | 0 | yes | F1199 | O24279 | - | - | No typed atoms | - | - | - | - |
| C1332 | 0 | yes | F1332 | O25293 | - | - | No typed atoms | - | - | - | - |
| C1465 | 0 | yes | F1465 | O12163 | - | - | No typed atoms | - | - | - | - |
| C1599 | 0 | yes | F1599 | O17909 | - | - | No typed atoms | - | - | - | - |
| C1732 | 0 | yes | F1732 | O2829 | - | - | No typed atoms | - | - | - | - |
| C1865 | 0 | yes | F1865 | O4857 | - | - | No typed atoms | - | - | - | - |
| C1999 | 0 | yes | F1999 | O2036 | - | - | No typed atoms | - | - | - | - |

_Showing 16 evenly sampled rows out of 2000; model counts and test assertions cover the complete result._

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 14000; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O5["F0 / V1"]
  O8["F0 / V4"]
  O1724["F132 / V4"]
  O2036["F156 / V4"]
  O2424["F186 / V2"]
  O2425["F186 / V3"]
  O4506["F346 / V4"]
  O4855["F373 / V2"]
  O4858["F373 / V5"]
  O5377["F413 / V4"]
  O7274["F559 / V3"]
  O7277["F559 / V6"]
  O7795["F599 / V4"]
  O9704["F746 / V2"]
  O9705["F746 / V3"]
  O12135["F933 / V2"]
  O12138["F933 / V5"]
  O13866["F1066 / V4"]
  O14152["F1088 / V4"]
  O14542["F1118 / V4"]
  O14554["F1119 / V3"]
  O14557["F1119 / V6"]
  O16984["F1306 / V2"]
  O16985["F1306 / V3"]
  O19415["F1493 / V2"]
  O19418["F1493 / V5"]
  O19924["F1532 / V4"]
  O21834["F1679 / V3"]
  O21837["F1679 / V6"]
  O24264["F1866 / V2"]
  O24265["F1866 / V3"]
  O25995["F1999 / V4"]
  O8 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O5
  O2424 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O2420| O2425
  O4858 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O4850| O4855
  O7277 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7269| O7274
  O9704 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9700| O9705
  O12138 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O12130| O12135
  O14557 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O14549| O14554
  O16984 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O16980| O16985
  O19418 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O19410| O19415
  O21837 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O21829| O21834
  O24264 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24260| O24265
  O1724 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c132 / boundary O1719| O14152
  O7795 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c599 / boundary O7790| O14542
  O13866 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1066 / boundary O13861| O4506
  O19924 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1532 / boundary O19919| O5377
  O25995 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1999 / boundary O25990| O2036
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | exact identity | O8 | [0,64) | O5 | [0,64) | - | `true` | must | 0 |
| semantic quantity | computed | O2424 | unspecified | O2425 | unspecified | - | `true` | hypothesis | 2420 |
| exact bits | exact identity | O4858 | [0,32) | O4855 | [0,32) | - | `true` | must | 4850 |
| computed dependency | computed | O7277 | unspecified | O7274 | unspecified | - | `true` | may | 7269 |
| semantic quantity | computed | O9704 | unspecified | O9705 | unspecified | - | `true` | hypothesis | 9700 |
| exact bits | exact identity | O12138 | [0,32) | O12135 | [0,32) | - | `true` | must | 12130 |
| computed dependency | computed | O14557 | unspecified | O14554 | unspecified | - | `true` | may | 14549 |
| computed dependency | computed | O16984 | unspecified | O16985 | unspecified | - | `true` | may | 16980 |
| exact bits | exact identity | O19418 | [0,32) | O19415 | [0,32) | - | `true` | must | 19410 |
| computed dependency | computed | O21837 | unspecified | O21834 | unspecified | - | `true` | may | 21829 |
| computed dependency | computed | O24264 | unspecified | O24265 | unspecified | - | `true` | may | 24260 |
| exact bits | call argument transfer | O1724 | [0,64) | O14152 | [0,64) | 132 | `true` | may | 1719 |
| exact bits | call argument transfer | O7795 | [0,64) | O14542 | [0,64) | 599 | `true` | may | 7790 |
| call argument | call argument transfer | O13866 | [0,64) | O4506 | [0,64) | 1066 | `true` | may | 13861 |
| exact bits | call argument transfer | O19924 | [0,64) | O5377 | [0,64) | 1532 | `true` | may | 19919 |
| exact bits | call argument transfer | O25995 | [0,64) | O2036 | [0,64) | 1999 | `true` | may | 25990 |

## Independent machine oracle

### MUST

- The removed seed is absent from the rebuilt function inventory and call-input relations.
- All 2,000 internal receiver edges remain in the recursive SCC.
- The old immutable generation still retains its original seed relation.

### MAY

- The recursive cycle remains possible transport and is not promoted to MUST same-object evidence.

### MUST NOT

- Three function bodies are rendered as a sample; assertions cover all 2,000 functions and edges.

## Unresolved frontiers

No unresolved frontiers were returned.
