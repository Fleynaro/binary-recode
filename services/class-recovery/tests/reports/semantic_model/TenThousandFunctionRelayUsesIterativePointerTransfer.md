# TenThousandFunctionRelayUsesIterativePointerTransfer

A 10,000-function direct-call chain carries one Win64 RCX object pointer to a leaf field read. The model must preserve every adjacent ABI binding, propagate the pointer interpretation to the root without host recursion, and retain the leaf's +0x10 four-byte field.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-ten-thousand-function-relay-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 10000 / 30001 / 40003 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 9999 / 0 |
| Relations / fields / type uses / frontiers | 40005 / 10000 / 30003 / 0 |
| Source instructions / exact encodings / observed bytes | 29998 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 128; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `relay_3104` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6662` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4418` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3749` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6462` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6134` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9865` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2706` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8151` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5889` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7347` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8925` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5146` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9547` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3661` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6808` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4600` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5377` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8195` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2567` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2654` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4333` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9860` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3689` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3262` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2222` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9790` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4584` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_736` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8587` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_752` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5580` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3299` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7121` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3796` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9862` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7172` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6935` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1494` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6926` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2745` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6335` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8462` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8652` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5940` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5058` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5537` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1482` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3908` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4562` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3358` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_89` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3382` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9847` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5098` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6968` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1819` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7448` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3429` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1985` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5401` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9192` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_70` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1254` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7713` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9178` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8933` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3325` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3482` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4666` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5981` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8243` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9274` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5021` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1459` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4990` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2959` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4899` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9886` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5361` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7922` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3139` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3861` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_242` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6007` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1894` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_421` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_131` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_1867` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5523` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4668` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9440` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3959` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4124` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8107` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6132` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7369` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9352` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_407` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5933` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6238` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7844` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3309` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5305` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6084` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2455` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_4485` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6035` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7360` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6315` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8106` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9752` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5250` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3721` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2147` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_9213` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_3565` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_974` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2821` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7400` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7857` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_2380` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_367` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5792` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_8676` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_7376` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_5107` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `relay_6990` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

_Showing 128 evenly sampled rows out of 10000; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `relay_3104` at `ram:0xa0c200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6662` at `ram:0xa1a060` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4418` at `ram:0xa11420` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3749` at `ram:0xa0ea50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6462` at `ram:0xa193e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6134` at `ram:0xa17f60` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9865` at `ram:0xa26890` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2706` at `ram:0xa0a920` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8151` at `ram:0xa1fd70` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5889` at `ram:0xa17010` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7347` at `ram:0xa1cb30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8925` at `ram:0xa22dd0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5146` at `ram:0xa141a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9547` at `ram:0xa254b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3661` at `ram:0xa0e4d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6808` at `ram:0xa1a980` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4600` at `ram:0xa11f80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5377` at `ram:0xa15010` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8195` at `ram:0xa20030` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2567` at `ram:0xa0a070` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2654` at `ram:0xa0a5e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4333` at `ram:0xa10ed0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9860` at `ram:0xa26840` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3689` at `ram:0xa0e690` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3262` at `ram:0xa0cbe0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2222` at `ram:0xa08ae0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9790` at `ram:0xa263e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4584` at `ram:0xa11e80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_736` at `ram:0xa02e00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8587` at `ram:0xa218b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_752` at `ram:0xa02f00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5580` at `ram:0xa15cc0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3299` at `ram:0xa0ce30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7121` at `ram:0xa1bd10` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3796` at `ram:0xa0ed40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9862` at `ram:0xa26860` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7172` at `ram:0xa1c040` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6935` at `ram:0xa1b170` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1494` at `ram:0xa05d60` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6926` at `ram:0xa1b0e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2745` at `ram:0xa0ab90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6335` at `ram:0xa18bf0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8462` at `ram:0xa210e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8652` at `ram:0xa21cc0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5940` at `ram:0xa17340` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5058` at `ram:0xa13c20` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5537` at `ram:0xa15a10` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1482` at `ram:0xa05ca0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3908` at `ram:0xa0f440` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4562` at `ram:0xa11d20` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3358` at `ram:0xa0d1e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_89` at `ram:0xa00590` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3382` at `ram:0xa0d360` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9847` at `ram:0xa26770` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5098` at `ram:0xa13ea0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6968` at `ram:0xa1b380` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1819` at `ram:0xa071b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7448` at `ram:0xa1d180` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3429` at `ram:0xa0d650` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1985` at `ram:0xa07c10` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5401` at `ram:0xa15190` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9192` at `ram:0xa23e80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_70` at `ram:0xa00460` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1254` at `ram:0xa04e60` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7713` at `ram:0xa1e210` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9178` at `ram:0xa23da0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8933` at `ram:0xa22e50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3325` at `ram:0xa0cfd0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3482` at `ram:0xa0d9a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4666` at `ram:0xa123a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5981` at `ram:0xa175d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8243` at `ram:0xa20330` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9274` at `ram:0xa243a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5021` at `ram:0xa139d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1459` at `ram:0xa05b30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4990` at `ram:0xa137e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2959` at `ram:0xa0b8f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4899` at `ram:0xa13230` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9886` at `ram:0xa269e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5361` at `ram:0xa14f10` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7922` at `ram:0xa1ef20` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3139` at `ram:0xa0c430` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3861` at `ram:0xa0f150` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_242` at `ram:0xa00f20` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6007` at `ram:0xa17770` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1894` at `ram:0xa07660` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_421` at `ram:0xa01a50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_131` at `ram:0xa00830` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_1867` at `ram:0xa074b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5523` at `ram:0xa15930` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4668` at `ram:0xa123c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9440` at `ram:0xa24e00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3959` at `ram:0xa0f770` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4124` at `ram:0xa101c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8107` at `ram:0xa1fab0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6132` at `ram:0xa17f40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7369` at `ram:0xa1cc90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9352` at `ram:0xa24880` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_407` at `ram:0xa01970` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5933` at `ram:0xa172d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6238` at `ram:0xa185e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7844` at `ram:0xa1ea40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3309` at `ram:0xa0ced0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5305` at `ram:0xa14b90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6084` at `ram:0xa17c40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2455` at `ram:0xa09970` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_4485` at `ram:0xa11850` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6035` at `ram:0xa17930` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7360` at `ram:0xa1cc00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6315` at `ram:0xa18ab0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8106` at `ram:0xa1faa0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9752` at `ram:0xa26180` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5250` at `ram:0xa14820` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3721` at `ram:0xa0e890` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2147` at `ram:0xa08630` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_9213` at `ram:0xa23fd0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_3565` at `ram:0xa0ded0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_974` at `ram:0xa03ce0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2821` at `ram:0xa0b050` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7400` at `ram:0xa1ce80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7857` at `ram:0xa1eb10` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_2380` at `ram:0xa094c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_367` at `ram:0xa016f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5792` at `ram:0xa16a00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_8676` at `ram:0xa21e40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_7376` at `ram:0xa1cd00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_5107` at `ram:0xa13f30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `relay_6990` at `ram:0xa1b4e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 128 evenly sampled rows out of 10000; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function relay_0

Entry: `ram:0xa00000`; graph revision: 1; operations: 3; values: 4.

### Independent source-model oracle

```c
// First function: the incoming RCX pointer is forwarded by the direct call.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa00000 | 0 | COPY | unique:0xa00100:8 | register:0x8:8 |
| ram:0xa00001 | 0 | CALL | - | const:0xa00010:8 |
| ram:0xa00002 | 0 | RETURN | - | const:0x0:8 |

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

## Function relay_5000

Entry: `ram:0xa13880`; graph revision: 5001; operations: 3; values: 4.

### Independent source-model oracle

```c
// Middle function: no local pointer copy interrupts the call relay.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa13880 | 0 | COPY | unique:0xa13980:8 | register:0x8:8 |
| ram:0xa13881 | 0 | CALL | - | const:0xa13890:8 |
| ram:0xa13882 | 0 | RETURN | - | const:0x0:8 |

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

## Function relay_9999

Entry: `ram:0xa270f0`; graph revision: 10000; operations: 4; values: 7.

### Independent source-model oracle

```c
// Leaf function: read the four-byte field at receiver offset +0x10.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa270f0 | 0 | INT_ADD | unique:0xa271f0:8 | register:0x8:8, const:0x10:8 |
| ram:0xa270f0 | 1 | LOAD | unique:0xa271f8:4 | const:0x1:8, unique:0xa271f0:8 |
| ram:0xa270f0 | 2 | COPY | register:0x0:4 | unique:0xa271f8:4 |
| ram:0xa270f0 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O4 (F0/V2) |
| 78 | O549 (F78/V1), O550 (F78/V2) |
| 157 | O1102 (F157/V1), O1103 (F157/V2) |
| 236 | O1655 (F236/V1), O1656 (F236/V2) |
| 314 | O2201 (F314/V1), O2202 (F314/V2) |
| 393 | O2754 (F393/V1), O2755 (F393/V2) |
| 472 | O3307 (F472/V1), O3308 (F472/V2) |
| 551 | O3860 (F551/V1), O3861 (F551/V2) |
| 629 | O4406 (F629/V1), O4407 (F629/V2) |
| 708 | O4959 (F708/V1), O4960 (F708/V2) |
| 787 | O5512 (F787/V1), O5513 (F787/V2) |
| 866 | O6065 (F866/V1), O6066 (F866/V2) |
| 944 | O6611 (F944/V1), O6612 (F944/V2) |
| 1023 | O7164 (F1023/V1), O7165 (F1023/V2) |
| 1102 | O7717 (F1102/V1), O7718 (F1102/V2) |
| 1180 | O8263 (F1180/V1), O8264 (F1180/V2) |
| 1259 | O8816 (F1259/V1), O8817 (F1259/V2) |
| 1338 | O9369 (F1338/V1), O9370 (F1338/V2) |
| 1417 | O9922 (F1417/V1), O9923 (F1417/V2) |
| 1495 | O10468 (F1495/V1), O10469 (F1495/V2) |
| 1574 | O11021 (F1574/V1), O11022 (F1574/V2) |
| 1653 | O11574 (F1653/V1), O11575 (F1653/V2) |
| 1732 | O12127 (F1732/V1), O12128 (F1732/V2) |
| 1810 | O12673 (F1810/V1), O12674 (F1810/V2) |
| 1889 | O13226 (F1889/V1), O13227 (F1889/V2) |
| 1968 | O13779 (F1968/V1), O13780 (F1968/V2) |
| 2047 | O14332 (F2047/V1), O14333 (F2047/V2) |
| 2125 | O14878 (F2125/V1), O14879 (F2125/V2) |
| 2204 | O15431 (F2204/V1), O15432 (F2204/V2) |
| 2283 | O15984 (F2283/V1), O15985 (F2283/V2) |
| 2361 | O16530 (F2361/V1), O16531 (F2361/V2) |
| 2440 | O17083 (F2440/V1), O17084 (F2440/V2) |
| 2519 | O17636 (F2519/V1), O17637 (F2519/V2) |
| 2598 | O18189 (F2598/V1), O18190 (F2598/V2) |
| 2676 | O18735 (F2676/V1), O18736 (F2676/V2) |
| 2755 | O19288 (F2755/V1), O19289 (F2755/V2) |
| 2834 | O19841 (F2834/V1), O19842 (F2834/V2) |
| 2913 | O20394 (F2913/V1), O20395 (F2913/V2) |
| 2991 | O20940 (F2991/V1), O20941 (F2991/V2) |
| 3070 | O21493 (F3070/V1), O21494 (F3070/V2) |
| 3149 | O22046 (F3149/V1), O22047 (F3149/V2) |
| 3228 | O22599 (F3228/V1), O22600 (F3228/V2) |
| 3306 | O23145 (F3306/V1), O23146 (F3306/V2) |
| 3385 | O23698 (F3385/V1), O23699 (F3385/V2) |
| 3464 | O24251 (F3464/V1), O24252 (F3464/V2) |
| 3542 | O24797 (F3542/V1), O24798 (F3542/V2) |
| 3621 | O25350 (F3621/V1), O25351 (F3621/V2) |
| 3700 | O25903 (F3700/V1), O25904 (F3700/V2) |
| 3779 | O26456 (F3779/V1), O26457 (F3779/V2) |
| 3857 | O27002 (F3857/V1), O27003 (F3857/V2) |
| 3936 | O27555 (F3936/V1), O27556 (F3936/V2) |
| 4015 | O28108 (F4015/V1), O28109 (F4015/V2) |
| 4094 | O28661 (F4094/V1), O28662 (F4094/V2) |
| 4172 | O29207 (F4172/V1), O29208 (F4172/V2) |
| 4251 | O29760 (F4251/V1), O29761 (F4251/V2) |
| 4330 | O30313 (F4330/V1), O30314 (F4330/V2) |
| 4409 | O30866 (F4409/V1), O30867 (F4409/V2) |
| 4487 | O31412 (F4487/V1), O31413 (F4487/V2) |
| 4566 | O31965 (F4566/V1), O31966 (F4566/V2) |
| 4645 | O32518 (F4645/V1), O32519 (F4645/V2) |
| 4723 | O33064 (F4723/V1), O33065 (F4723/V2) |
| 4802 | O33617 (F4802/V1), O33618 (F4802/V2) |
| 4881 | O34170 (F4881/V1), O34171 (F4881/V2) |
| 4960 | O34723 (F4960/V1), O34724 (F4960/V2) |
| 5038 | O35269 (F5038/V1), O35270 (F5038/V2) |
| 5117 | O35822 (F5117/V1), O35823 (F5117/V2) |
| 5196 | O36375 (F5196/V1), O36376 (F5196/V2) |
| 5275 | O36928 (F5275/V1), O36929 (F5275/V2) |
| 5353 | O37474 (F5353/V1), O37475 (F5353/V2) |
| 5432 | O38027 (F5432/V1), O38028 (F5432/V2) |
| 5511 | O38580 (F5511/V1), O38581 (F5511/V2) |
| 5589 | O39126 (F5589/V1), O39127 (F5589/V2) |
| 5668 | O39679 (F5668/V1), O39680 (F5668/V2) |
| 5747 | O40232 (F5747/V1), O40233 (F5747/V2) |
| 5826 | O40785 (F5826/V1), O40786 (F5826/V2) |
| 5904 | O41331 (F5904/V1), O41332 (F5904/V2) |
| 5983 | O41884 (F5983/V1), O41885 (F5983/V2) |
| 6062 | O42437 (F6062/V1), O42438 (F6062/V2) |
| 6141 | O42990 (F6141/V1), O42991 (F6141/V2) |
| 6219 | O43536 (F6219/V1), O43537 (F6219/V2) |
| 6298 | O44089 (F6298/V1), O44090 (F6298/V2) |
| 6377 | O44642 (F6377/V1), O44643 (F6377/V2) |
| 6456 | O45195 (F6456/V1), O45196 (F6456/V2) |
| 6534 | O45741 (F6534/V1), O45742 (F6534/V2) |
| 6613 | O46294 (F6613/V1), O46295 (F6613/V2) |
| 6692 | O46847 (F6692/V1), O46848 (F6692/V2) |
| 6770 | O47393 (F6770/V1), O47394 (F6770/V2) |
| 6849 | O47946 (F6849/V1), O47947 (F6849/V2) |
| 6928 | O48499 (F6928/V1), O48500 (F6928/V2) |
| 7007 | O49052 (F7007/V1), O49053 (F7007/V2) |
| 7085 | O49598 (F7085/V1), O49599 (F7085/V2) |
| 7164 | O50151 (F7164/V1), O50152 (F7164/V2) |
| 7243 | O50704 (F7243/V1), O50705 (F7243/V2) |
| 7322 | O51257 (F7322/V1), O51258 (F7322/V2) |
| 7400 | O51803 (F7400/V1), O51804 (F7400/V2) |
| 7479 | O52356 (F7479/V1), O52357 (F7479/V2) |
| 7558 | O52909 (F7558/V1), O52910 (F7558/V2) |
| 7637 | O53462 (F7637/V1), O53463 (F7637/V2) |
| 7715 | O54008 (F7715/V1), O54009 (F7715/V2) |
| 7794 | O54561 (F7794/V1), O54562 (F7794/V2) |
| 7873 | O55114 (F7873/V1), O55115 (F7873/V2) |
| 7951 | O55660 (F7951/V1), O55661 (F7951/V2) |
| 8030 | O56213 (F8030/V1), O56214 (F8030/V2) |
| 8109 | O56766 (F8109/V1), O56767 (F8109/V2) |
| 8188 | O57319 (F8188/V1), O57320 (F8188/V2) |
| 8266 | O57865 (F8266/V1), O57866 (F8266/V2) |
| 8345 | O58418 (F8345/V1), O58419 (F8345/V2) |
| 8424 | O58971 (F8424/V1), O58972 (F8424/V2) |
| 8503 | O59524 (F8503/V1), O59525 (F8503/V2) |
| 8581 | O60070 (F8581/V1), O60071 (F8581/V2) |
| 8660 | O60623 (F8660/V1), O60624 (F8660/V2) |
| 8739 | O61180 (F8739/V1), O61181 (F8739/V2) |
| 8818 | O61733 (F8818/V1), O61734 (F8818/V2) |
| 8896 | O62279 (F8896/V1), O62280 (F8896/V2) |
| 8975 | O62832 (F8975/V1), O62833 (F8975/V2) |
| 9054 | O63385 (F9054/V1), O63386 (F9054/V2) |
| 9132 | O63931 (F9132/V1), O63932 (F9132/V2) |
| 9211 | O64484 (F9211/V1), O64485 (F9211/V2) |
| 9290 | O65037 (F9290/V1), O65038 (F9290/V2) |
| 9369 | O65590 (F9369/V1), O65591 (F9369/V2) |
| 9447 | O66136 (F9447/V1), O66137 (F9447/V2) |
| 9526 | O66689 (F9526/V1), O66690 (F9526/V2) |
| 9605 | O67242 (F9605/V1), O67243 (F9605/V2) |
| 9684 | O67795 (F9684/V1), O67796 (F9684/V2) |
| 9762 | O68341 (F9762/V1), O68342 (F9762/V2) |
| 9841 | O68894 (F9841/V1), O68895 (F9841/V2) |
| 9920 | O69447 (F9920/V1), O69448 (F9920/V2) |
| 9999 | O70000 (F9999/V1), O70001 (F9999/V2) |

_Showing 128 evenly sampled rows out of 10000; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4 | `copy.same-width.bits.v1` |
| 78 | O549, O550 | `copy.same-width.bits.v1` |
| 157 | O1102, O1103 | `copy.same-width.bits.v1` |
| 236 | O1655, O1656 | `copy.same-width.bits.v1` |
| 314 | O2201, O2202 | `copy.same-width.bits.v1` |
| 393 | O2754, O2755 | `copy.same-width.bits.v1` |
| 472 | O3307, O3308 | `copy.same-width.bits.v1` |
| 551 | O3860, O3861 | `copy.same-width.bits.v1` |
| 629 | O4406, O4407 | `copy.same-width.bits.v1` |
| 708 | O4959, O4960 | `copy.same-width.bits.v1` |
| 787 | O5512, O5513 | `copy.same-width.bits.v1` |
| 866 | O6065, O6066 | `copy.same-width.bits.v1` |
| 944 | O6611, O6612 | `copy.same-width.bits.v1` |
| 1023 | O7164, O7165 | `copy.same-width.bits.v1` |
| 1102 | O7717, O7718 | `copy.same-width.bits.v1` |
| 1180 | O8263, O8264 | `copy.same-width.bits.v1` |
| 1259 | O8816, O8817 | `copy.same-width.bits.v1` |
| 1338 | O9369, O9370 | `copy.same-width.bits.v1` |
| 1417 | O9922, O9923 | `copy.same-width.bits.v1` |
| 1495 | O10468, O10469 | `copy.same-width.bits.v1` |
| 1574 | O11021, O11022 | `copy.same-width.bits.v1` |
| 1653 | O11574, O11575 | `copy.same-width.bits.v1` |
| 1732 | O12127, O12128 | `copy.same-width.bits.v1` |
| 1810 | O12673, O12674 | `copy.same-width.bits.v1` |
| 1889 | O13226, O13227 | `copy.same-width.bits.v1` |
| 1968 | O13779, O13780 | `copy.same-width.bits.v1` |
| 2047 | O14332, O14333 | `copy.same-width.bits.v1` |
| 2125 | O14878, O14879 | `copy.same-width.bits.v1` |
| 2204 | O15431, O15432 | `copy.same-width.bits.v1` |
| 2283 | O15984, O15985 | `copy.same-width.bits.v1` |
| 2361 | O16530, O16531 | `copy.same-width.bits.v1` |
| 2440 | O17083, O17084 | `copy.same-width.bits.v1` |
| 2519 | O17636, O17637 | `copy.same-width.bits.v1` |
| 2598 | O18189, O18190 | `copy.same-width.bits.v1` |
| 2676 | O18735, O18736 | `copy.same-width.bits.v1` |
| 2755 | O19288, O19289 | `copy.same-width.bits.v1` |
| 2834 | O19841, O19842 | `copy.same-width.bits.v1` |
| 2913 | O20394, O20395 | `copy.same-width.bits.v1` |
| 2991 | O20940, O20941 | `copy.same-width.bits.v1` |
| 3070 | O21493, O21494 | `copy.same-width.bits.v1` |
| 3149 | O22046, O22047 | `copy.same-width.bits.v1` |
| 3228 | O22599, O22600 | `copy.same-width.bits.v1` |
| 3306 | O23145, O23146 | `copy.same-width.bits.v1` |
| 3385 | O23698, O23699 | `copy.same-width.bits.v1` |
| 3464 | O24251, O24252 | `copy.same-width.bits.v1` |
| 3542 | O24797, O24798 | `copy.same-width.bits.v1` |
| 3621 | O25350, O25351 | `copy.same-width.bits.v1` |
| 3700 | O25903, O25904 | `copy.same-width.bits.v1` |
| 3779 | O26456, O26457 | `copy.same-width.bits.v1` |
| 3857 | O27002, O27003 | `copy.same-width.bits.v1` |
| 3936 | O27555, O27556 | `copy.same-width.bits.v1` |
| 4015 | O28108, O28109 | `copy.same-width.bits.v1` |
| 4094 | O28661, O28662 | `copy.same-width.bits.v1` |
| 4172 | O29207, O29208 | `copy.same-width.bits.v1` |
| 4251 | O29760, O29761 | `copy.same-width.bits.v1` |
| 4330 | O30313, O30314 | `copy.same-width.bits.v1` |
| 4409 | O30866, O30867 | `copy.same-width.bits.v1` |
| 4487 | O31412, O31413 | `copy.same-width.bits.v1` |
| 4566 | O31965, O31966 | `copy.same-width.bits.v1` |
| 4645 | O32518, O32519 | `copy.same-width.bits.v1` |
| 4723 | O33064, O33065 | `copy.same-width.bits.v1` |
| 4802 | O33617, O33618 | `copy.same-width.bits.v1` |
| 4881 | O34170, O34171 | `copy.same-width.bits.v1` |
| 4960 | O34723, O34724 | `copy.same-width.bits.v1` |
| 5038 | O35269, O35270 | `copy.same-width.bits.v1` |
| 5117 | O35822, O35823 | `copy.same-width.bits.v1` |
| 5196 | O36375, O36376 | `copy.same-width.bits.v1` |
| 5275 | O36928, O36929 | `copy.same-width.bits.v1` |
| 5353 | O37474, O37475 | `copy.same-width.bits.v1` |
| 5432 | O38027, O38028 | `copy.same-width.bits.v1` |
| 5511 | O38580, O38581 | `copy.same-width.bits.v1` |
| 5589 | O39126, O39127 | `copy.same-width.bits.v1` |
| 5668 | O39679, O39680 | `copy.same-width.bits.v1` |
| 5747 | O40232, O40233 | `copy.same-width.bits.v1` |
| 5826 | O40785, O40786 | `copy.same-width.bits.v1` |
| 5904 | O41331, O41332 | `copy.same-width.bits.v1` |
| 5983 | O41884, O41885 | `copy.same-width.bits.v1` |
| 6062 | O42437, O42438 | `copy.same-width.bits.v1` |
| 6141 | O42990, O42991 | `copy.same-width.bits.v1` |
| 6219 | O43536, O43537 | `copy.same-width.bits.v1` |
| 6298 | O44089, O44090 | `copy.same-width.bits.v1` |
| 6377 | O44642, O44643 | `copy.same-width.bits.v1` |
| 6456 | O45195, O45196 | `copy.same-width.bits.v1` |
| 6534 | O45741, O45742 | `copy.same-width.bits.v1` |
| 6613 | O46294, O46295 | `copy.same-width.bits.v1` |
| 6692 | O46847, O46848 | `copy.same-width.bits.v1` |
| 6770 | O47393, O47394 | `copy.same-width.bits.v1` |
| 6849 | O47946, O47947 | `copy.same-width.bits.v1` |
| 6928 | O48499, O48500 | `copy.same-width.bits.v1` |
| 7007 | O49052, O49053 | `copy.same-width.bits.v1` |
| 7085 | O49598, O49599 | `copy.same-width.bits.v1` |
| 7164 | O50151, O50152 | `copy.same-width.bits.v1` |
| 7243 | O50704, O50705 | `copy.same-width.bits.v1` |
| 7322 | O51257, O51258 | `copy.same-width.bits.v1` |
| 7400 | O51803, O51804 | `copy.same-width.bits.v1` |
| 7479 | O52356, O52357 | `copy.same-width.bits.v1` |
| 7558 | O52909, O52910 | `copy.same-width.bits.v1` |
| 7637 | O53462, O53463 | `copy.same-width.bits.v1` |
| 7715 | O54008, O54009 | `copy.same-width.bits.v1` |
| 7794 | O54561, O54562 | `copy.same-width.bits.v1` |
| 7873 | O55114, O55115 | `copy.same-width.bits.v1` |
| 7951 | O55660, O55661 | `copy.same-width.bits.v1` |
| 8030 | O56213, O56214 | `copy.same-width.bits.v1` |
| 8109 | O56766, O56767 | `copy.same-width.bits.v1` |
| 8188 | O57319, O57320 | `copy.same-width.bits.v1` |
| 8266 | O57865, O57866 | `copy.same-width.bits.v1` |
| 8345 | O58418, O58419 | `copy.same-width.bits.v1` |
| 8424 | O58971, O58972 | `copy.same-width.bits.v1` |
| 8503 | O59524, O59525 | `copy.same-width.bits.v1` |
| 8581 | O60070, O60071 | `copy.same-width.bits.v1` |
| 8660 | O60623, O60624 | `copy.same-width.bits.v1` |
| 8739 | O61180, O61181 | `copy.same-width.bits.v1` |
| 8818 | O61733, O61734 | `copy.same-width.bits.v1` |
| 8896 | O62279, O62280 | `copy.same-width.bits.v1` |
| 8975 | O62832, O62833 | `copy.same-width.bits.v1` |
| 9054 | O63385, O63386 | `copy.same-width.bits.v1` |
| 9132 | O63931, O63932 | `copy.same-width.bits.v1` |
| 9211 | O64484, O64485 | `copy.same-width.bits.v1` |
| 9290 | O65037, O65038 | `copy.same-width.bits.v1` |
| 9369 | O65590, O65591 | `copy.same-width.bits.v1` |
| 9447 | O66136, O66137 | `copy.same-width.bits.v1` |
| 9526 | O66689, O66690 | `copy.same-width.bits.v1` |
| 9605 | O67242, O67243 | `copy.same-width.bits.v1` |
| 9684 | O67795, O67796 | `copy.same-width.bits.v1` |
| 9762 | O68341, O68342 | `copy.same-width.bits.v1` |
| 9841 | O68894, O68895 | `copy.same-width.bits.v1` |
| 9920 | O69447, O69448 | `copy.same-width.bits.v1` |
| 9999 | O70000, O70001 | `copy.same-width.bits.v1` |

_Showing 128 evenly sampled rows out of 10000; model counts and test assertions cover the complete result._

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G78 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3941 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G157 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3144 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G236 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7437 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G314 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2103 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G393 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8281 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G472 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #699 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G551 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8874 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G629 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2429 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G708 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6742 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G787 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2156 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G866 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8036 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G944 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4462 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1023 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #443 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1102 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5571 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1180 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6059 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1259 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1876 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1338 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4603 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1417 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #848 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1495 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3282 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1574 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #830 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1653 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6611 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1732 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3494 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1810 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2078 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1889 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3896 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G1968 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5203 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2047 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9678 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2125 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9697 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2204 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8522 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2283 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2967 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2361 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2206 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2440 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7102 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2519 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1097 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2598 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5507 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2676 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8364 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2755 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5061 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2834 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8203 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2913 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7130 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G2991 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #614 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3070 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2528 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3149 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4340 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3228 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9276 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3306 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6954 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3385 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5379 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3464 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6474 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3542 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6416 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3621 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #667 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3700 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9045 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3779 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7411 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3857 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1743 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G3936 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8804 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4015 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #805 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4094 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5830 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4172 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1377 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4251 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7385 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4330 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1212 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4409 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5891 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4487 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9740 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4566 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7938 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4645 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2763 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4723 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3123 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4802 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4537 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4881 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6270 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G4960 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1214 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5038 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7139 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5117 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4184 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5196 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9600 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5275 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2604 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5353 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7858 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5432 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #129 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5511 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1904 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5589 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7588 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5668 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #339 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5747 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8454 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5826 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5985 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5904 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2838 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G5983 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #401 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6062 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9748 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6141 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2783 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6219 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5471 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6298 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3340 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6377 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3509 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6456 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2366 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6534 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3469 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6613 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9460 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6692 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5947 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6770 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9404 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6849 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7371 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G6928 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9226 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7007 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4181 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7085 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6607 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7164 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1084 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7243 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4513 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7322 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4878 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7400 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1417 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7479 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4759 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7558 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4828 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7637 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8126 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7715 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3679 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7794 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8594 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7873 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6534 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7951 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3173 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8030 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9159 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8109 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1380 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8188 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #8333 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8266 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #995 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8345 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9597 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8424 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5975 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8503 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2333 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8581 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5521 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8660 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3194 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8740 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #246 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8819 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4748 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8897 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6277 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G8976 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7851 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9055 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #785 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9133 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #6433 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9212 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9024 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9291 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7177 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9370 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2598 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9448 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2141 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9527 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7618 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9606 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #9631 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9685 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4206 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9763 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #1322 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9842 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2622 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G9921 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #4891 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G10000 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #3008 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |

_Showing 128 evenly sampled rows out of 10000; model counts and test assertions cover the complete result._

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | 10000 groups; sampled 128: G0, G78, G157, G236, G314, G393, G472, G551, G629, G708, G787, G866, G944, G1023, G1102, G1180, G1259, G1338, G1417, G1495, G1574, G1653, G1732, G1810, G1889, G1968, G2047, G2125, G2204, G2283, G2361, G2440, G2519, G2598, G2676, G2755, G2834, G2913, G2991, G3070, G3149, G3228, G3306, G3385, G3464, G3542, G3621, G3700, G3779, G3857, G3936, G4015, G4094, G4172, G4251, G4330, G4409, G4487, G4566, G4645, G4723, G4802, G4881, G4960, G5038, G5117, G5196, G5275, G5353, G5432, G5511, G5589, G5668, G5747, G5826, G5904, G5983, G6062, G6141, G6219, G6298, G6377, G6456, G6534, G6613, G6692, G6770, G6849, G6928, G7007, G7085, G7164, G7243, G7322, G7400, G7479, G7558, G7637, G7715, G7794, G7873, G7951, G8030, G8109, G8188, G8266, G8345, G8424, G8503, G8581, G8660, G8740, G8819, G8897, G8976, G9055, G9133, G9212, G9291, G9370, G9448, G9527, G9606, G9685, G9763, G9842, G9921, G10000, ... | 1 | yes | +0x10/4B / R | 10000 supporting field rows; sampled 128: F0, F78, F157, F236, F314, F393, F472, F551, F629, F708, F787, F866, F944, F1023, F1102, F1180, F1259, F1338, F1417, F1495, F1574, F1653, F1732, F1810, F1889, F1968, F2047, F2125, F2204, F2283, F2361, F2440, F2519, F2598, F2676, F2755, F2834, F2913, F2991, F3070, F3149, F3228, F3306, F3385, F3464, F3542, F3621, F3700, F3779, F3857, F3936, F4015, F4094, F4172, F4251, F4330, F4409, F4487, F4566, F4645, F4723, F4802, F4881, F4960, F5038, F5117, F5196, F5275, F5353, F5432, F5511, F5589, F5668, F5747, F5826, F5904, F5983, F6062, F6141, F6219, F6298, F6377, F6456, F6534, F6613, F6692, F6770, F6849, F6928, F7007, F7085, F7164, F7243, F7322, F7400, F7479, F7558, F7637, F7715, F7794, F7873, F7951, F8030, F8109, F8188, F8266, F8345, F8424, F8503, F8581, F8660, F8739, F8818, F8896, F8975, F9054, F9132, F9211, F9290, F9369, F9447, F9526, F9605, F9684, F9762, F9841, F9920, F9999, ... |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G78 | unknown origin | - | - | unknown |
| G157 | unknown origin | - | - | unknown |
| G236 | unknown origin | - | - | unknown |
| G314 | unknown origin | - | - | unknown |
| G393 | unknown origin | - | - | unknown |
| G472 | unknown origin | - | - | unknown |
| G551 | unknown origin | - | - | unknown |
| G629 | unknown origin | - | - | unknown |
| G708 | unknown origin | - | - | unknown |
| G787 | unknown origin | - | - | unknown |
| G866 | unknown origin | - | - | unknown |
| G944 | unknown origin | - | - | unknown |
| G1023 | unknown origin | - | - | unknown |
| G1102 | unknown origin | - | - | unknown |
| G1181 | unknown origin | - | - | unknown |
| G1259 | unknown origin | - | - | unknown |
| G1338 | unknown origin | - | - | unknown |
| G1417 | unknown origin | - | - | unknown |
| G1496 | unknown origin | - | - | unknown |
| G1574 | unknown origin | - | - | unknown |
| G1653 | unknown origin | - | - | unknown |
| G1732 | unknown origin | - | - | unknown |
| G1811 | unknown origin | - | - | unknown |
| G1889 | unknown origin | - | - | unknown |
| G1968 | unknown origin | - | - | unknown |
| G2047 | unknown origin | - | - | unknown |
| G2125 | unknown origin | - | - | unknown |
| G2204 | unknown origin | - | - | unknown |
| G2283 | unknown origin | - | - | unknown |
| G2362 | unknown origin | - | - | unknown |
| G2440 | unknown origin | - | - | unknown |
| G2519 | unknown origin | - | - | unknown |
| G2598 | unknown origin | - | - | unknown |
| G2677 | unknown origin | - | - | unknown |
| G2755 | unknown origin | - | - | unknown |
| G2834 | unknown origin | - | - | unknown |
| G2913 | unknown origin | - | - | unknown |
| G2992 | unknown origin | - | - | unknown |
| G3070 | unknown origin | - | - | unknown |
| G3149 | unknown origin | - | - | unknown |
| G3228 | unknown origin | - | - | unknown |
| G3307 | unknown origin | - | - | unknown |
| G3385 | unknown origin | - | - | unknown |
| G3464 | unknown origin | - | - | unknown |
| G3543 | unknown origin | - | - | unknown |
| G3622 | unknown origin | - | - | unknown |
| G3700 | unknown origin | - | - | unknown |
| G3779 | unknown origin | - | - | unknown |
| G3858 | unknown origin | - | - | unknown |
| G3937 | unknown origin | - | - | unknown |
| G4015 | unknown origin | - | - | unknown |
| G4094 | unknown origin | - | - | unknown |
| G4173 | unknown origin | - | - | unknown |
| G4251 | unknown origin | - | - | unknown |
| G4330 | unknown origin | - | - | unknown |
| G4409 | unknown origin | - | - | unknown |
| G4488 | unknown origin | - | - | unknown |
| G4566 | unknown origin | - | - | unknown |
| G4645 | unknown origin | - | - | unknown |
| G4724 | unknown origin | - | - | unknown |
| G4803 | unknown origin | - | - | unknown |
| G4881 | unknown origin | - | - | unknown |
| G4960 | unknown origin | - | - | unknown |
| G5039 | unknown origin | - | - | unknown |
| G5118 | unknown origin | - | - | unknown |
| G5196 | unknown origin | - | - | unknown |
| G5275 | unknown origin | - | - | unknown |
| G5354 | unknown origin | - | - | unknown |
| G5433 | unknown origin | - | - | unknown |
| G5511 | unknown origin | - | - | unknown |
| G5590 | unknown origin | - | - | unknown |
| G5669 | unknown origin | - | - | unknown |
| G5748 | unknown origin | - | - | unknown |
| G5826 | unknown origin | - | - | unknown |
| G5905 | unknown origin | - | - | unknown |
| G5984 | unknown origin | - | - | unknown |
| G6062 | unknown origin | - | - | unknown |
| G6141 | unknown origin | - | - | unknown |
| G6220 | unknown origin | - | - | unknown |
| G6299 | unknown origin | - | - | unknown |
| G6377 | unknown origin | - | - | unknown |
| G6456 | unknown origin | - | - | unknown |
| G6535 | unknown origin | - | - | unknown |
| G6614 | unknown origin | - | - | unknown |
| G6692 | unknown origin | - | - | unknown |
| G6771 | unknown origin | - | - | unknown |
| G6850 | unknown origin | - | - | unknown |
| G6929 | unknown origin | - | - | unknown |
| G7007 | unknown origin | - | - | unknown |
| G7086 | unknown origin | - | - | unknown |
| G7165 | unknown origin | - | - | unknown |
| G7244 | unknown origin | - | - | unknown |
| G7322 | unknown origin | - | - | unknown |
| G7401 | unknown origin | - | - | unknown |
| G7480 | unknown origin | - | - | unknown |
| G7559 | unknown origin | - | - | unknown |
| G7637 | unknown origin | - | - | unknown |
| G7716 | unknown origin | - | - | unknown |
| G7795 | unknown origin | - | - | unknown |
| G7874 | unknown origin | - | - | unknown |
| G7952 | unknown origin | - | - | unknown |
| G8031 | unknown origin | - | - | unknown |
| G8110 | unknown origin | - | - | unknown |
| G8188 | unknown origin | - | - | unknown |
| G8267 | unknown origin | - | - | unknown |
| G8346 | unknown origin | - | - | unknown |
| G8425 | unknown origin | - | - | unknown |
| G8503 | unknown origin | - | - | unknown |
| G8582 | unknown origin | - | - | unknown |
| G8661 | unknown origin | - | - | unknown |
| G8740 | unknown origin | - | - | unknown |
| G8818 | unknown origin | - | - | unknown |
| G8897 | unknown origin | - | - | unknown |
| G8976 | unknown origin | - | - | unknown |
| G9055 | unknown origin | - | - | unknown |
| G9133 | unknown origin | - | - | unknown |
| G9212 | unknown origin | - | - | unknown |
| G9291 | unknown origin | - | - | unknown |
| G9370 | unknown origin | - | - | unknown |
| G9448 | unknown origin | - | - | unknown |
| G9527 | unknown origin | - | - | unknown |
| G9606 | unknown origin | - | - | unknown |
| G9685 | unknown origin | - | - | unknown |
| G9763 | unknown origin | - | - | unknown |
| G9842 | unknown origin | - | - | unknown |
| G9921 | unknown origin | - | - | unknown |
| G10000 | unknown origin | - | - | unknown |

_Showing 128 evenly sampled rows out of 10001; model counts and test assertions cover the complete result._

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O61117 (relay_9999 / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O61111 (relay_9999 / op2)` |
| `O1629 (F232 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1625 (F232 / op2)` |
| `O3281 (F468 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O3277 (F468 / op2)` |
| `O4933 (F704 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4929 (F704 / op2)` |
| `O6585 (F940 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O6581 (F940 / op2)` |
| `O8244 (F1177 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O8240 (F1177 / op2)` |
| `O9896 (F1413 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O9892 (F1413 / op2)` |
| `O11548 (F1649 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O11544 (F1649 / op2)` |
| `O13200 (F1885 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13196 (F1885 / op2)` |
| `O14859 (F2122 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O14855 (F2122 / op2)` |
| `O16511 (F2358 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O16507 (F2358 / op2)` |
| `O18163 (F2594 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O18159 (F2594 / op2)` |
| `O19815 (F2830 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O19811 (F2830 / op2)` |
| `O21474 (F3067 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O21470 (F3067 / op2)` |
| `O23126 (F3303 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23122 (F3303 / op2)` |
| `O24778 (F3539 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O24774 (F3539 / op2)` |
| `O26430 (F3775 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O26426 (F3775 / op2)` |
| `O28089 (F4012 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O28085 (F4012 / op2)` |
| `O29741 (F4248 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O29737 (F4248 / op2)` |
| `O31393 (F4484 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O31389 (F4484 / op2)` |
| `O33045 (F4720 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O33041 (F4720 / op2)` |
| `O34697 (F4956 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O34693 (F4956 / op2)` |
| `O36356 (F5193 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O36352 (F5193 / op2)` |
| `O38008 (F5429 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O38004 (F5429 / op2)` |
| `O39660 (F5665 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O39656 (F5665 / op2)` |
| `O41312 (F5901 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O41308 (F5901 / op2)` |
| `O42971 (F6138 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O42967 (F6138 / op2)` |
| `O44623 (F6374 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O44619 (F6374 / op2)` |
| `O46275 (F6610 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O46271 (F6610 / op2)` |
| `O47927 (F6846 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O47923 (F6846 / op2)` |
| `O49586 (F7083 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O49582 (F7083 / op2)` |
| `O51238 (F7319 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O51234 (F7319 / op2)` |
| `O52890 (F7555 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O52886 (F7555 / op2)` |
| `O54542 (F7791 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O54538 (F7791 / op2)` |
| `O56201 (F8028 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O56197 (F8028 / op2)` |
| `O57853 (F8264 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O57849 (F8264 / op2)` |
| `O59505 (F8500 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O59501 (F8500 / op2)` |
| `O61161 (F8736 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O61157 (F8736 / op2)` |
| `O62813 (F8972 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O62809 (F8972 / op2)` |
| `O64472 (F9209 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O64468 (F9209 / op2)` |
| `O66124 (F9445 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O66120 (F9445 / op2)` |
| `O67776 (F9681 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O67772 (F9681 / op2)` |
| `O69428 (F9917 / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O69424 (F9917 / op2)` |
| `O5583 (F797 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C798 / `callsite(psm-function-sha256-v1-1553a50ae2069de99ee79f75a74daa736af15d3a9b454f89e4184df9623e0db3,op=2) && (true)` | `O5580 (F797 / op2)` |
| `O12352 (F1764 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1765 / `callsite(psm-function-sha256-v1-2e2618c95e2987a7fdb5c3f4819131a6d7ea97e893fe42034f771d9fa54cd8e8,op=2) && (true)` | `O12349 (F1764 / op2)` |
| `O11827 (F1689 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1690 / `callsite(psm-function-sha256-v1-2c8eea970b8ee855795273c7ec2dd43059988753c2c6b12e271a4fe9b7e26703,op=2) && (true)` | `O11824 (F1689 / op2)` |
| `O18386 (F2626 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2627 / `callsite(psm-function-sha256-v1-44452a3657041c34db8c2189cc79e7b1785eb86dd9793f6b30fbf83f62da547e,op=2) && (true)` | `O18383 (F2626 / op2)` |
| `O52161 (F7451 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7452 / `callsite(psm-function-sha256-v1-be914d1ff8494e0aa36808b803d73532f2381786e6f57203aed9918c68ebe817,op=2) && (true)` | `O52158 (F7451 / op2)` |
| `O34003 (F4857 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4858 / `callsite(psm-function-sha256-v1-7cf8f9c78820a73d65020eec8f8a41bd36d49d47faec51ea287b67c98ca1525e,op=2) && (true)` | `O34000 (F4857 / op2)` |
| `O6696 (F956 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C957 / `callsite(psm-function-sha256-v1-199c6e999d878d286a598e9689a25ededc2b8ffd3ce3ba7faab3c6504617571a,op=2) && (true)` | `O6693 (F956 / op2)` |
| `O48675 (F6953 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6954 / `callsite(psm-function-sha256-v1-b1750285198ffa25de73e33b8df43133ed2ac3370614f1aec247f0dcfba222d8,op=2) && (true)` | `O48672 (F6953 / op2)` |
| `O42053 (F6007 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6008 / `callsite(psm-function-sha256-v1-99c3d3c7a92feea9497e3c253c20bcbaa6c1e971b6a5596b3b317a77b7426d06,op=2) && (true)` | `O42050 (F6007 / op2)` |
| `O32204 (F4600 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4601 / `callsite(psm-function-sha256-v1-757224429be590f3583f8d546fdfad98b101d7f684481c8ac85fdfcf7a344b1e,op=2) && (true)` | `O32201 (F4600 / op2)` |
| `O2636 (F376 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C377 / `callsite(psm-function-sha256-v1-0951bbf517a4f6f8ecf8e3cef564c402d10d87cd7d92019abd61d044b2a52cea,op=2) && (true)` | `O2633 (F376 / op2)` |
| `O47534 (F6790 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6791 / `callsite(psm-function-sha256-v1-ad6fece1fbcb4e2f6bd10d65e2509fbd63f099e5e28304e2507901d3276d8a6a,op=2) && (true)` | `O47531 (F6790 / op2)` |
| `O18967 (F2709 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2710 / `callsite(psm-function-sha256-v1-4610ee1984bd937a85aa70ea39cead34a901820fe578dcec2769a8deb48f3b65,op=2) && (true)` | `O18964 (F2709 / op2)` |
| `O7515 (F1073 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1074 / `callsite(psm-function-sha256-v1-1cab35b3c3823863c8886e6561ac98ba873933cb12ad79f62fc124d6e6389eb4,op=2) && (true)` | `O7512 (F1073 / op2)` |
| `O63421 (F9059 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9059 / `callsite(psm-function-sha256-v1-e86b41de8f21b5b38378dde875b7a03d96bc6f3302763b36255145d746e4c260,op=2) && (true)` | `O63418 (F9059 / op2)` |
| `O4407 (F629 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C630 / `callsite(psm-function-sha256-v1-1039f520c86386696b351871de3760181eeea6f12d1feb2040e89f80cd9ed97a,op=2) && (true)` | `O4404 (F629 / op2)` |
| `O35676 (F5096 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5097 / `callsite(psm-function-sha256-v1-82aeaf57e0412a7acf24b66643af540710eb608754b04ced345272e0efd96e7e,op=2) && (true)` | `O35673 (F5096 / op2)` |
| `O3245 (F463 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C464 / `callsite(psm-function-sha256-v1-0b768ad805f333ae9915a6556cfb38af336dc7d2d6aff043eab74b1ec11308a0,op=2) && (true)` | `O3242 (F463 / op2)` |
| `O55206 (F7886 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7887 / `callsite(psm-function-sha256-v1-ca1a756be7f1b281a0cf7176ee911475eca07890c32c0d67316356101a62c441,op=2) && (true)` | `O55203 (F7886 / op2)` |
| `O64443 (F9205 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9205 / `callsite(psm-function-sha256-v1-ec7452d7486db657163f25474ec6ff2e9f21b0b218253822935e9639bbfcaa0a,op=2) && (true)` | `O64440 (F9205 / op2)` |
| `O12807 (F1829 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1830 / `callsite(psm-function-sha256-v1-2fb6e36963e47acb729ed4f70acbc32e839928b8c51c61209302987a1036f22b,op=2) && (true)` | `O12804 (F1829 / op2)` |
| `O69189 (F9883 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9883 / `callsite(psm-function-sha256-v1-fcf7530fba0f418d3bc7a41ac665fa5bb283ebf53d5d0002330bd649b14251c0,op=2) && (true)` | `O69186 (F9883 / op2)` |
| `O46617 (F6659 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6660 / `callsite(psm-function-sha256-v1-aaa605e8704c09a6240d495912b17646bccf1925aab26fd60b4ce21f8f5b5606,op=2) && (true)` | `O46614 (F6659 / op2)` |
| `O64030 (F9146 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9146 / `callsite(psm-function-sha256-v1-eae9078687be13b7150f94d3e0ed3f27c8577bf18b26bbb14e8b3db358fb567c,op=2) && (true)` | `O64027 (F9146 / op2)` |
| `O33121 (F4731 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4732 / `callsite(psm-function-sha256-v1-790510e81dec51f380046aab7807a79bdfa6852c83a447f677ec9d860cd73aa1,op=2) && (true)` | `O33118 (F4731 / op2)` |
| `O30314 (F4330 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4331 / `callsite(psm-function-sha256-v1-6ebda58b5f60727950cd3c66fb1cc3335085eb73c46282affd48818392d2ee11,op=2) && (true)` | `O30311 (F4330 / op2)` |
| `O64009 (F9143 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9143 / `callsite(psm-function-sha256-v1-ead3b8a7b01cdb404af6fff5bea7c2b295aa5742e87171461d0c4c15b8671650,op=2) && (true)` | `O64006 (F9143 / op2)` |
| `O10770 (F1538 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1539 / `callsite(psm-function-sha256-v1-29043a8f9f094f08b38169d78dca2b82e9980c5207c77b6c8f6708d05cdbb162,op=2) && (true)` | `O10767 (F1538 / op2)` |
| `O59077 (F8439 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8440 / `callsite(psm-function-sha256-v1-d89b4cb35c69143ec42ea088ca20915f141ce347589d474c911907a9c0f3de33,op=2) && (true)` | `O59074 (F8439 / op2)` |
| `O13206 (F1886 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1887 / `callsite(psm-function-sha256-v1-3142bba87dac6808ae5d1062a8f4659e2edf8be455dca3c1ad3d72b89d3c45b8,op=2) && (true)` | `O13203 (F1886 / op2)` |
| `O56277 (F8039 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8040 / `callsite(psm-function-sha256-v1-ce2b787f469eee076467973162c47c38df0cbee71a213ca3722d9bc658d2843f,op=2) && (true)` | `O56274 (F8039 / op2)` |
| `O22425 (F3203 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3204 / `callsite(psm-function-sha256-v1-511c21ce5946a3e30b39ce93738abfcb408c6bf12adf27ad143a596b6a1b9dde,op=2) && (true)` | `O22422 (F3203 / op2)` |
| `O24497 (F3499 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3500 / `callsite(psm-function-sha256-v1-593d288b814e72290b597fec96f82b2133b41ce4d2c80051409e2892acaa1433,op=2) && (true)` | `O24494 (F3499 / op2)` |
| `O31378 (F4482 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4483 / `callsite(psm-function-sha256-v1-7290aa872bd17de3c2ff6f0e29c02677197f8439ba8c311d46e7af985b2cdfbd,op=2) && (true)` | `O31375 (F4482 / op2)` |
| `O68027 (F9717 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9717 / `callsite(psm-function-sha256-v1-f88f5df2cd3a2ebc7daaff9f772a6b2ff198955c891baffb95fe54a5255d1daf,op=2) && (true)` | `O68024 (F9717 / op2)` |
| `O58251 (F8321 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8322 / `callsite(psm-function-sha256-v1-d58564e4e99aed768a8816e86c208b03d79355ffaad7cbac1d79741de9596b1d,op=2) && (true)` | `O58248 (F8321 / op2)` |
| `O25491 (F3641 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3642 / `callsite(psm-function-sha256-v1-5d20ca4a8ca97275e1b53d7babc55f376c2024eb725a88ef1138d8e86cf6d0b6,op=2) && (true)` | `O25488 (F3641 / op2)` |
| `O39043 (F5577 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5578 / `callsite(psm-function-sha256-v1-8ebc0eeb7d1025a446df9ea0018684891b72846096475f2d8efdb9f5ff8ae4fa,op=2) && (true)` | `O39040 (F5577 / op2)` |
| `O49109 (F7015 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7016 / `callsite(psm-function-sha256-v1-b38cbe41f893fec64f8d7656cf0319496f8e67a4871cc0e29d8da4e74c0e9ec9,op=2) && (true)` | `O49106 (F7015 / op2)` |
| `O45259 (F6465 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6466 / `callsite(psm-function-sha256-v1-a54044d87bd8f88559272fb4c007c80483d71ffbe677bcdff8b4791c30c8d815,op=2) && (true)` | `O45256 (F6465 / op2)` |
| `O18806 (F2686 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2687 / `callsite(psm-function-sha256-v1-458f929e7a6d9231ae432cda513d82b936530c95b9d264a4e46302e8ed75ed96,op=2) && (true)` | `O18803 (F2686 / op2)` |
| `O43061 (F6151 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6152 / `callsite(psm-function-sha256-v1-9dae0ae69993e599ffef3a0fa165bb72321d43de5bef6f930ff8a8ef1069e6e7,op=2) && (true)` | `O43058 (F6151 / op2)` |
| `O25680 (F3668 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3669 / `callsite(psm-function-sha256-v1-5de4ecd5e7b8ac0c90d652e7662c7e0e6df8adde8d4e7d731d01fe5f0c48bc26,op=2) && (true)` | `O25677 (F3668 / op2)` |
| `O39183 (F5597 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5598 / `callsite(psm-function-sha256-v1-8f65de2b9c29ff6e2a3f4afc78b01e48a558b8df2feb5b4922e941aba7077f9c,op=2) && (true)` | `O39180 (F5597 / op2)` |
| `O44839 (F6405 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6406 / `callsite(psm-function-sha256-v1-a402b6aad5f3e48bc0adb05b77cabc10726ef877630ee1ce045a4023e8a177e4,op=2) && (true)` | `O44836 (F6405 / op2)` |
| `O68685 (F9811 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9811 / `callsite(psm-function-sha256-v1-fabf3d2b430f03cbce2a2e53c53361799521093eaee4bd3e0acd44bb7bb520a8,op=2) && (true)` | `O68682 (F9811 / op2)` |
| `O66669 (F9523 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9523 / `callsite(psm-function-sha256-v1-f44b1b0352cc8b535f855b6f87f7c69ae451907abeb729d0095628111562c874,op=2) && (true)` | `O66666 (F9523 / op2)` |
| `O39463 (F5637 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5638 / `callsite(psm-function-sha256-v1-9065a64805c72059c0dd9f62f951f5e0ff52a3cb3c80f380a2db49a689870bfe,op=2) && (true)` | `O39460 (F5637 / op2)` |
| `O22320 (F3188 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3189 / `callsite(psm-function-sha256-v1-50a5c7cac7d4856f679023306f3f2e1580ccd0e8ea34bb230af3f7338c810eac,op=2) && (true)` | `O22317 (F3188 / op2)` |
| `O42746 (F6106 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6107 / `callsite(psm-function-sha256-v1-9c57e599eb57c354723ea2e16efdd57a3edab0a44b9f909478f4dd9fba72367a,op=2) && (true)` | `O42743 (F6106 / op2)` |
| `O13521 (F1931 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1932 / `callsite(psm-function-sha256-v1-324f1752689ad81f161d34c5a967555068df334bc4137b490ba1840972a017ef,op=2) && (true)` | `O13518 (F1931 / op2)` |
| `O49452 (F7064 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7065 / `callsite(psm-function-sha256-v1-b498b8dd4d6aeec1d638b7a9b1138609b9e53af60a12f365085233b30d22bbab,op=2) && (true)` | `O49449 (F7064 / op2)` |
| `O67600 (F9656 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C9656 / `callsite(psm-function-sha256-v1-f77e09e579a6619cdbf3d1b29e35cba2cdaa339230e6f97fac4850926f3e86f1,op=2) && (true)` | `O67597 (F9656 / op2)` |
| `O7718 (F1102 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1103 / `callsite(psm-function-sha256-v1-1d5026f41b6018f281d142bb976b381fd5e04895d353da65e5f05857fa841449,op=2) && (true)` | `O7715 (F1102 / op2)` |
| `O49774 (F7110 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7111 / `callsite(psm-function-sha256-v1-b5ce77227b4c269f1db599047e9751fe0c39ad743b8da1d5b562bcddce430261,op=2) && (true)` | `O49771 (F7110 / op2)` |
| `O58790 (F8398 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8399 / `callsite(psm-function-sha256-v1-d7846a1bbd741701ffba0bdd7a633fc74bc90822a80ecfbef5c4e991f993bc88,op=2) && (true)` | `O58787 (F8398 / op2)` |
| `O55367 (F7909 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7910 / `callsite(psm-function-sha256-v1-cacbfdd74a0e04cf9a06a093d0b46622e8b793c0d01aee8d4d746b29cbb15022,op=2) && (true)` | `O55364 (F7909 / op2)` |
| `O8467 (F1209 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1210 / `callsite(psm-function-sha256-v1-20386f3e40e7c23cdf37af1f8e551f04fc4890bb159dde85c5a0656bf1f88271,op=2) && (true)` | `O8464 (F1209 / op2)` |
| `O62581 (F8939 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8939 / `callsite(psm-function-sha256-v1-e54cbc276e71467f18b6139fbba3a2f16da05dc292c60d22c1dc3bd9ba115bbc,op=2) && (true)` | `O62578 (F8939 / op2)` |
| `O25631 (F3661 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3662 / `callsite(psm-function-sha256-v1-5daf84ee9938baa2839e627d827445f5a4f832dbb9e312ea1b580212bd03abe6,op=2) && (true)` | `O25628 (F3661 / op2)` |
| `O5912 (F844 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C845 / `callsite(psm-function-sha256-v1-16b098d2d3a63b78b39a24d4efe9bfac7a64ce29a77add93efe803b23a6eee49,op=2) && (true)` | `O5909 (F844 / op2)` |
| `O36663 (F5237 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5238 / `callsite(psm-function-sha256-v1-85ca7af668e3729431107407557650b1125f576a53dedcfdc117fbf7cef7a208,op=2) && (true)` | `O36660 (F5237 / op2)` |
| `O49872 (F7124 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7125 / `callsite(psm-function-sha256-v1-b62ec36e3227916504536e252fb791c86ad5e2a15618e5bb0314cf64eb417a0f,op=2) && (true)` | `O49869 (F7124 / op2)` |
| `O3224 (F460 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C461 / `callsite(psm-function-sha256-v1-0b6858f3392b235a50483b8e346c103a5992c28d93fb98c284cd5e640647d094,op=2) && (true)` | `O3221 (F460 / op2)` |
| `O41206 (F5886 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5887 / `callsite(psm-function-sha256-v1-96b968f85b4682101f1d3d140350a0f5d1185570125ddd4c1d0f0a6aaf4bd6c0,op=2) && (true)` | `O41203 (F5886 / op2)` |
| `O12709 (F1815 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1816 / `callsite(psm-function-sha256-v1-2f3657540a77d3aa940e794a50ab556c70740db61589214c3e85bb2ab340777d,op=2) && (true)` | `O12706 (F1815 / op2)` |
| `O62763 (F8965 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8965 / `callsite(psm-function-sha256-v1-e5fec6fabb289612208158d73bf7fd2eb52b8658c332399bc9a0fcbb1735bb8c,op=2) && (true)` | `O62760 (F8965 / op2)` |
| `O62798 (F8970 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8970 / `callsite(psm-function-sha256-v1-e626a3fe4849240f359a3ac809dc08a2e9fa8d1c061f40222a8c5b641a2e6c15,op=2) && (true)` | `O62795 (F8970 / op2)` |
| `O33177 (F4739 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4740 / `callsite(psm-function-sha256-v1-792839ee2bbb46a2556803d9385beb9c57705e375309118c220c39ec85bccede,op=2) && (true)` | `O33174 (F4739 / op2)` |
| `O44783 (F6397 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6398 / `callsite(psm-function-sha256-v1-a3dacc966c7b6441ac9c00f7d77843b2966ddbbdf1dbe87790e83401e465de39,op=2) && (true)` | `O44780 (F6397 / op2)` |
| `O57523 (F8217 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8218 / `callsite(psm-function-sha256-v1-d2dc9d9b11f5e045e449c182a9b3f1ed06529014746aac027a835e00ffc8d4a9,op=2) && (true)` | `O57520 (F8217 / op2)` |
| `O13647 (F1949 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1950 / `callsite(psm-function-sha256-v1-32fa8fa356a61f4a4be91170e0ab39013b507d3142462b04c4f4deea175b812f,op=2) && (true)` | `O13644 (F1949 / op2)` |
| `O13241 (F1891 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1892 / `callsite(psm-function-sha256-v1-315725392834bf7a45721e8b437c919156a59bd1adce80a68c4f532817268dab,op=2) && (true)` | `O13238 (F1891 / op2)` |
| `O44832 (F6404 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6405 / `callsite(psm-function-sha256-v1-a3fd4bb1dc3c64c1b757679556934a4ed7d04bd88a92bff2cd4d9886f4480575,op=2) && (true)` | `O44829 (F6404 / op2)` |
| `O2482 (F354 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C355 / `callsite(psm-function-sha256-v1-08da8bac91380daf558cef13c66812242b3b1ffeeec558ae9929f2db08dde406,op=2) && (true)` | `O2479 (F354 / op2)` |
| `O2958 (F422 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C423 / `callsite(psm-function-sha256-v1-0ab3d632f4c7d2e6909525962609caafa7a3c05d1e9c95141bdcc9b352056907,op=2) && (true)` | `O2955 (F422 / op2)` |
| `O7452 (F1064 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1065 / `callsite(psm-function-sha256-v1-1c659e65494aee85fe319030cf4423ec1eb2d296968349c117c1de0d77a4b880,op=2) && (true)` | `O7449 (F1064 / op2)` |
| `O60463 (F8637 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8638 / `callsite(psm-function-sha256-v1-de1556f422320dbaf1c2f8078731b9176cd5b31191df1aafd02163b042761247,op=2) && (true)` | `O60460 (F8637 / op2)` |
| `O36775 (F5253 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5254 / `callsite(psm-function-sha256-v1-86383560d60966edc6b671946a4f8c1c23ff579c31e6ab43531256fb365aa621,op=2) && (true)` | `O36772 (F5253 / op2)` |
| `O24616 (F3516 / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3517 / `callsite(psm-function-sha256-v1-59976f906eea9d7295a7325585832885bfa5ebe7eefd6c4a0452d31ff82239d3,op=2) && (true)` | `O24613 (F3516 / op2)` |
| `O63946 (F9134 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9134 / `callsite(psm-function-sha256-v1-ea89ef57523d631b3a9687db64257859f703aee81b6c86568c08dd3e2fa4a39c,op=2) && (true)` | `O63943 (F9134 / op2)` |
| `O8019 (F1145 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1146 / `callsite(psm-function-sha256-v1-1e573e903de1568e6ac688aa5fcb652601d88bfff6a4753c54437e0bc4ce3e94,op=2) && (true)` | `O8016 (F1145 / op2)` |
| `O64702 (F9242 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C9242 / `callsite(psm-function-sha256-v1-ed388f773033fb5e743de545478e679aa07cbd4e05632760483da185104d310f,op=2) && (true)` | `O64699 (F9242 / op2)` |
| `O42949 (F6135 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6136 / `callsite(psm-function-sha256-v1-9d69bc72f481f1625056dba67fe9936d5923db2461ace920294f5d3ce8af2cc0,op=2) && (true)` | `O42946 (F6135 / op2)` |
| `O20339 (relay_0 / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2906 / `callsite(psm-function-sha256-v1-4a3a6d915269d8af25e423724907c09975264b295c6b8bdb8ba1370e89814c0c,op=2) && (true)` | `O20336 (relay_0 / op2)` |

_Showing 128 evenly sampled rows out of 30003; model counts and test assertions cover the complete result._

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / relay_9999 / G0 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1 / function F5514 / G5515 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10001: true) | function F5514 O2 -> relay_9999 O4 | C5515 / function F5514 / `callsite(psm-function-sha256-v1-8d0f618fb5bc0f04789e835e7368f52f394a034b4b1b89bac1691deabf5152ee,op=2) && (true)` |
| field #78 / immediate parent #77 / function F797 / G798 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #79 / function F1665 / G1666 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10079: true) | function F1665 O2 -> function F797 O2 | C1666 / function F1665 / `callsite(psm-function-sha256-v1-2c190627c6255d9508b802c31b2b785f28c968d90cb3fcc7beda63a2e4e1eb33,op=2) && (true)` |
| field #157 / immediate parent #156 / function F2651 / G2652 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #158 / function F2750 / G2751 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10158: true) | function F2750 O2 -> function F2651 O2 | C2751 / function F2750 / `callsite(psm-function-sha256-v1-471208babe42dc5bdba647c8065266f799aeaf3da2fd2fe83ae1c8302080e983,op=2) && (true)` |
| field #236 / immediate parent #235 / function F1223 / G1224 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #237 / function F3627 / G3628 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10237: true) | function F3627 O2 -> function F1223 O2 | C3628 / function F3627 / `callsite(psm-function-sha256-v1-5c9ba6064d366c0d53500394ac3d22ee522d29fb3c20d0a1b94724a06c3e18d4,op=2) && (true)` |
| field #314 / immediate parent #313 / function F1689 / G1690 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #315 / function F5797 / G5798 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10315: true) | function F5797 O2 -> function F1689 O2 | C5798 / function F5797 / `callsite(psm-function-sha256-v1-944de39f83505e56f4b79678d34a102aef8d689b1d58cd3f010e52fa3d5b372a,op=2) && (true)` |
| field #393 / immediate parent #392 / function F8993 / G8994 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #394 / function F3974 / G3975 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10394: true) | function F3974 O2 -> function F8993 O2 | C3975 / function F3974 / `callsite(psm-function-sha256-v1-658e08b83e2f9461b9a6637e5751d6a8557eade26243b37d955d53de17bdf8bb,op=2) && (true)` |
| field #472 / immediate parent #471 / function F9305 / G9306 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #473 / function F3150 / G3151 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10473: true) | function F3150 O2 -> function F9305 O2 | C3151 / function F3150 / `callsite(psm-function-sha256-v1-4f9bac480be24fa4aab076bd052fbbfb7bbf498ca7fc18863bd924f2c1669f68,op=2) && (true)` |
| field #551 / immediate parent #550 / function F4442 / G4443 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #552 / function F6074 / G6075 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10552: true) | function F6074 O2 -> function F4442 O2 | C6075 / function F6074 / `callsite(psm-function-sha256-v1-9b996c623b5573f2c1ec0e5a07b9c9b655685b58c823dc614064e7deffe20325,op=2) && (true)` |
| field #629 / immediate parent #628 / function F2571 / G2572 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #630 / function F4536 / G4537 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10630: true) | function F4536 O2 -> function F2571 O2 | C4537 / function F4536 / `callsite(psm-function-sha256-v1-73dd4112d740792b63ffdbe3a23a245f9dba7dce5b4fcbc0cb24d2f517ec94dc,op=2) && (true)` |
| field #708 / immediate parent #707 / function F9283 / G9284 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #709 / function F5771 / G5772 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10709: true) | function F5771 O2 -> function F9283 O2 | C5772 / function F5771 / `callsite(psm-function-sha256-v1-93cd6d4ffb42d962f5a6f93127258cacf651608b09669f2fb4fce54cd0548e9c,op=2) && (true)` |
| field #787 / immediate parent #786 / function F2915 / G2916 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #788 / function F6142 / G6143 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10788: true) | function F6142 O2 -> function F2915 O2 | C6143 / function F6142 / `callsite(psm-function-sha256-v1-9d8c88b85ef5beec8cd6e42342ef213a3f89e23ea805fecb6cb4f65026235934,op=2) && (true)` |
| field #865 / immediate parent #864 / function F8448 / G8449 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #866 / function F3168 / G3169 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10866: true) | function F3168 O2 -> function F8448 O2 | C3169 / function F3168 / `callsite(psm-function-sha256-v1-502710cdd2e9066e2e87594125893b25098d7f7f149f56be6b8535386f708509,op=2) && (true)` |
| field #944 / immediate parent #943 / function F2342 / G2343 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #945 / function F7687 / G7688 +0x10 / 4 bytes (delta +0x0, may; constant address; context C10945: true) | function F7687 O2 -> function F2342 O2 | C7688 / function F7687 / `callsite(psm-function-sha256-v1-c47ff4ef8471bc4bec49910fe75b74ba90e77bf3d9d50e3fbdd44401f4f40aa7,op=2) && (true)` |
| field #1023 / immediate parent #1022 / function F6007 / G6008 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1024 / function F7969 / G7970 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11024: true) | function F7969 O2 -> function F6007 O2 | C7970 / function F7969 / `callsite(psm-function-sha256-v1-cc5883e8830d0c68c3b05f6ca2499b0824280f71a7bf7df21af80205f2941eea,op=2) && (true)` |
| field #1102 / immediate parent #1101 / function F1357 / G1358 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1103 / function F5081 / G5082 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11103: true) | function F5081 O2 -> function F1357 O2 | C5082 / function F5081 / `callsite(psm-function-sha256-v1-824e17b2ddc15225c503cdc921f92c200ad38bf7ea3d6c3f5067c9ec5fd74135,op=2) && (true)` |
| field #1180 / immediate parent #1179 / function F2582 / G2583 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1181 / function F6421 / G6422 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11181: true) | function F6421 O2 -> function F2582 O2 | C6422 / function F6421 / `callsite(psm-function-sha256-v1-a441d86ac1b152ba1a2f93c3562f5818e8ef4f3fd375d4920995d89a9be087ae,op=2) && (true)` |
| field #1259 / immediate parent #1258 / function F376 / G377 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1260 / function F7547 / G7548 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11260: true) | function F7547 O2 -> function F376 O2 | C7548 / function F7547 / `callsite(psm-function-sha256-v1-c0e96efd7f20f84b128b8465cdd3e2a48d8a88bf9dba6da73f0a7d48f3108e32,op=2) && (true)` |
| field #1338 / immediate parent #1337 / function F9884 / G9885 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1339 / function F1823 / G1824 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11339: true) | function F1823 O2 -> function F9884 O2 | C1824 / function F1823 / `callsite(psm-function-sha256-v1-2f81cde5616abaf4f4d454245aabea379ba66d4fffe20492fdb7bf80b018d181,op=2) && (true)` |
| field #1417 / immediate parent #1416 / function F7155 / G7156 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1418 / function F7399 / G7400 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11418: true) | function F7399 O2 -> function F7155 O2 | C7400 / function F7399 / `callsite(psm-function-sha256-v1-bd40e9fe7b1860645b51421d0db4eef94957eea4c3f646e0c710e654792fc264,op=2) && (true)` |
| field #1495 / immediate parent #1494 / function F2709 / G2710 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1496 / function F5542 / G5543 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11496: true) | function F5542 O2 -> function F2709 O2 | C5543 / function F5542 / `callsite(psm-function-sha256-v1-8df24b85d5c0cb54de5e0b3027eb2dfab2423d7f98b7a4a20a1f3122545f2806,op=2) && (true)` |
| field #1574 / immediate parent #1573 / function F7756 / G7757 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1575 / function F897 / G898 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11575: true) | function F897 O2 -> function F7756 O2 | C898 / function F897 / `callsite(psm-function-sha256-v1-18363a280d5a66c87aec29481bcc4da1b2d89cbbc1cc38247ff96ddc7b97b931,op=2) && (true)` |
| field #1653 / immediate parent #1652 / function F6289 / G6290 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1654 / function F7113 / G7114 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11654: true) | function F7113 O2 -> function F6289 O2 | C7114 / function F7113 / `callsite(psm-function-sha256-v1-b5e15b43519978a1e2faf5e5aa1e3b693ee054571c93add78d703109ca8cae7e,op=2) && (true)` |
| field #1731 / immediate parent #1730 / function F3475 / G3476 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1732 / function F9253 / G9254 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11732: true) | function F9253 O2 -> function F3475 O2 | C9253 / function F9253 / `callsite(psm-function-sha256-v1-ed7d17d159631b5b9e03d445421e4d8423dda42b40ffbbec83f1107b78687809,op=2) && (true)` |
| field #1810 / immediate parent #1809 / function F3020 / G3021 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1811 / function F4474 / G4475 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11811: true) | function F4474 O2 -> function F3020 O2 | C4475 / function F4474 / `callsite(psm-function-sha256-v1-726bd207164ae92d96a58534aa78bd17c1c13506f23a6e3ac1dd83f6ac3aa2c8,op=2) && (true)` |
| field #1889 / immediate parent #1888 / function F7645 / G7646 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1890 / function F1841 / G1842 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11890: true) | function F1841 O2 -> function F7645 O2 | C1842 / function F1841 / `callsite(psm-function-sha256-v1-300f5d13a238efe6b32b0b0708db041340e1a49cdae04a309ecd5b4d2327b49c,op=2) && (true)` |
| field #1968 / immediate parent #1967 / function F5463 / G5464 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #1969 / function F6968 / G6969 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11969: true) | function F6968 O2 -> function F5463 O2 | C6969 / function F6968 / `callsite(psm-function-sha256-v1-b205630192d95e45bd408c4b2db7e2a2560febd7484695a9d87faf9c97385825,op=2) && (true)` |
| field #2046 / immediate parent #2045 / function F7173 / G7174 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2047 / function F1252 / G1253 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12047: true) | function F1252 O2 -> function F7173 O2 | C1253 / function F1252 / `callsite(psm-function-sha256-v1-215a4c3f3dd5931d71127044f2924a21a442b9fed658f0f0fb0fcfe48987baa3,op=2) && (true)` |
| field #2125 / immediate parent #2124 / function F657 / G658 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2126 / function F721 / G722 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12126: true) | function F721 O2 -> function F657 O2 | C722 / function F721 / `callsite(psm-function-sha256-v1-12b41f4aa55c18a5b6befd72e7219d5e91146d82f7d171d953b2e7be4dba9e0e,op=2) && (true)` |
| field #2204 / immediate parent #2203 / function F7886 / G7887 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2205 / function F205 / G206 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12205: true) | function F205 O2 -> function F7886 O2 | C206 / function F205 / `callsite(psm-function-sha256-v1-050ec4628c025770f9ca52388a313ba5b400c121128fd11a242ec5f7201074ea,op=2) && (true)` |
| field #2283 / immediate parent #2282 / function F3531 / G3532 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2284 / function F4017 / G4018 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12284: true) | function F4017 O2 -> function F3531 O2 | C4018 / function F4017 / `callsite(psm-function-sha256-v1-6703d62c538df3b1e4be442a05a27c0af50f8167949c5cef6e1af38a23be80cb,op=2) && (true)` |
| field #2361 / immediate parent #2360 / function F3744 / G3745 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2362 / function F6669 / G6670 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12362: true) | function F6669 O2 -> function F3744 O2 | C6670 / function F6669 / `callsite(psm-function-sha256-v1-aad8d98cd8d441d8c68c7631e8dc09891b3d1981c0972e3e217d5dbe52d48a76,op=2) && (true)` |
| field #2440 / immediate parent #2439 / function F1829 / G1830 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2441 / function F4788 / G4789 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12441: true) | function F4788 O2 -> function F1829 O2 | C4789 / function F4788 / `callsite(psm-function-sha256-v1-7ac7cae7a20f75f103b8563125762d7d464c154c65eb11532945391393a65c1d,op=2) && (true)` |
| field #2519 / immediate parent #2518 / function F1481 / G1482 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2520 / function F1351 / G1352 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12520: true) | function F1351 O2 -> function F1481 O2 | C1352 / function F1351 / `callsite(psm-function-sha256-v1-23cca55669a13bb983709695065f606e2e9bb39e87570948b60732256cdcd201,op=2) && (true)` |
| field #2597 / immediate parent #2596 / function F1147 / G1148 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2598 / function F8798 / G8799 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12598: true) | function F8798 O2 -> function F1147 O2 | C8798 / function F8798 / `callsite(psm-function-sha256-v1-e1c20dcd2e13c40c2b6b153512fafdef43e41fe103c9fb21a53c444a35e85009,op=2) && (true)` |
| field #2676 / immediate parent #2675 / function F7850 / G7851 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2677 / function F9356 / G9357 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12677: true) | function F9356 O2 -> function F7850 O2 | C9356 / function F9356 / `callsite(psm-function-sha256-v1-f0746ffa3f505af88d01df44d7c4b6e6e43cde8528599190e4b49097d6b92921,op=2) && (true)` |
| field #2755 / immediate parent #2754 / function F8531 / G8532 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2756 / function F6313 / G6314 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12756: true) | function F6313 O2 -> function F8531 O2 | C6314 / function F6313 / `callsite(psm-function-sha256-v1-a1aed5026903ff74b03370df9f05ba4d425aec6e90dcf386d2b1d910b3416e7d,op=2) && (true)` |
| field #2834 / immediate parent #2833 / function F6103 / G6104 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2835 / function F6300 / G6301 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12835: true) | function F6300 O2 -> function F6103 O2 | C6301 / function F6300 / `callsite(psm-function-sha256-v1-a15575c332546150dc40d096dc0616fb6a4bc1a7cf5b46a01fb4e2fb5fae9822,op=2) && (true)` |
| field #2912 / immediate parent #2911 / function F3786 / G3787 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2913 / function F5450 / G5451 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12913: true) | function F5450 O2 -> function F3786 O2 | C5451 / function F5450 / `callsite(psm-function-sha256-v1-8b870d4c1d98c7082880fe0d588ab6b68c6f3847ee2c48684e4cb32410450974,op=2) && (true)` |
| field #2991 / immediate parent #2990 / function F2810 / G2811 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #2992 / function F4719 / G4720 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12992: true) | function F4719 O2 -> function F2810 O2 | C4720 / function F4719 / `callsite(psm-function-sha256-v1-788e1f788da0b761b66a08d632615b437e8fe49e183157ae82ed8cc725617414,op=2) && (true)` |
| field #3070 / immediate parent #3069 / function F3574 / G3575 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3071 / function F5475 / G5476 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13071: true) | function F5475 O2 -> function F3574 O2 | C5476 / function F5475 / `callsite(psm-function-sha256-v1-8c1412143c56c90bed74a25131a67b65d129987a50c2a3e845dc4a22a473c2b0,op=2) && (true)` |
| field #3148 / immediate parent #3147 / function F5647 / G5648 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3149 / function F9143 / G9144 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13149: true) | function F9143 O2 -> function F5647 O2 | C9143 / function F9143 / `callsite(psm-function-sha256-v1-ead3b8a7b01cdb404af6fff5bea7c2b295aa5742e87171461d0c4c15b8671650,op=2) && (true)` |
| field #3227 / immediate parent #3226 / function F3613 / G3614 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3228 / function F4270 / G4271 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13228: true) | function F4270 O2 -> function F3613 O2 | C4271 / function F4270 / `callsite(psm-function-sha256-v1-6d4cfae5e4446ccc75d6fca6b389221198a47ed83e2cd1e25e1e3a6f9a024bfe,op=2) && (true)` |
| field #3306 / immediate parent #3305 / function F3515 / G3516 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3307 / function F7178 / G7179 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13307: true) | function F7178 O2 -> function F3515 O2 | C7179 / function F7178 / `callsite(psm-function-sha256-v1-b79a09ca60b64d1c0234302f4270363975938849d563801dfb4dad0769498ffe,op=2) && (true)` |
| field #3385 / immediate parent #3384 / function F8439 / G8440 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3386 / function F9954 / G9955 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13386: true) | function F9954 O2 -> function F8439 O2 | C9954 / function F9954 / `callsite(psm-function-sha256-v1-fefa422c9694e667e4337598d690ac523672dea5ff6fdf1aeeda0a62b4ce29b9,op=2) && (true)` |
| field #3463 / immediate parent #3462 / function F1025 / G1026 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3464 / function F6081 / G6082 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13464: true) | function F6081 O2 -> function F1025 O2 | C6082 / function F6081 / `callsite(psm-function-sha256-v1-9bbbb664fda9876371d101b773f6daf5e9cf9d98272976937017fb2e84e3fc7c,op=2) && (true)` |
| field #3542 / immediate parent #3541 / function F9973 / G9974 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3543 / function F2441 / G2442 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13543: true) | function F2441 O2 -> function F9973 O2 | C2442 / function F2441 / `callsite(psm-function-sha256-v1-40349d2283882b1569d15fc10f7c97a8724329eb69ee117235129d102b9a832f,op=2) && (true)` |
| field #3621 / immediate parent #3620 / function F9871 / G9872 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3622 / function F8264 / G8265 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13622: true) | function F8264 O2 -> function F9871 O2 | C8265 / function F8264 / `callsite(psm-function-sha256-v1-d3fed9a664876352a38b13c4228e843342067b95ef85d9d6dc7c57f51ed18f82,op=2) && (true)` |
| field #3700 / immediate parent #3699 / function F6090 / G6091 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3701 / function F8861 / G8862 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13701: true) | function F8861 O2 -> function F6090 O2 | C8861 / function F8861 / `callsite(psm-function-sha256-v1-e38f9d6ca47a847baef6ae469aed5f303fb3e637e1e191d6d3793ddaf9c5c064,op=2) && (true)` |
| field #3778 / immediate parent #3777 / function F1330 / G1331 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3779 / function F3375 / G3376 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13779: true) | function F3375 O2 -> function F1330 O2 | C3376 / function F3375 / `callsite(psm-function-sha256-v1-5647d4e54008e29e720d12cd00743d862e59e5b29f780a6dc4acde82dab58619,op=2) && (true)` |
| field #3857 / immediate parent #3856 / function F4931 / G4932 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3858 / function F1766 / G1767 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13858: true) | function F1766 O2 -> function F4931 O2 | C1767 / function F1766 / `callsite(psm-function-sha256-v1-2e33151accfbd8a10cb4e63aa0fefc4c77218ba265f696760447b73e8c37a964,op=2) && (true)` |
| field #3936 / immediate parent #3935 / function F3434 / G3435 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #3937 / function F2526 / G2527 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13937: true) | function F2526 O2 -> function F3434 O2 | C2527 / function F2526 / `callsite(psm-function-sha256-v1-41e7ac5a4878ba9928e066325c0bfeb15d822a3082c31dc4e5f6d48110fce0eb,op=2) && (true)` |
| field #4014 / immediate parent #4013 / function F1672 / G1673 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4015 / function F4265 / G4266 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14015: true) | function F4265 O2 -> function F1672 O2 | C4266 / function F4265 / `callsite(psm-function-sha256-v1-6d3a7af094bed022732119a29a1fabd88ea6f92ba1b13e11606c35c701b3ca14,op=2) && (true)` |
| field #4093 / immediate parent #4092 / function F2962 / G2963 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4094 / function F9717 / G9718 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14094: true) | function F9717 O2 -> function F2962 O2 | C9717 / function F9717 / `callsite(psm-function-sha256-v1-f88f5df2cd3a2ebc7daaff9f772a6b2ff198955c891baffb95fe54a5255d1daf,op=2) && (true)` |
| field #4172 / immediate parent #4171 / function F8154 / G8155 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4173 / function F1486 / G1487 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14173: true) | function F1486 O2 -> function F8154 O2 | C1487 / function F1486 / `callsite(psm-function-sha256-v1-27acbf0a47d32c379003876a26c6044b1aa9c18bf2c5fb5a5263d05896783b92,op=2) && (true)` |
| field #4251 / immediate parent #4250 / function F9533 / G9534 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4252 / function F878 / G879 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14252: true) | function F878 O2 -> function F9533 O2 | C879 / function F878 / `callsite(psm-function-sha256-v1-17a1ab8fefd5283305b56692ca3755eaac65e249b8a93b90305102a64f92829e,op=2) && (true)` |
| field #4329 / immediate parent #4328 / function F2576 / G2577 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4330 / function F3641 / G3642 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14330: true) | function F3641 O2 -> function F2576 O2 | C3642 / function F3641 / `callsite(psm-function-sha256-v1-5d20ca4a8ca97275e1b53d7babc55f376c2024eb725a88ef1138d8e86cf6d0b6,op=2) && (true)` |
| field #4408 / immediate parent #4407 / function F5583 / G5584 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4409 / function F2199 / G2200 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14409: true) | function F2199 O2 -> function F5583 O2 | C2200 / function F2199 / `callsite(psm-function-sha256-v1-39a519deb6f4a32ee0343b50df371d178c2111d23c22395dd0813af619aa14ac,op=2) && (true)` |
| field #4487 / immediate parent #4486 / function F1441 / G1442 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4488 / function F1048 / G1049 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14488: true) | function F1048 O2 -> function F1441 O2 | C1049 / function F1048 / `callsite(psm-function-sha256-v1-1c038e6502f28f6928438f25ed1fc2a28d501be9248354e8214acdecb78e2993,op=2) && (true)` |
| field #4566 / immediate parent #4565 / function F8958 / G8959 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4567 / function F5625 / G5626 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14567: true) | function F5625 O2 -> function F8958 O2 | C5626 / function F5625 / `callsite(psm-function-sha256-v1-900afc8ad5f551b284ec70dd3c484aa23c8507f8fbd03b675b1943bb7e17190b,op=2) && (true)` |
| field #4644 / immediate parent #4643 / function F8927 / G8928 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4645 / function F4244 / G4245 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14645: true) | function F4244 O2 -> function F8927 O2 | C4245 / function F4244 / `callsite(psm-function-sha256-v1-6c9ddbd7d131f04ebdbe7e091ccfd6f585541e6e30ff2c7d62850160399ea439,op=2) && (true)` |
| field #4723 / immediate parent #4722 / function F9860 / G9861 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4724 / function F9063 / G9064 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14724: true) | function F9063 O2 -> function F9860 O2 | C9063 / function F9063 / `callsite(psm-function-sha256-v1-e8981eb0fdd6f132140043282f7a0da57908f4517b070fbb2da1e4c2cb7f6df8,op=2) && (true)` |
| field #4802 / immediate parent #4801 / function F6547 / G6548 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4803 / function F5137 / G5138 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14803: true) | function F5137 O2 -> function F6547 O2 | C5138 / function F5137 / `callsite(psm-function-sha256-v1-83a4defaf257dec81b24a196ba76a69ad824524eb8da0aa4de0b16e47cde8e95,op=2) && (true)` |
| field #4880 / immediate parent #4879 / function F3830 / G3831 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4881 / function F8366 / G8367 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14881: true) | function F8366 O2 -> function F3830 O2 | C8367 / function F8366 / `callsite(psm-function-sha256-v1-d6c5ac735d5990cae06b71bad7ce1bd6c8c4f42992e82bc1045830f07467a3e8,op=2) && (true)` |
| field #4959 / immediate parent #4958 / function F2310 / G2311 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #4960 / function F3525 / G3526 +0x10 / 4 bytes (delta +0x0, may; constant address; context C14960: true) | function F3525 O2 -> function F2310 O2 | C3526 / function F3525 / `callsite(psm-function-sha256-v1-59fcb4afd1a96cd809ab6bd17c51ae82d3d6cec1e160d0029522f7f3d5afa5f7,op=2) && (true)` |
| field #5038 / immediate parent #5037 / function F810 / G811 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5039 / function F3668 / G3669 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15039: true) | function F3668 O2 -> function F810 O2 | C3669 / function F3668 / `callsite(psm-function-sha256-v1-5de4ecd5e7b8ac0c90d652e7662c7e0e6df8adde8d4e7d731d01fe5f0c48bc26,op=2) && (true)` |
| field #5117 / immediate parent #5116 / function F5020 / G5021 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5118 / function F8808 / G8809 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15118: true) | function F8808 O2 -> function F5020 O2 | C8808 / function F8808 / `callsite(psm-function-sha256-v1-e21b1c95089843883780ce6d8824c22e0482ca6d798cd39b013fd38307830912,op=2) && (true)` |
| field #5195 / immediate parent #5194 / function F7955 / G7956 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5196 / function F8955 / G8956 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15196: true) | function F8955 O2 -> function F7955 O2 | C8955 / function F8955 / `callsite(psm-function-sha256-v1-e5c628d4c2bf54702fc67d5209fbb6ffe5431eb38ef745bdebfb6642c425ef29,op=2) && (true)` |
| field #5274 / immediate parent #5273 / function F419 / G420 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5275 / function F6405 / G6406 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15275: true) | function F6405 O2 -> function F419 O2 | C6406 / function F6405 / `callsite(psm-function-sha256-v1-a402b6aad5f3e48bc0adb05b77cabc10726ef877630ee1ce045a4023e8a177e4,op=2) && (true)` |
| field #5353 / immediate parent #5352 / function F4825 / G4826 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5354 / function F6774 / G6775 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15354: true) | function F6774 O2 -> function F4825 O2 | C6775 / function F6774 / `callsite(psm-function-sha256-v1-acf4491ad52d9a5addaf7ffe9d4910ae6bde3fa9a9b558bf28001be3629cb31b,op=2) && (true)` |
| field #5431 / immediate parent #5430 / function F52 / G53 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5432 / function F931 / G932 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15432: true) | function F931 O2 -> function F52 O2 | C932 / function F931 / `callsite(psm-function-sha256-v1-191ef315445fb1933211294fef8ea347f335cdbb24e53ead16970c4a048a806a,op=2) && (true)` |
| field #5510 / immediate parent #5509 / function F9523 / G9524 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5511 / function F3389 / G3390 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15511: true) | function F3389 O2 -> function F9523 O2 | C3390 / function F3389 / `callsite(psm-function-sha256-v1-569ac419256060c849cb18267b383e4efe7cbdbb6f522b1d1d83bea75071fe30,op=2) && (true)` |
| field #5589 / immediate parent #5588 / function F1510 / G1511 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5590 / function F4426 / G4427 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15590: true) | function F4426 O2 -> function F1510 O2 | C4427 / function F4426 / `callsite(psm-function-sha256-v1-71061a8cac9d602b7510dcdb4c9c6419dc1bdb4add6b4677ae826424a3b1b3e5,op=2) && (true)` |
| field #5668 / immediate parent #5667 / function F7522 / G7523 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5669 / function F8938 / G8939 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15669: true) | function F8938 O2 -> function F7522 O2 | C8938 / function F8938 / `callsite(psm-function-sha256-v1-e544b08aed452e3bbb986ae2a32c449eb0b24b792d286dfc104c71f9b6cf8817,op=2) && (true)` |
| field #5746 / immediate parent #5745 / function F3188 / G3189 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5747 / function F3905 / G3906 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15747: true) | function F3905 O2 -> function F3188 O2 | C3906 / function F3905 / `callsite(psm-function-sha256-v1-63dcb20a9a7b2aa2f3173499f92371c36d957044a87a8254b87ec18e81ad3a60,op=2) && (true)` |
| field #5825 / immediate parent #5824 / function F6261 / G6262 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5826 / function F6305 / G6306 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15826: true) | function F6305 O2 -> function F6261 O2 | C6306 / function F6305 / `callsite(psm-function-sha256-v1-a1787bcac0a47554ff3ae19f2ea7b8abeda383c65112efac224d6bc017774b9d,op=2) && (true)` |
| field #5904 / immediate parent #5903 / function F9632 / G9633 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5905 / function F649 / G650 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15905: true) | function F649 O2 -> function F9632 O2 | C650 / function F649 / `callsite(psm-function-sha256-v1-10aa689afd5dfdf72d6bede9b78d900b37404cca568418d9f16a7f4fb930d9f2,op=2) && (true)` |
| field #5983 / immediate parent #5982 / function F435 / G436 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #5984 / function F5320 / G5321 +0x10 / 4 bytes (delta +0x0, may; constant address; context C15984: true) | function F5320 O2 -> function F435 O2 | C5321 / function F5320 / `callsite(psm-function-sha256-v1-884383aa05f435855e4320252a6c91a30ade88209c00d4df52b1e052651a2dd1,op=2) && (true)` |
| field #6061 / immediate parent #6060 / function F2412 / G2413 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6062 / function F8041 / G8042 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16062: true) | function F8041 O2 -> function F2412 O2 | C8042 / function F8041 / `callsite(psm-function-sha256-v1-ce3f551a3f497a67625971b2da509ad44f4c66510487d77efd20248cdee95f39,op=2) && (true)` |
| field #6140 / immediate parent #6139 / function F836 / G837 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6141 / function F6098 / G6099 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16141: true) | function F6098 O2 -> function F836 O2 | C6099 / function F6098 / `callsite(psm-function-sha256-v1-9c1f84323032d4b36c03462daf9a04ede13c1f48ea1a7ccf1d947ea841353b06,op=2) && (true)` |
| field #6219 / immediate parent #6218 / function F4733 / G4734 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6220 / function F9656 / G9657 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16220: true) | function F9656 O2 -> function F4733 O2 | C9656 / function F9656 / `callsite(psm-function-sha256-v1-f77e09e579a6619cdbf3d1b29e35cba2cdaa339230e6f97fac4850926f3e86f1,op=2) && (true)` |
| field #6297 / immediate parent #6296 / function F1850 / G1851 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6298 / function F6541 / G6542 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16298: true) | function F6541 O2 -> function F1850 O2 | C6542 / function F6541 / `callsite(psm-function-sha256-v1-a7616efe767ef95ceb1576189ce095fc93aa00dc1a1aa87374385aea6276dd32,op=2) && (true)` |
| field #6376 / immediate parent #6375 / function F1187 / G1188 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6377 / function F9303 / G9304 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16377: true) | function F9303 O2 -> function F1187 O2 | C9303 / function F9303 / `callsite(psm-function-sha256-v1-eef1d0aa9492b01b556c5e6f5e6e22b9dc92f3877efc44ed2a9ad25c50b74584,op=2) && (true)` |
| field #6455 / immediate parent #6454 / function F9481 / G9482 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6456 / function F7110 / G7111 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16456: true) | function F7110 O2 -> function F9481 O2 | C7111 / function F7110 / `callsite(psm-function-sha256-v1-b5ce77227b4c269f1db599047e9751fe0c39ad743b8da1d5b562bcddce430261,op=2) && (true)` |
| field #6534 / immediate parent #6533 / function F575 / G576 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6535 / function F7872 / G7873 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16535: true) | function F7872 O2 -> function F575 O2 | C7873 / function F7872 / `callsite(psm-function-sha256-v1-c9a3f07a61045741ae7235b80c806d1ac55e2c2bee685f48ff0dfc2317631987,op=2) && (true)` |
| field #6612 / immediate parent #6611 / function F1652 / G1653 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6613 / function F9396 / G9397 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16613: true) | function F9396 O2 -> function F1652 O2 | C9396 / function F9396 / `callsite(psm-function-sha256-v1-f15b37031ef8708ef64f5e317104cdd952707472885cc52b1ae8e824502c4d42,op=2) && (true)` |
| field #6691 / immediate parent #6690 / function F7909 / G7910 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6692 / function F4412 / G4413 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16692: true) | function F4412 O2 -> function F7909 O2 | C4413 / function F4412 / `callsite(psm-function-sha256-v1-709d2aad336119cbbc418a91b08e52247c1a3efb489f4ff9e5153ae4e6785b5b,op=2) && (true)` |
| field #6770 / immediate parent #6769 / function F8020 / G8021 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6771 / function F5091 / G5092 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16771: true) | function F5091 O2 -> function F8020 O2 | C5092 / function F5091 / `callsite(psm-function-sha256-v1-829afad57db71ce6fc6e68c4aafab7a490bd567a7653f0340a7ca8a51d578bba,op=2) && (true)` |
| field #6849 / immediate parent #6848 / function F3144 / G3145 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6850 / function F9838 / G9839 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16850: true) | function F9838 O2 -> function F3144 O2 | C9838 / function F9838 / `callsite(psm-function-sha256-v1-fb9094ef7b51c67afa2fd94a8bca20ba1476ade4a843f915547def3f7eb9d634,op=2) && (true)` |
| field #6927 / immediate parent #6926 / function F8939 / G8940 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #6928 / function F5232 / G5233 +0x10 / 4 bytes (delta +0x0, may; constant address; context C16928: true) | function F5232 O2 -> function F8939 O2 | C5233 / function F5232 / `callsite(psm-function-sha256-v1-859baf7df35e540248d81648f42235d42b0ea45029c6e244c1b459330dc241ff,op=2) && (true)` |
| field #7006 / immediate parent #7005 / function F8258 / G8259 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7007 / function F5025 / G5026 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17007: true) | function F5025 O2 -> function F8258 O2 | C5026 / function F5025 / `callsite(psm-function-sha256-v1-814a774e544e774eb1742efe715dc1d10d8d754614fe956d76fe49b68fa5283b,op=2) && (true)` |
| field #7085 / immediate parent #7084 / function F4038 / G4039 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7086 / function F4420 / G4421 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17086: true) | function F4420 O2 -> function F4038 O2 | C4421 / function F4420 / `callsite(psm-function-sha256-v1-70def2a4b541b59c1b32c9383c5ffc3a0f755c97c4d0a5e7e7fb9c14c4269d68,op=2) && (true)` |
| field #7163 / immediate parent #7162 / function F5627 / G5628 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7164 / function F3794 / G3795 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17164: true) | function F3794 O2 -> function F5627 O2 | C3795 / function F3794 / `callsite(psm-function-sha256-v1-611bfdd665de6113a2aff8abcc13e6813a591576fb11b3073622becbd12a2ecd,op=2) && (true)` |
| field #7242 / immediate parent #7241 / function F9971 / G9972 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7243 / function F985 / G986 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17243: true) | function F985 O2 -> function F9971 O2 | C986 / function F985 / `callsite(psm-function-sha256-v1-1a942fef2bdcefdf24a21d2ad2f054dcb7b24e386a0c487f8d55ebc8a10e4ef6,op=2) && (true)` |
| field #7321 / immediate parent #7320 / function F8602 / G8603 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7322 / function F9577 / G9578 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17322: true) | function F9577 O2 -> function F8602 O2 | C9577 / function F9577 / `callsite(psm-function-sha256-v1-f5a5c87a4c95f6c9dd25823fd90d9a0fd5224c7f5ffe1224fc6a4446e0f12363,op=2) && (true)` |
| field #7400 / immediate parent #7399 / function F8037 / G8038 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7401 / function F7124 / G7125 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17401: true) | function F7124 O2 -> function F8037 O2 | C7125 / function F7124 / `callsite(psm-function-sha256-v1-b62ec36e3227916504536e252fb791c86ad5e2a15618e5bb0314cf64eb417a0f,op=2) && (true)` |
| field #7478 / immediate parent #7477 / function F4402 / G4403 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7479 / function F963 / G964 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17479: true) | function F963 O2 -> function F4402 O2 | C964 / function F963 / `callsite(psm-function-sha256-v1-19c606ab67bdd1c35da88e60be1149a582764d56dc1088bf7c745a1577ba2ef0,op=2) && (true)` |
| field #7557 / immediate parent #7556 / function F6628 / G6629 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7558 / function F7727 / G7728 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17558: true) | function F7727 O2 -> function F6628 O2 | C7728 / function F7727 / `callsite(psm-function-sha256-v1-c5d11b6cf3c23093b764058744e5a2ec3b1ce4e0ea33715e9ff725175a43d3e9,op=2) && (true)` |
| field #7636 / immediate parent #7635 / function F5886 / G5887 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7637 / function F9551 / G9552 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17637: true) | function F9551 O2 -> function F5886 O2 | C9551 / function F9551 / `callsite(psm-function-sha256-v1-f4fc2e923812610a59e469f115b31c68ed9b39b42494f872932c00fec0500f47,op=2) && (true)` |
| field #7714 / immediate parent #7713 / function F3360 / G3361 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7715 / function F2782 / G2783 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17715: true) | function F2782 O2 -> function F3360 O2 | C2783 / function F2782 / `callsite(psm-function-sha256-v1-47e070e2d34a89044882bdda0cfe06dec5756e5263d265f4b8e2b77e6fffee26,op=2) && (true)` |
| field #7793 / immediate parent #7792 / function F5334 / G5335 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7794 / function F1114 / G1115 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17794: true) | function F1114 O2 -> function F5334 O2 | C1115 / function F1114 / `callsite(psm-function-sha256-v1-1d84d1bec5d4d6b176e55e2bae10e99ab5429335aa5e1fd5a0f18a7aa2f984b1,op=2) && (true)` |
| field #7872 / immediate parent #7871 / function F8965 / G8966 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7873 / function F5767 / G5768 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17873: true) | function F5767 O2 -> function F8965 O2 | C5768 / function F5767 / `callsite(psm-function-sha256-v1-93adf44027648aa96ce43f8ceb23e6021f26d0b65c8af4245651a657931b5036,op=2) && (true)` |
| field #7951 / immediate parent #7950 / function F9340 / G9341 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #7952 / function F4050 / G4051 +0x10 / 4 bytes (delta +0x0, may; constant address; context C17952: true) | function F4050 O2 -> function F9340 O2 | C4051 / function F4050 / `callsite(psm-function-sha256-v1-67d44bfbd27596fcb881be88737d2c6479d6562efe013b191ad903e392c7a045,op=2) && (true)` |
| field #8029 / immediate parent #8028 / function F2339 / G2340 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8030 / function F1159 / G1160 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18030: true) | function F1159 O2 -> function F2339 O2 | C1160 / function F1159 / `callsite(psm-function-sha256-v1-1ebe125efa68c2459626c77f0602ae0bd30f944c5724002098afda3a0d93883a,op=2) && (true)` |
| field #8108 / immediate parent #8107 / function F7996 / G7997 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8109 / function F1879 / G1880 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18109: true) | function F1879 O2 -> function F7996 O2 | C1880 / function F1879 / `callsite(psm-function-sha256-v1-3113b12632df6a0ecc8ceb1e0aaea9b9a94ca368a5c9683aff2d5bd972f507e0,op=2) && (true)` |
| field #8187 / immediate parent #8186 / function F1484 / G1485 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8188 / function F1030 / G1031 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18188: true) | function F1030 O2 -> function F1484 O2 | C1031 / function F1030 / `callsite(psm-function-sha256-v1-1ba75416b5001e56f3eb0540b45e9943ec70fc01eb283d8fb15aaf26a20b3eb2,op=2) && (true)` |
| field #8266 / immediate parent #8265 / function F7944 / G7945 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8267 / function F1300 / G1301 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18267: true) | function F1300 O2 -> function F7944 O2 | C1301 / function F1300 / `callsite(psm-function-sha256-v1-22b77749dd938348a50fd896ab61c7446ae2c6e8bdb2c41d55901b7bc667371d,op=2) && (true)` |
| field #8344 / immediate parent #8343 / function F6503 / G6504 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8345 / function F8699 / G8700 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18345: true) | function F8699 O2 -> function F6503 O2 | C8700 / function F8699 / `callsite(psm-function-sha256-v1-df5dcf9ba2d6a688ea1f762bc73b1048eaf967b4bbf706c22ff874462c14c120,op=2) && (true)` |
| field #8423 / immediate parent #8422 / function F7258 / G7259 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8424 / function F5316 / G5317 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18424: true) | function F5316 O2 -> function F7258 O2 | C5317 / function F5316 / `callsite(psm-function-sha256-v1-881f0f17850785062f600c05d3f8f26e097ae12047de7484dd0751a6ddf0bb7d,op=2) && (true)` |
| field #8502 / immediate parent #8501 / function F8211 / G8212 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8503 / function F4821 / G4822 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18503: true) | function F4821 O2 -> function F8211 O2 | C4822 / function F4821 / `callsite(psm-function-sha256-v1-7bc61bdb87ce3cd9361c7574dcb9eeb4514745f56df08ba94d3c398070ed4b54,op=2) && (true)` |
| field #8580 / immediate parent #8579 / function F8288 / G8289 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8581 / function F1891 / G1892 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18581: true) | function F1891 O2 -> function F8288 O2 | C1892 / function F1891 / `callsite(psm-function-sha256-v1-315725392834bf7a45721e8b437c919156a59bd1adce80a68c4f532817268dab,op=2) && (true)` |
| field #8659 / immediate parent #8658 / function F6793 / G6794 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8660 / function F2637 / G2638 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18660: true) | function F2637 O2 -> function F6793 O2 | C2638 / function F2637 / `callsite(psm-function-sha256-v1-44aada9b114e01fad3004e687746c80b5364458324a4b537c4277ad3dee4d021,op=2) && (true)` |
| field #8738 / immediate parent #8737 / function F4348 / G4349 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8739 / function F5981 / G5982 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18739: true) | function F5981 O2 -> function F4348 O2 | C5982 / function F5981 / `callsite(psm-function-sha256-v1-9931e276ba40c63dad1cb7d4ce50071a2033a6d3329a64adeb82deae241d0f4d,op=2) && (true)` |
| field #8817 / immediate parent #8816 / function F354 / G355 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8818 / function F7665 / G7666 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18818: true) | function F7665 O2 -> function F354 O2 | C7666 / function F7665 / `callsite(psm-function-sha256-v1-c3ef421ec36d1e1a91000d16613321180f85bdaf53b123462e39c4893c06a592,op=2) && (true)` |
| field #8895 / immediate parent #8894 / function F7906 / G7907 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8896 / function F6864 / G6865 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18896: true) | function F6864 O2 -> function F7906 O2 | C6865 / function F6864 / `callsite(psm-function-sha256-v1-af33afabbb8eb2399b48968562895fef9ddd1a70aa012713d0b39ae827059582,op=2) && (true)` |
| field #8974 / immediate parent #8973 / function F1050 / G1051 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #8975 / function F8542 / G8543 +0x10 / 4 bytes (delta +0x0, may; constant address; context C18975: true) | function F8542 O2 -> function F1050 O2 | C8543 / function F8542 / `callsite(psm-function-sha256-v1-db821147e6eeff4d9e120a5108d1fcc58824a85ac12597844f2633f01dc01822,op=2) && (true)` |
| field #9053 / immediate parent #9052 / function F5130 / G5131 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9054 / function F1314 / G1315 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19054: true) | function F1314 O2 -> function F5130 O2 | C1315 / function F1314 / `callsite(psm-function-sha256-v1-22fd5b9cf22ae589a3d2a5d0abe5d84a018aedd539383576da1dd973840965bc,op=2) && (true)` |
| field #9132 / immediate parent #9131 / function F3189 / G3190 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9133 / function F4046 / G4047 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19133: true) | function F4046 O2 -> function F3189 O2 | C4047 / function F4046 / `callsite(psm-function-sha256-v1-67c3b4dd5d9d3322f582ab6431b821b0d8692684f8be9b26ad9b58dec08bd3dd,op=2) && (true)` |
| field #9210 / immediate parent #9209 / function F6509 / G6510 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9211 / function F4571 / G4572 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19211: true) | function F4571 O2 -> function F6509 O2 | C4572 / function F4571 / `callsite(psm-function-sha256-v1-74bd036fd07e74a9c67c50ab76f4c62267c6a73d1bd1e51f2eae6c58a6ad3d11,op=2) && (true)` |
| field #9289 / immediate parent #9288 / function F3648 / G3649 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9290 / function F5686 / G5687 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19290: true) | function F5686 O2 -> function F3648 O2 | C5687 / function F5686 / `callsite(psm-function-sha256-v1-91826aa2d5fa5914ae33a6e8ec50d64329b62ea1af480479f6490dc55eeb95cb,op=2) && (true)` |
| field #9368 / immediate parent #9367 / function F283 / G284 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9369 / function F8244 / G8245 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19369: true) | function F8244 O2 -> function F283 O2 | C8245 / function F8244 / `callsite(psm-function-sha256-v1-d370b9dc6f88846a6b7dfac1ff4b39523b4d60e15c31ba67df3a3a7ae309a19b,op=2) && (true)` |
| field #9446 / immediate parent #9445 / function F5634 / G5635 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9447 / function F4657 / G4658 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19447: true) | function F4657 O2 -> function F5634 O2 | C4658 / function F4657 / `callsite(psm-function-sha256-v1-7713151b4b4f3607d5fe68c47638015f1ae232688e6cdc8308ef854f66cebc20,op=2) && (true)` |
| field #9525 / immediate parent #9524 / function F1707 / G1708 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9526 / function F9134 / G9135 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19526: true) | function F9134 O2 -> function F1707 O2 | C9134 / function F9134 / `callsite(psm-function-sha256-v1-ea89ef57523d631b3a9687db64257859f703aee81b6c86568c08dd3e2fa4a39c,op=2) && (true)` |
| field #9604 / immediate parent #9603 / function F9111 / G9112 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9605 / function F6945 / G6946 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19605: true) | function F6945 O2 -> function F9111 O2 | C6946 / function F6945 / `callsite(psm-function-sha256-v1-b1245379ace6c33dafbfb646fee69f215d96c7035bdff65e43751f6f3c1e5bae,op=2) && (true)` |
| field #9683 / immediate parent #9682 / function F254 / G255 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9684 / function F4456 / G4457 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19684: true) | function F4456 O2 -> function F254 O2 | C4457 / function F4456 / `callsite(psm-function-sha256-v1-71e231f1a6dd75d47df392129a07f88507d85094076cfb3f1dede28d4b259e10,op=2) && (true)` |
| field #9761 / immediate parent #9760 / function F5445 / G5446 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9762 / function F9242 / G9243 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19762: true) | function F9242 O2 -> function F5445 O2 | C9242 / function F9242 / `callsite(psm-function-sha256-v1-ed388f773033fb5e743de545478e679aa07cbd4e05632760483da185104d310f,op=2) && (true)` |
| field #9840 / immediate parent #9839 / function F4429 / G4430 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9841 / function F3011 / G3012 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19841: true) | function F3011 O2 -> function F4429 O2 | C3012 / function F3011 / `callsite(psm-function-sha256-v1-4c8a8d098f073355e35b372e90b6ba9b9064aa5f7cf5ca44219f2e85447cc494,op=2) && (true)` |
| field #9919 / immediate parent #9918 / function F9212 / G9213 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9920 / function F486 / G487 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19920: true) | function F486 O2 -> function F9212 O2 | C487 / function F486 / `callsite(psm-function-sha256-v1-0c51708c623ba18e0b5b113e4781c07a3ff55fb9d655600e57a2d53a543f1588,op=2) && (true)` |
| field #9998 / immediate parent #9997 / function F3328 / G3329 +0x10 / 4 bytes / operation relay_9999 O2 / constant address / original guard C0 `true` | field #9999 / relay_0 / G2906 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19999: true) | relay_0 O2 -> function F3328 O2 | C2906 / relay_0 / `callsite(psm-function-sha256-v1-4a3a6d915269d8af25e423724907c09975264b295c6b8bdb8ba1370e89814c0c,op=2) && (true)` |

_Showing 128 evenly sampled rows out of 9999; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C157 | 0 | yes | F156 | O31630 | - | - | No typed atoms | - | - | - | - |
| C314 | 0 | yes | F313 | O69560 | - | - | No typed atoms | - | - | - | - |
| C472 | 0 | yes | F471 | O31280 | - | - | No typed atoms | - | - | - | - |
| C629 | 0 | yes | F628 | O42025 | - | - | No typed atoms | - | - | - | - |
| C787 | 0 | yes | F786 | O63645 | - | - | No typed atoms | - | - | - | - |
| C944 | 0 | yes | F943 | O25351 | - | - | No typed atoms | - | - | - | - |
| C1102 | 0 | yes | F1101 | O22089 | - | - | No typed atoms | - | - | - | - |
| C1259 | 0 | yes | F1258 | O1075 | - | - | No typed atoms | - | - | - | - |
| C1417 | 0 | yes | F1416 | O27542 | - | - | No typed atoms | - | - | - | - |
| C1574 | 0 | yes | F1573 | O29012 | - | - | No typed atoms | - | - | - | - |
| C1732 | 0 | yes | F1731 | O8733 | - | - | No typed atoms | - | - | - | - |
| C1889 | 0 | yes | F1888 | O11806 | - | - | No typed atoms | - | - | - | - |
| C2047 | 0 | yes | F2046 | O1929 | - | - | No typed atoms | - | - | - | - |
| C2204 | 0 | yes | F2203 | O8600 | - | - | No typed atoms | - | - | - | - |
| C2362 | 0 | yes | F2361 | O49277 | - | - | No typed atoms | - | - | - | - |
| C2519 | 0 | yes | F2518 | O28508 | - | - | No typed atoms | - | - | - | - |
| C2677 | 0 | yes | F2676 | O508 | - | - | No typed atoms | - | - | - | - |
| C2834 | 0 | yes | F2833 | O69399 | - | - | No typed atoms | - | - | - | - |
| C2991 | 0 | yes | F2990 | O15005 | - | - | No typed atoms | - | - | - | - |
| C3149 | 0 | yes | F3148 | O53512 | - | - | No typed atoms | - | - | - | - |
| C3306 | 0 | yes | F3305 | O24868 | - | - | No typed atoms | - | - | - | - |
| C3464 | 0 | yes | F3463 | O58818 | - | - | No typed atoms | - | - | - | - |
| C3621 | 0 | yes | F3620 | O34003 | - | - | No typed atoms | - | - | - | - |
| C3779 | 0 | yes | F3778 | O35312 | - | - | No typed atoms | - | - | - | - |
| C3936 | 0 | yes | F3935 | O52966 | - | - | No typed atoms | - | - | - | - |
| C4094 | 0 | yes | F4093 | O62553 | - | - | No typed atoms | - | - | - | - |
| C4251 | 0 | yes | F4250 | O24749 | - | - | No typed atoms | - | - | - | - |
| C4409 | 0 | yes | F4408 | O20514 | - | - | No typed atoms | - | - | - | - |
| C4566 | 0 | yes | F4565 | O69210 | - | - | No typed atoms | - | - | - | - |
| C4724 | 0 | yes | F4723 | O60631 | - | - | No typed atoms | - | - | - | - |
| C4881 | 0 | yes | F4880 | O66760 | - | - | No typed atoms | - | - | - | - |
| C5039 | 0 | yes | F5038 | O62462 | - | - | No typed atoms | - | - | - | - |
| C5196 | 0 | yes | F5195 | O7760 | - | - | No typed atoms | - | - | - | - |
| C5354 | 0 | yes | F5353 | O47121 | - | - | No typed atoms | - | - | - | - |
| C5511 | 0 | yes | F5510 | O16587 | - | - | No typed atoms | - | - | - | - |
| C5669 | 0 | yes | F5668 | O63316 | - | - | No typed atoms | - | - | - | - |
| C5826 | 0 | yes | F5825 | O49634 | - | - | No typed atoms | - | - | - | - |
| C5983 | 0 | yes | F5982 | O38588 | - | - | No typed atoms | - | - | - | - |
| C6141 | 0 | yes | F6140 | O32582 | - | - | No typed atoms | - | - | - | - |
| C6298 | 0 | yes | F6297 | O55010 | - | - | No typed atoms | - | - | - | - |
| C6456 | 0 | yes | F6455 | O9097 | - | - | No typed atoms | - | - | - | - |
| C6613 | 0 | yes | F6612 | O13045 | - | - | No typed atoms | - | - | - | - |
| C6771 | 0 | yes | F6770 | O16069 | - | - | No typed atoms | - | - | - | - |
| C6928 | 0 | yes | F6927 | O63337 | - | - | No typed atoms | - | - | - | - |
| C7086 | 0 | yes | F7085 | O17175 | - | - | No typed atoms | - | - | - | - |
| C7243 | 0 | yes | F7242 | O32309 | - | - | No typed atoms | - | - | - | - |
| C7401 | 0 | yes | F7400 | O39743 | - | - | No typed atoms | - | - | - | - |
| C7558 | 0 | yes | F7557 | O17826 | - | - | No typed atoms | - | - | - | - |
| C7716 | 0 | yes | F7715 | O53862 | - | - | No typed atoms | - | - | - | - |
| C7873 | 0 | yes | F7872 | O4029 | - | - | No typed atoms | - | - | - | - |
| C8031 | 0 | yes | F8030 | O34409 | - | - | No typed atoms | - | - | - | - |
| C8188 | 0 | yes | F8187 | O13024 | - | - | No typed atoms | - | - | - | - |
| C8346 | 0 | yes | F8345 | O40891 | - | - | No typed atoms | - | - | - | - |
| C8503 | 0 | yes | F8502 | O48150 | - | - | No typed atoms | - | - | - | - |
| C8660 | 0 | yes | F8659 | O31938 | - | - | No typed atoms | - | - | - | - |
| C8818 | 0 | yes | F8818 | O49228 | - | - | No typed atoms | - | - | - | - |
| C8975 | 0 | yes | F8975 | O28851 | - | - | No typed atoms | - | - | - | - |
| C9133 | 0 | yes | F9133 | O8929 | - | - | No typed atoms | - | - | - | - |
| C9290 | 0 | yes | F9290 | O36691 | - | - | No typed atoms | - | - | - | - |
| C9448 | 0 | yes | F9448 | O16146 | - | - | No typed atoms | - | - | - | - |
| C9605 | 0 | yes | F9605 | O37685 | - | - | No typed atoms | - | - | - | - |
| C9763 | 0 | yes | F9763 | O49053 | - | - | No typed atoms | - | - | - | - |
| C9920 | 0 | yes | F9920 | O33744 | - | - | No typed atoms | - | - | - | - |

_Showing 128 evenly sampled rows out of 20000; model counts and test assertions cover the complete result._

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10078 | C798 | function F797 / F797 | `callsite(psm-function-sha256-v1-1553a50ae2069de99ee79f75a74daa736af15d3a9b454f89e4184df9623e0db3,op=2) && (true)` |
| C10078 | C10077 | function-neutral | `projected F6551 AND(context#6552, context#10076)` |
| C10235 | C5845 | function F5844 / F5844 | `callsite(psm-function-sha256-v1-95c28b1aaac4198bda7f412c803c1fd3f19d9d8ac236d35c8ed8c3d4432ed8d6,op=2) && (true)` |
| C10235 | C10234 | function-neutral | `projected F6524 AND(context#6525, context#10233)` |
| C10393 | C8993 | function F8993 / F8993 | `callsite(psm-function-sha256-v1-e6a837458a9192438ce6c0d9ef0be92ed7e6d8e1cca9076fb1f25b6dbf05fa43,op=2) && (true)` |
| C10393 | C10392 | function-neutral | `projected F6542 AND(context#6543, context#10391)` |
| C10550 | C3277 | function F3276 / F3276 | `callsite(psm-function-sha256-v1-533f12cb344bd9bf0e8c1ec83f13c0792c1fc0c142bc2de00a90d81ec63ca010,op=2) && (true)` |
| C10550 | C10549 | function-neutral | `projected F7451 AND(context#7452, context#10548)` |
| C10708 | C9283 | function F9283 / F9283 | `callsite(psm-function-sha256-v1-ee40fb3842b22db790e0246954528d80e8fb431a361cc49b75d766c99a5836d8,op=2) && (true)` |
| C10708 | C10707 | function-neutral | `projected F8604 AND(context#8605, context#10706)` |
| C10865 | C8449 | function F8448 / F8448 | `callsite(psm-function-sha256-v1-d8e5c771baa2cd51077323772fd66b4dcab4e8a12ccb92670310cbab4e45412a,op=2) && (true)` |
| C10865 | C10864 | function-neutral | `projected F7663 AND(context#7664, context#10863)` |
| C11023 | C6008 | function F6007 / F6007 | `callsite(psm-function-sha256-v1-99c3d3c7a92feea9497e3c253c20bcbaa6c1e971b6a5596b3b317a77b7426d06,op=2) && (true)` |
| C11023 | C11022 | function-neutral | `projected F1978 AND(context#1979, context#11021)` |
| C11180 | C2583 | function F2582 / F2582 | `callsite(psm-function-sha256-v1-4358c09341dbf809ac0063007890a01be844ac43f2fff0fc232195fd2870f11f,op=2) && (true)` |
| C11180 | C11179 | function-neutral | `projected F200 AND(context#201, context#11178)` |
| C11338 | C9884 | function F9884 / F9884 | `callsite(psm-function-sha256-v1-fcfc7cae5bd469bdd7dd368e742059df3d1ce5ec6168daa858e14cbd260f11ad,op=2) && (true)` |
| C11338 | C11337 | function-neutral | `projected F6981 AND(context#6982, context#11336)` |
| C11495 | C2710 | function F2709 / F2709 | `callsite(psm-function-sha256-v1-4610ee1984bd937a85aa70ea39cead34a901820fe578dcec2769a8deb48f3b65,op=2) && (true)` |
| C11495 | C11494 | function-neutral | `projected F8363 AND(context#8364, context#11493)` |
| C11652 | C8298 | function F8297 / F8297 | `callsite(psm-function-sha256-v1-d4d965f3efb5322fa29709d3c6dd9578e1e0409dc598bded368b60915ab8f925,op=2) && (true)` |
| C11652 | C11651 | function-neutral | `projected F5372 AND(context#5373, context#11650)` |
| C11810 | C3021 | function F3020 / F3020 | `callsite(psm-function-sha256-v1-4cc85226e85012150b54b2f9f8c1d07751be4048e750825ef41752b6ef77b134,op=2) && (true)` |
| C11810 | C11809 | function-neutral | `projected F5389 AND(context#5390, context#11808)` |
| C11967 | C7498 | function F7497 / F7497 | `callsite(psm-function-sha256-v1-bfb5de919b2d48d81ecb0e6355cae69290f44549024df9d1a9974adc3f0291ad,op=2) && (true)` |
| C11967 | C11966 | function-neutral | `projected F5096 AND(context#5097, context#11965)` |
| C12125 | C658 | function F657 / F657 | `callsite(psm-function-sha256-v1-10cd922839e8c502c028948ad14dc64b01691ec17dfc02a6444d28df0c08fec0,op=2) && (true)` |
| C12125 | C12124 | function-neutral | `projected F7063 AND(context#7064, context#12123)` |
| C12282 | C8009 | function F8008 / F8008 | `callsite(psm-function-sha256-v1-cd29de4980206ba32f70a788a4e2812b5ead252ad2a03673d1b4f53c3b4ac56b,op=2) && (true)` |
| C12282 | C12281 | function-neutral | `projected F6247 AND(context#6248, context#12280)` |
| C12440 | C1830 | function F1829 / F1829 | `callsite(psm-function-sha256-v1-2fb6e36963e47acb729ed4f70acbc32e839928b8c51c61209302987a1036f22b,op=2) && (true)` |
| C12440 | C12439 | function-neutral | `projected F6390 AND(context#6391, context#12438)` |
| C12597 | C1148 | function F1147 / F1147 | `callsite(psm-function-sha256-v1-1e61628e74023ccc600912753ab814c814b94bae5107910fee30b7c8ec594ac3,op=2) && (true)` |
| C12597 | C12596 | function-neutral | `projected F9333 AND(context#9333, context#12595)` |
| C12755 | C8532 | function F8531 / F8531 | `callsite(psm-function-sha256-v1-db3a13861f13a27616a7bad70c77041350100f43d42c1065ddf59400733edfb7,op=2) && (true)` |
| C12755 | C12754 | function-neutral | `projected F3609 AND(context#3610, context#12753)` |
| C12912 | C3787 | function F3786 / F3786 | `callsite(psm-function-sha256-v1-60d7ef7b2e96d3bb281099651dc52a427f2214c17e3280d41345b47371178e40,op=2) && (true)` |
| C12912 | C12911 | function-neutral | `projected F4731 AND(context#4732, context#12910)` |
| C13070 | C3575 | function F3574 / F3574 | `callsite(psm-function-sha256-v1-5b5426b4af1fec65f33b819dae1a8d756d35e5724ccd15ca745702206df103e1,op=2) && (true)` |
| C13070 | C13069 | function-neutral | `projected F601 AND(context#602, context#13068)` |
| C13227 | C3614 | function F3613 / F3613 | `callsite(psm-function-sha256-v1-5c44e3638c374feff25976859324a44cdf57e4bd44830e9bd12927c72a8f88a6,op=2) && (true)` |
| C13227 | C13226 | function-neutral | `projected F3816 AND(context#3817, context#13225)` |
| C13385 | C8440 | function F8439 / F8439 | `callsite(psm-function-sha256-v1-d89b4cb35c69143ec42ea088ca20915f141ce347589d474c911907a9c0f3de33,op=2) && (true)` |
| C13385 | C13384 | function-neutral | `projected F4693 AND(context#4694, context#13383)` |
| C13542 | C9973 | function F9973 / F9973 | `callsite(psm-function-sha256-v1-ff94785468446eb0168f168b0aae398b339aa3e82dca88e918d2ba64781fd48b,op=2) && (true)` |
| C13542 | C13541 | function-neutral | `projected F7465 AND(context#7466, context#13540)` |
| C13700 | C6091 | function F6090 / F6090 | `callsite(psm-function-sha256-v1-9bf082caf5e3423cce26ec4912e4c7fe327325f73f0d757380426db31fa1fc1b,op=2) && (true)` |
| C13700 | C13699 | function-neutral | `projected F4553 AND(context#4554, context#13698)` |
| C13857 | C4932 | function F4931 / F4931 | `callsite(psm-function-sha256-v1-7e9f92274cc6c0ac9d24335ca4dc983698dd495e1b68a9975368510262307280,op=2) && (true)` |
| C13857 | C13856 | function-neutral | `projected F3499 AND(context#3500, context#13855)` |
| C14015 | C4266 | function F4265 / F4265 | `callsite(psm-function-sha256-v1-6d3a7af094bed022732119a29a1fabd88ea6f92ba1b13e11606c35c701b3ca14,op=2) && (true)` |
| C14015 | C14014 | function-neutral | `projected F1672 AND(context#1673, context#14013)` |
| C14172 | C8155 | function F8154 / F8154 | `callsite(psm-function-sha256-v1-d1482e56eebf2ac33981c4ce5b3bcf4725d83bc2fd5901bc0352d9b431832f09,op=2) && (true)` |
| C14172 | C14171 | function-neutral | `projected F8201 AND(context#8202, context#14170)` |
| C14329 | C2577 | function F2576 / F2576 | `callsite(psm-function-sha256-v1-43478970313028f54c70761804970ddea4dec9823402107502778e3a2ef383eb,op=2) && (true)` |
| C14329 | C14328 | function-neutral | `projected F793 AND(context#794, context#14327)` |
| C14487 | C1442 | function F1441 / F1441 | `callsite(psm-function-sha256-v1-269362917e75d9f1cb9640c7bfe0a31492c19c22824c2e164446fc60f49b3219,op=2) && (true)` |
| C14487 | C14486 | function-neutral | `projected F1521 AND(context#1522, context#14485)` |
| C14644 | C8927 | function F8927 / F8927 | `callsite(psm-function-sha256-v1-e503ef3dd21fe3e3d894f1ebc2b48317091a64e8ae56e0166a85f5c4972e7a4f,op=2) && (true)` |
| C14644 | C14643 | function-neutral | `projected F2220 AND(context#2221, context#14642)` |
| C14802 | C6548 | function F6547 / F6547 | `callsite(psm-function-sha256-v1-a7964057e99f85909852ff2d45b336982d2184eefd25a8ecfdd749b96d01f3af,op=2) && (true)` |
| C14802 | C14801 | function-neutral | `projected F2686 AND(context#2687, context#14800)` |
| C14959 | C2311 | function F2310 / F2310 | `callsite(psm-function-sha256-v1-3c99ec42a6d10c546f1c8f50f28a050a05d9086050433118fdab25d67b4efcd2,op=2) && (true)` |
| C14959 | C14958 | function-neutral | `projected F8286 AND(context#8287, context#14957)` |
| C15117 | C5021 | function F5020 / F5020 | `callsite(psm-function-sha256-v1-8124ea92225fbc1b99f49f06468339cb3c0dcde9210bc4f065dce763f3a57743,op=2) && (true)` |
| C15117 | C15116 | function-neutral | `projected F7425 AND(context#7426, context#15115)` |
| C15274 | C420 | function F419 / F419 | `callsite(psm-function-sha256-v1-0a88bc05af8591ecf44145631a2b1b3dc989304d54c046b06e6eb4395eb4bb7b,op=2) && (true)` |
| C15274 | C15273 | function-neutral | `projected F7279 AND(context#7280, context#15272)` |
| C15432 | C932 | function F931 / F931 | `callsite(psm-function-sha256-v1-191ef315445fb1933211294fef8ea347f335cdbb24e53ead16970c4a048a806a,op=2) && (true)` |
| C15432 | C15431 | function-neutral | `projected F52 AND(context#53, context#15430)` |
| C15589 | C1511 | function F1510 / F1510 | `callsite(psm-function-sha256-v1-2857226d2aebc1d9cd5468d6cec12177f1299a9fc7d49e0d21e08aa7431d7a5f,op=2) && (true)` |
| C15589 | C15588 | function-neutral | `projected F2791 AND(context#2792, context#15587)` |
| C15747 | C3906 | function F3905 / F3905 | `callsite(psm-function-sha256-v1-63dcb20a9a7b2aa2f3173499f92371c36d957044a87a8254b87ec18e81ad3a60,op=2) && (true)` |
| C15747 | C15746 | function-neutral | `projected F3188 AND(context#3189, context#15745)` |
| C15904 | C9632 | function F9632 / F9632 | `callsite(psm-function-sha256-v1-f7007e4840ba90017b4e1545a882733eb585a8b13a2b4d87c41511b817a97e9e,op=2) && (true)` |
| C15904 | C15903 | function-neutral | `projected F1384 AND(context#1385, context#15902)` |
| C16062 | C8042 | function F8041 / F8041 | `callsite(psm-function-sha256-v1-ce3f551a3f497a67625971b2da509ad44f4c66510487d77efd20248cdee95f39,op=2) && (true)` |
| C16062 | C16061 | function-neutral | `projected F2412 AND(context#2413, context#16060)` |
| C16219 | C4734 | function F4733 / F4733 | `callsite(psm-function-sha256-v1-791130cdfedbe70f4ea8b2891fead1ccbfec804e2e02ae412cf035784eef9e19,op=2) && (true)` |
| C16219 | C16218 | function-neutral | `projected F1769 AND(context#1770, context#16217)` |
| C16377 | C9303 | function F9303 / F9303 | `callsite(psm-function-sha256-v1-eef1d0aa9492b01b556c5e6f5e6e22b9dc92f3877efc44ed2a9ad25c50b74584,op=2) && (true)` |
| C16377 | C16376 | function-neutral | `projected F1187 AND(context#1188, context#16375)` |
| C16534 | C576 | function F575 / F575 | `callsite(psm-function-sha256-v1-0ea30d4f934c785206a16328a5fc0bd629b0e5cb9705559f7d4319cfe2a4badd,op=2) && (true)` |
| C16534 | C16533 | function-neutral | `projected F1905 AND(context#1906, context#16532)` |
| C16692 | C4413 | function F4412 / F4412 | `callsite(psm-function-sha256-v1-709d2aad336119cbbc418a91b08e52247c1a3efb489f4ff9e5153ae4e6785b5b,op=2) && (true)` |
| C16692 | C16691 | function-neutral | `projected F7909 AND(context#7910, context#16690)` |
| C16849 | C3145 | function F3144 / F3144 | `callsite(psm-function-sha256-v1-4f8112dcc8f6f0e4a44104ecf291c3b09af4e83aed5ef5d259ddea9ad643262b,op=2) && (true)` |
| C16849 | C16848 | function-neutral | `projected F6131 AND(context#6132, context#16847)` |
| C17007 | C5026 | function F5025 / F5025 | `callsite(psm-function-sha256-v1-814a774e544e774eb1742efe715dc1d10d8d754614fe956d76fe49b68fa5283b,op=2) && (true)` |
| C17007 | C17006 | function-neutral | `projected F8258 AND(context#8259, context#17005)` |
| C17164 | C3795 | function F3794 / F3794 | `callsite(psm-function-sha256-v1-611bfdd665de6113a2aff8abcc13e6813a591576fb11b3073622becbd12a2ecd,op=2) && (true)` |
| C17164 | C17163 | function-neutral | `projected F5627 AND(context#5628, context#17162)` |
| C17321 | C8603 | function F8602 / F8602 | `callsite(psm-function-sha256-v1-dd4aac31ea82ea98e049517b33efdd51dc051a6ebadafd936e83024aed175922,op=2) && (true)` |
| C17321 | C17320 | function-neutral | `projected F7401 AND(context#7402, context#17319)` |
| C17479 | C964 | function F963 / F963 | `callsite(psm-function-sha256-v1-19c606ab67bdd1c35da88e60be1149a582764d56dc1088bf7c745a1577ba2ef0,op=2) && (true)` |
| C17479 | C17478 | function-neutral | `projected F4402 AND(context#4403, context#17477)` |
| C17636 | C5887 | function F5886 / F5886 | `callsite(psm-function-sha256-v1-96b968f85b4682101f1d3d140350a0f5d1185570125ddd4c1d0f0a6aaf4bd6c0,op=2) && (true)` |
| C17636 | C17635 | function-neutral | `projected F94 AND(context#95, context#17634)` |
| C17794 | C1115 | function F1114 / F1114 | `callsite(psm-function-sha256-v1-1d84d1bec5d4d6b176e55e2bae10e99ab5429335aa5e1fd5a0f18a7aa2f984b1,op=2) && (true)` |
| C17794 | C17793 | function-neutral | `projected F5334 AND(context#5335, context#17792)` |
| C17951 | C9340 | function F9340 / F9340 | `callsite(psm-function-sha256-v1-eff120e5aa313bb74e20516fb149d82aa886334c98e156ff7e9996c0686d2b78,op=2) && (true)` |
| C17951 | C17950 | function-neutral | `projected F8570 AND(context#8571, context#17949)` |
| C18109 | C1880 | function F1879 / F1879 | `callsite(psm-function-sha256-v1-3113b12632df6a0ecc8ceb1e0aaea9b9a94ca368a5c9683aff2d5bd972f507e0,op=2) && (true)` |
| C18109 | C18108 | function-neutral | `projected F7996 AND(context#7997, context#18107)` |
| C18266 | C7945 | function F7944 / F7944 | `callsite(psm-function-sha256-v1-cba7e1d8b426b413c008d21c7963e9a343f109f56362d46a7de230888dab1b56,op=2) && (true)` |
| C18266 | C18265 | function-neutral | `projected F9670 AND(context#9670, context#18264)` |
| C18424 | C5317 | function F5316 / F5316 | `callsite(psm-function-sha256-v1-881f0f17850785062f600c05d3f8f26e097ae12047de7484dd0751a6ddf0bb7d,op=2) && (true)` |
| C18424 | C18423 | function-neutral | `projected F7258 AND(context#7259, context#18422)` |
| C18581 | C1892 | function F1891 / F1891 | `callsite(psm-function-sha256-v1-315725392834bf7a45721e8b437c919156a59bd1adce80a68c4f532817268dab,op=2) && (true)` |
| C18581 | C18580 | function-neutral | `projected F8288 AND(context#8289, context#18579)` |
| C18739 | C5982 | function F5981 / F5981 | `callsite(psm-function-sha256-v1-9931e276ba40c63dad1cb7d4ce50071a2033a6d3329a64adeb82deae241d0f4d,op=2) && (true)` |
| C18739 | C18738 | function-neutral | `projected F4348 AND(context#4349, context#18737)` |
| C18896 | C6865 | function F6864 / F6864 | `callsite(psm-function-sha256-v1-af33afabbb8eb2399b48968562895fef9ddd1a70aa012713d0b39ae827059582,op=2) && (true)` |
| C18896 | C18895 | function-neutral | `projected F7906 AND(context#7907, context#18894)` |
| C19054 | C1315 | function F1314 / F1314 | `callsite(psm-function-sha256-v1-22fd5b9cf22ae589a3d2a5d0abe5d84a018aedd539383576da1dd973840965bc,op=2) && (true)` |
| C19054 | C19053 | function-neutral | `projected F5130 AND(context#5131, context#19052)` |
| C19211 | C4572 | function F4571 / F4571 | `callsite(psm-function-sha256-v1-74bd036fd07e74a9c67c50ab76f4c62267c6a73d1bd1e51f2eae6c58a6ad3d11,op=2) && (true)` |
| C19211 | C19210 | function-neutral | `projected F6509 AND(context#6510, context#19209)` |
| C19369 | C8245 | function F8244 / F8244 | `callsite(psm-function-sha256-v1-d370b9dc6f88846a6b7dfac1ff4b39523b4d60e15c31ba67df3a3a7ae309a19b,op=2) && (true)` |
| C19369 | C19368 | function-neutral | `projected F283 AND(context#284, context#19367)` |
| C19526 | C9134 | function F9134 / F9134 | `callsite(psm-function-sha256-v1-ea89ef57523d631b3a9687db64257859f703aee81b6c86568c08dd3e2fa4a39c,op=2) && (true)` |
| C19526 | C19525 | function-neutral | `projected F1707 AND(context#1708, context#19524)` |
| C19684 | C4457 | function F4456 / F4456 | `callsite(psm-function-sha256-v1-71e231f1a6dd75d47df392129a07f88507d85094076cfb3f1dede28d4b259e10,op=2) && (true)` |
| C19684 | C19683 | function-neutral | `projected F254 AND(context#255, context#19682)` |
| C19841 | C3012 | function F3011 / F3011 | `callsite(psm-function-sha256-v1-4c8a8d098f073355e35b372e90b6ba9b9064aa5f7cf5ca44219f2e85447cc494,op=2) && (true)` |
| C19841 | C19840 | function-neutral | `projected F4429 AND(context#4430, context#19839)` |
| C19999 | C2906 | relay_0 / F2905 | `callsite(psm-function-sha256-v1-4a3a6d915269d8af25e423724907c09975264b295c6b8bdb8ba1370e89814c0c,op=2) && (true)` |
| C19999 | C19998 | function-neutral | `projected F3328 AND(context#3329, context#19997)` |

_Showing 128 evenly sampled rows out of 19998; model counts and test assertions cover the complete result._

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 128 evenly sampled relations out of 40005; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O263["F37 / V2"]
  O326["F46 / V2"]
  O1061["F151 / V2"]
  O1187["F169 / V2"]
  O1362["F194 / V2"]
  O1516["F216 / V2"]
  O1656["F236 / V2"]
  O2090["F298 / V2"]
  O2194["F313 / V1"]
  O2195["F313 / V2"]
  O2377["F339 / V2"]
  O2468["F352 / V2"]
  O3182["F454 / V2"]
  O3252["F464 / V2"]
  O3567["F509 / V2"]
  O3861["F551 / V2"]
  O4399["F628 / V1"]
  O4400["F628 / V2"]
  O4561["F651 / V2"]
  O4673["F667 / V2"]
  O5772["F824 / V2"]
  O6066["F866 / V2"]
  O6604["F943 / V1"]
  O6605["F943 / V2"]
  O6626["F946 / V2"]
  O6878["F982 / V2"]
  O7067["F1009 / V2"]
  O7354["F1050 / V2"]
  O7977["F1139 / V2"]
  O8271["F1181 / V2"]
  O8299["F1185 / V2"]
  O8607["F1229 / V2"]
  O8809["F1258 / V1"]
  O8810["F1258 / V2"]
  O8985["F1283 / V2"]
  O9027["F1289 / V2"]
  O9083["F1297 / V2"]
  O9678["F1382 / V2"]
  O10182["F1454 / V2"]
  O10476["F1496 / V2"]
  O10483["F1497 / V2"]
  O11014["F1573 / V1"]
  O11015["F1573 / V2"]
  O11288["F1612 / V2"]
  O11505["F1643 / V2"]
  O12086["F1726 / V2"]
  O12387["F1769 / V2"]
  O12576["F1796 / V2"]
  O12681["F1811 / V2"]
  O13219["F1888 / V1"]
  O13220["F1888 / V2"]
  O13493["F1927 / V2"]
  O14592["F2084 / V2"]
  O14886["F2126 / V2"]
  O15424["F2203 / V1"]
  O15425["F2203 / V2"]
  O15698["F2242 / V2"]
  O16223["F2317 / V2"]
  O16797["F2399 / V2"]
  O17091["F2441 / V2"]
  O17629["F2518 / V1"]
  O17630["F2518 / V2"]
  O17658["F2522 / V2"]
  O17903["F2557 / V2"]
  O17910["F2558 / V2"]
  O18344["F2620 / V2"]
  O18638["F2662 / V2"]
  O19002["F2714 / V2"]
  O19142["F2734 / V2"]
  O19296["F2756 / V2"]
  O19834["F2833 / V1"]
  O19835["F2833 / V2"]
  O20108["F2872 / V2"]
  O21207["F3029 / V2"]
  O21501["F3071 / V2"]
  O22039["F3148 / V1"]
  O22040["F3148 / V2"]
  O22145["F3163 / V2"]
  O22313["F3187 / V2"]
  O22495["F3213 / V2"]
  O23412["F3344 / V2"]
  O23664["F3380 / V2"]
  O23706["F3386 / V2"]
  O23860["F3408 / V2"]
  O24238["F3462 / V2"]
  O24244["F3463 / V1"]
  O24245["F3463 / V2"]
  O24518["F3502 / V2"]
  O25043["F3577 / V2"]
  O25421["F3631 / V2"]
  O25617["F3659 / V2"]
  O25785["F3683 / V2"]
  O25911["F3701 / V2"]
  O26449["F3778 / V1"]
  O26450["F3778 / V2"]
  O26723["F3817 / V2"]
  O27822["F3974 / V2"]
  O28116["F4016 / V2"]
  O28654["F4093 / V1"]
  O28655["F4093 / V2"]
  O28928["F4132 / V2"]
  O29313["F4187 / V2"]
  O29971["F4281 / V2"]
  O30027["F4289 / V2"]
  O30321["F4331 / V2"]
  O30859["F4408 / V1"]
  O30860["F4408 / V2"]
  O31133["F4447 / V2"]
  O32232["F4604 / V2"]
  O32463["F4637 / V2"]
  O32526["F4646 / V2"]
  O32799["F4685 / V2"]
  O33064["F4723 / V1"]
  O33065["F4723 / V2"]
  O33338["F4762 / V2"]
  O34171["F4881 / V2"]
  O34437["F4919 / V2"]
  O34731["F4961 / V2"]
  O35269["F5038 / V1"]
  O35270["F5038 / V2"]
  O35543["F5077 / V2"]
  O36278["F5182 / V2"]
  O36642["F5234 / V2"]
  O36936["F5276 / V2"]
  O37090["F5298 / V2"]
  O37153["F5307 / V2"]
  O37474["F5353 / V1"]
  O37475["F5353 / V2"]
  O37748["F5392 / V2"]
  O38469["F5495 / V2"]
  O38847["F5549 / V2"]
  O39141["F5591 / V2"]
  O39679["F5668 / V1"]
  O39680["F5668 / V2"]
  O39953["F5707 / V2"]
  O40464["F5780 / V2"]
  O41052["F5864 / V2"]
  O41346["F5906 / V2"]
  O41374["F5910 / V2"]
  O41381["F5911 / V2"]
  O41884["F5983 / V1"]
  O41885["F5983 / V2"]
  O41899["F5985 / V2"]
  O41997["F5999 / V2"]
  O42158["F6022 / V2"]
  O43222["F6174 / V2"]
  O43257["F6179 / V2"]
  O43551["F6221 / V2"]
  O44089["F6298 / V1"]
  O44090["F6298 / V2"]
  O44363["F6337 / V2"]
  O44692["F6384 / V2"]
  O45462["F6494 / V2"]
  O45525["F6503 / V2"]
  O45595["F6513 / V2"]
  O45756["F6536 / V2"]
  O46294["F6613 / V1"]
  O46295["F6613 / V2"]
  O46568["F6652 / V2"]
  O47331["F6761 / V2"]
  O47359["F6765 / V2"]
  O47667["F6809 / V2"]
  O47961["F6851 / V2"]
  O48402["F6914 / V2"]
  O48499["F6928 / V1"]
  O48500["F6928 / V2"]
  O48773["F6967 / V2"]
  O49095["F7013 / V2"]
  O49872["F7124 / V2"]
  O50166["F7166 / V2"]
  O50544["F7220 / V2"]
  O50704["F7243 / V1"]
  O50705["F7243 / V2"]
  O50978["F7282 / V2"]
  O51755["F7393 / V2"]
  O52007["F7429 / V2"]
  O52077["F7439 / V2"]
  O52294["F7470 / V2"]
  O52371["F7481 / V2"]
  O52909["F7558 / V1"]
  O52910["F7558 / V2"]
  O53071["F7581 / V2"]
  O53183["F7597 / V2"]
  O53351["F7621 / V2"]
  O53876["F7696 / V2"]
  O53890["F7698 / V2"]
  O53981["F7711 / V2"]
  O54282["F7754 / V2"]
  O54401["F7771 / V2"]
  O54464["F7780 / V2"]
  O54576["F7796 / V2"]
  O54982["F7854 / V2"]
  O55114["F7873 / V1"]
  O55115["F7873 / V2"]
  O55227["F7889 / V2"]
  O55388["F7912 / V2"]
  O56263["F8037 / V2"]
  O56487["F8069 / V2"]
  O56781["F8111 / V2"]
  O57319["F8188 / V1"]
  O57320["F8188 / V2"]
  O57593["F8227 / V2"]
  O58692["F8384 / V2"]
  O58986["F8426 / V2"]
  O59084["F8440 / V2"]
  O59524["F8503 / V1"]
  O59525["F8503 / V2"]
  O59630["F8518 / V2"]
  O59798["F8542 / V2"]
  O59854["F8550 / V2"]
  O60043["F8577 / V2"]
  O60897["F8699 / V2"]
  O61044["F8720 / V2"]
  O61114["F8730 / V1"]
  O61117["F8730 / V4"]
  O61181["F8739 / V2"]
  O61202["F8742 / V2"]
  O61342["F8762 / V2"]
  O61705["F8814 / V1"]
  O61706["F8814 / V2"]
  O61832["F8832 / V2"]
  O62014["F8858 / V2"]
  O62882["F8982 / V2"]
  O62959["F8993 / V2"]
  O63113["F9015 / V2"]
  O63407["F9057 / V2"]
  O63694["F9098 / V2"]
  O63799["F9113 / V2"]
  O63910["F9129 / V1"]
  O63911["F9129 / V2"]
  O64219["F9173 / V2"]
  O64436["F9204 / V2"]
  O65318["F9330 / V2"]
  O65381["F9339 / V2"]
  O65493["F9355 / V2"]
  O65612["F9372 / V2"]
  O65934["F9418 / V2"]
  O66115["F9444 / V1"]
  O66116["F9444 / V2"]
  O66424["F9488 / V2"]
  O66704["F9528 / V2"]
  O67061["F9579 / V2"]
  O67411["F9629 / V2"]
  O67523["F9645 / V2"]
  O67670["F9666 / V2"]
  O67817["F9687 / V2"]
  O67992["F9712 / V2"]
  O68320["F9759 / V1"]
  O68321["F9759 / V2"]
  O68629["F9803 / V2"]
  O69728["F9960 / V2"]
  O69819["F9973 / V2"]
  O69875["F9981 / V2"]
  O61117 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O61111| O61114
  O2195 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2191| O2194
  O4400 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4396| O4399
  O6605 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O6601| O6604
  O8810 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8806| O8809
  O11015 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11011| O11014
  O13220 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13216| O13219
  O15425 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O15421| O15424
  O17630 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O17626| O17629
  O19835 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O19831| O19834
  O22040 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O22036| O22039
  O24245 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24241| O24244
  O26450 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O26446| O26449
  O28655 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O28651| O28654
  O30860 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O30856| O30859
  O33065 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O33061| O33064
  O35270 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O35266| O35269
  O37475 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O37471| O37474
  O39680 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O39676| O39679
  O41885 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O41881| O41884
  O44090 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O44086| O44089
  O46295 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O46291| O46294
  O48500 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O48496| O48499
  O50705 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O50701| O50704
  O52910 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O52906| O52909
  O55115 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O55111| O55114
  O57320 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O57316| O57319
  O59525 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O59521| O59524
  O61706 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O61702| O61705
  O63911 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O63907| O63910
  O66116 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O66112| O66115
  O68321 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O68317| O68320
  O263 -.->|call argument / call argument transfer / 0..64 to 0..64 / c38 / boundary O260| O44692
  O1362 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c195 / boundary O1359| O43222
  O2468 -.->|call argument / call argument transfer / 0..64 to 0..64 / c353 / boundary O2465| O17658
  O3567 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c510 / boundary O3564| O32463
  O4673 -.->|call argument / call argument transfer / 0..64 to 0..64 / c668 / boundary O4670| O2090
  O5772 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c825 / boundary O5769| O29971
  O6878 -.->|call argument / call argument transfer / 0..64 to 0..64 / c983 / boundary O6875| O40464
  O7977 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1140 / boundary O7974| O9027
  O9083 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1298 / boundary O9080| O51755
  O10182 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1455 / boundary O10179| O326
  O11288 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1613 / boundary O11285| O3182
  O12387 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1770 / boundary O12384| O65493
  O13493 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1928 / boundary O13490| O22145
  O14592 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2085 / boundary O14589| O66704
  O15698 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2243 / boundary O15695| O25421
  O16797 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2400 / boundary O16794| O49095
  O17903 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2558 / boundary O17900| O54464
  O19002 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2715 / boundary O18999| O8299
  O20108 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2873 / boundary O20105| O24238
  O21207 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3030 / boundary O21204| O6626
  O22313 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3188 / boundary O22310| O25043
  O23412 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3345 / boundary O23409| O47359
  O24518 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3503 / boundary O24515| O53890
  O25617 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3660 / boundary O25614| O61342
  O26723 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3818 / boundary O26720| O36278
  O27822 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3975 / boundary O27819| O62959
  O28928 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4133 / boundary O28925| O65934
  O30027 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4290 / boundary O30024| O41997
  O31133 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4448 / boundary O31130| O11505
  O32232 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4605 / boundary O32229| O38469
  O33338 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4763 / boundary O33335| O67411
  O34437 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4920 / boundary O34434| O54401
  O35543 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5078 / boundary O35540| O59630
  O36642 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5235 / boundary O36639| O2377
  O37748 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5393 / boundary O37745| O12086
  O38847 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5550 / boundary O38844| O64436
  O39953 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5708 / boundary O39950| O17910
  O41052 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5865 / boundary O41049| O33338
  O42158 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6023 / boundary O42155| O62882
  O43257 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6180 / boundary O43254| O4561
  O44363 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6338 / boundary O44360| O23860
  O45462 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6495 / boundary O45459| O22495
  O46568 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6653 / boundary O46565| O37153
  O47667 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6810 / boundary O47664| O48402
  O48773 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6968 / boundary O48770| O3252
  O49872 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7125 / boundary O49869| O56263
  O50978 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7283 / boundary O50975| O10483
  O52077 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7440 / boundary O52074| O12576
  O53183 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7598 / boundary O53180| O32799
  O54282 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7755 / boundary O54279| O53876
  O55388 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7913 / boundary O55385| O59854
  O56487 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8070 / boundary O56484| O61044
  O57593 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8228 / boundary O57590| O34171
  O58692 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8385 / boundary O58689| O9678
  O59798 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8543 / boundary O59795| O7354
  O60897 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8700 / boundary O60894| O45525
  O62014 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8858 / boundary O62011| O8985
  O63113 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9015 / boundary O63110| O16223
  O64219 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9173 / boundary O64216| O25785
  O65318 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9330 / boundary O65315| O47331
  O66424 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9488 / boundary O66421| O1061
  O67523 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9645 / boundary O67520| O1187
  O68629 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9803 / boundary O68626| O7067
  O69728 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9960 / boundary O69725| O52007
  O1656 -.->|same object / call argument transfer / 0..64 to 0..64 / c237 / boundary O1653| O53981
  O3861 -.->|same object / call argument transfer / 0..64 to 0..64 / c552 / boundary O3858| O54982
  O6066 -.->|same object / call argument transfer / 0..64 to 0..64 / c867 / boundary O6063| O53071
  O8271 -.->|same object / call argument transfer / 0..64 to 0..64 / c1182 / boundary O8268| O67992
  O10476 -.->|same object / call argument transfer / 0..64 to 0..64 / c1497 / boundary O10473| O1516
  O12681 -.->|same object / call argument transfer / 0..64 to 0..64 / c1812 / boundary O12678| O63694
  O14886 -.->|same object / call argument transfer / 0..64 to 0..64 / c2127 / boundary O14883| O63799
  O17091 -.->|same object / call argument transfer / 0..64 to 0..64 / c2442 / boundary O17088| O69819
  O19296 -.->|same object / call argument transfer / 0..64 to 0..64 / c2757 / boundary O19293| O29313
  O21501 -.->|same object / call argument transfer / 0..64 to 0..64 / c3072 / boundary O21498| O61832
  O23706 -.->|same object / call argument transfer / 0..64 to 0..64 / c3387 / boundary O23703| O19142
  O25911 -.->|same object / call argument transfer / 0..64 to 0..64 / c3702 / boundary O25908| O67061
  O28116 -.->|same object / call argument transfer / 0..64 to 0..64 / c4017 / boundary O28113| O69875
  O30321 -.->|same object / call argument transfer / 0..64 to 0..64 / c4332 / boundary O30318| O61181
  O32526 -.->|same object / call argument transfer / 0..64 to 0..64 / c4647 / boundary O32523| O8607
  O34731 -.->|same object / call argument transfer / 0..64 to 0..64 / c4962 / boundary O34728| O41374
  O36936 -.->|same object / call argument transfer / 0..64 to 0..64 / c5277 / boundary O36933| O55227
  O39141 -.->|same object / call argument transfer / 0..64 to 0..64 / c5592 / boundary O39138| O37090
  O41346 -.->|same object / call argument transfer / 0..64 to 0..64 / c5907 / boundary O41343| O53351
  O43551 -.->|same object / call argument transfer / 0..64 to 0..64 / c6222 / boundary O43548| O45595
  O45756 -.->|same object / call argument transfer / 0..64 to 0..64 / c6537 / boundary O45753| O60043
  O47961 -.->|same object / call argument transfer / 0..64 to 0..64 / c6852 / boundary O47958| O65381
  O50166 -.->|same object / call argument transfer / 0..64 to 0..64 / c7167 / boundary O50163| O50544
  O52371 -.->|same object / call argument transfer / 0..64 to 0..64 / c7482 / boundary O52368| O23664
  O54576 -.->|same object / call argument transfer / 0..64 to 0..64 / c7797 / boundary O54573| O18344
  O56781 -.->|same object / call argument transfer / 0..64 to 0..64 / c8112 / boundary O56778| O59084
  O58986 -.->|same object / call argument transfer / 0..64 to 0..64 / c8427 / boundary O58983| O41899
  O61202 -.->|same object / call argument transfer / 0..64 to 0..64 / c8742 / boundary O61199| O67670
  O63407 -.->|same object / call argument transfer / 0..64 to 0..64 / c9057 / boundary O63404| O52294
  O65612 -.->|same object / call argument transfer / 0..64 to 0..64 / c9372 / boundary O65609| O41381
  O67817 -.->|same object / call argument transfer / 0..64 to 0..64 / c9687 / boundary O67814| O18638
  O61117 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O61110| O61114
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O61117 | unspecified | O61114 | unspecified | 0 | `true` | must | 61111 |
| exact bits | exact identity | O2195 | [0,64) | O2194 | [0,64) | - | `true` | must | 2191 |
| exact bits | exact identity | O4400 | [0,64) | O4399 | [0,64) | - | `true` | must | 4396 |
| exact bits | exact identity | O6605 | [0,64) | O6604 | [0,64) | - | `true` | must | 6601 |
| exact bits | exact identity | O8810 | [0,64) | O8809 | [0,64) | - | `true` | must | 8806 |
| exact bits | exact identity | O11015 | [0,64) | O11014 | [0,64) | - | `true` | must | 11011 |
| exact bits | exact identity | O13220 | [0,64) | O13219 | [0,64) | - | `true` | must | 13216 |
| exact bits | exact identity | O15425 | [0,64) | O15424 | [0,64) | - | `true` | must | 15421 |
| exact bits | exact identity | O17630 | [0,64) | O17629 | [0,64) | - | `true` | must | 17626 |
| exact bits | exact identity | O19835 | [0,64) | O19834 | [0,64) | - | `true` | must | 19831 |
| exact bits | exact identity | O22040 | [0,64) | O22039 | [0,64) | - | `true` | must | 22036 |
| exact bits | exact identity | O24245 | [0,64) | O24244 | [0,64) | - | `true` | must | 24241 |
| exact bits | exact identity | O26450 | [0,64) | O26449 | [0,64) | - | `true` | must | 26446 |
| exact bits | exact identity | O28655 | [0,64) | O28654 | [0,64) | - | `true` | must | 28651 |
| exact bits | exact identity | O30860 | [0,64) | O30859 | [0,64) | - | `true` | must | 30856 |
| exact bits | exact identity | O33065 | [0,64) | O33064 | [0,64) | - | `true` | must | 33061 |
| exact bits | exact identity | O35270 | [0,64) | O35269 | [0,64) | - | `true` | must | 35266 |
| exact bits | exact identity | O37475 | [0,64) | O37474 | [0,64) | - | `true` | must | 37471 |
| exact bits | exact identity | O39680 | [0,64) | O39679 | [0,64) | - | `true` | must | 39676 |
| exact bits | exact identity | O41885 | [0,64) | O41884 | [0,64) | - | `true` | must | 41881 |
| exact bits | exact identity | O44090 | [0,64) | O44089 | [0,64) | - | `true` | must | 44086 |
| exact bits | exact identity | O46295 | [0,64) | O46294 | [0,64) | - | `true` | must | 46291 |
| exact bits | exact identity | O48500 | [0,64) | O48499 | [0,64) | - | `true` | must | 48496 |
| exact bits | exact identity | O50705 | [0,64) | O50704 | [0,64) | - | `true` | must | 50701 |
| exact bits | exact identity | O52910 | [0,64) | O52909 | [0,64) | - | `true` | must | 52906 |
| exact bits | exact identity | O55115 | [0,64) | O55114 | [0,64) | - | `true` | must | 55111 |
| exact bits | exact identity | O57320 | [0,64) | O57319 | [0,64) | - | `true` | must | 57316 |
| exact bits | exact identity | O59525 | [0,64) | O59524 | [0,64) | - | `true` | must | 59521 |
| exact bits | exact identity | O61706 | [0,64) | O61705 | [0,64) | - | `true` | must | 61702 |
| exact bits | exact identity | O63911 | [0,64) | O63910 | [0,64) | - | `true` | must | 63907 |
| exact bits | exact identity | O66116 | [0,64) | O66115 | [0,64) | - | `true` | must | 66112 |
| exact bits | exact identity | O68321 | [0,64) | O68320 | [0,64) | - | `true` | must | 68317 |
| call argument | call argument transfer | O263 | [0,64) | O44692 | [0,64) | 38 | `true` | may | 260 |
| exact bits | call argument transfer | O1362 | [0,64) | O43222 | [0,64) | 195 | `true` | may | 1359 |
| call argument | call argument transfer | O2468 | [0,64) | O17658 | [0,64) | 353 | `true` | may | 2465 |
| exact bits | call argument transfer | O3567 | [0,64) | O32463 | [0,64) | 510 | `true` | may | 3564 |
| call argument | call argument transfer | O4673 | [0,64) | O2090 | [0,64) | 668 | `true` | may | 4670 |
| exact bits | call argument transfer | O5772 | [0,64) | O29971 | [0,64) | 825 | `true` | may | 5769 |
| call argument | call argument transfer | O6878 | [0,64) | O40464 | [0,64) | 983 | `true` | may | 6875 |
| exact bits | call argument transfer | O7977 | [0,64) | O9027 | [0,64) | 1140 | `true` | may | 7974 |
| call argument | call argument transfer | O9083 | [0,64) | O51755 | [0,64) | 1298 | `true` | may | 9080 |
| exact bits | call argument transfer | O10182 | [0,64) | O326 | [0,64) | 1455 | `true` | may | 10179 |
| call argument | call argument transfer | O11288 | [0,64) | O3182 | [0,64) | 1613 | `true` | may | 11285 |
| exact bits | call argument transfer | O12387 | [0,64) | O65493 | [0,64) | 1770 | `true` | may | 12384 |
| call argument | call argument transfer | O13493 | [0,64) | O22145 | [0,64) | 1928 | `true` | may | 13490 |
| exact bits | call argument transfer | O14592 | [0,64) | O66704 | [0,64) | 2085 | `true` | may | 14589 |
| call argument | call argument transfer | O15698 | [0,64) | O25421 | [0,64) | 2243 | `true` | may | 15695 |
| exact bits | call argument transfer | O16797 | [0,64) | O49095 | [0,64) | 2400 | `true` | may | 16794 |
| call argument | call argument transfer | O17903 | [0,64) | O54464 | [0,64) | 2558 | `true` | may | 17900 |
| exact bits | call argument transfer | O19002 | [0,64) | O8299 | [0,64) | 2715 | `true` | may | 18999 |
| call argument | call argument transfer | O20108 | [0,64) | O24238 | [0,64) | 2873 | `true` | may | 20105 |
| exact bits | call argument transfer | O21207 | [0,64) | O6626 | [0,64) | 3030 | `true` | may | 21204 |
| call argument | call argument transfer | O22313 | [0,64) | O25043 | [0,64) | 3188 | `true` | may | 22310 |
| exact bits | call argument transfer | O23412 | [0,64) | O47359 | [0,64) | 3345 | `true` | may | 23409 |
| call argument | call argument transfer | O24518 | [0,64) | O53890 | [0,64) | 3503 | `true` | may | 24515 |
| exact bits | call argument transfer | O25617 | [0,64) | O61342 | [0,64) | 3660 | `true` | may | 25614 |
| call argument | call argument transfer | O26723 | [0,64) | O36278 | [0,64) | 3818 | `true` | may | 26720 |
| exact bits | call argument transfer | O27822 | [0,64) | O62959 | [0,64) | 3975 | `true` | may | 27819 |
| call argument | call argument transfer | O28928 | [0,64) | O65934 | [0,64) | 4133 | `true` | may | 28925 |
| exact bits | call argument transfer | O30027 | [0,64) | O41997 | [0,64) | 4290 | `true` | may | 30024 |
| call argument | call argument transfer | O31133 | [0,64) | O11505 | [0,64) | 4448 | `true` | may | 31130 |
| exact bits | call argument transfer | O32232 | [0,64) | O38469 | [0,64) | 4605 | `true` | may | 32229 |
| call argument | call argument transfer | O33338 | [0,64) | O67411 | [0,64) | 4763 | `true` | may | 33335 |
| exact bits | call argument transfer | O34437 | [0,64) | O54401 | [0,64) | 4920 | `true` | may | 34434 |
| call argument | call argument transfer | O35543 | [0,64) | O59630 | [0,64) | 5078 | `true` | may | 35540 |
| exact bits | call argument transfer | O36642 | [0,64) | O2377 | [0,64) | 5235 | `true` | may | 36639 |
| call argument | call argument transfer | O37748 | [0,64) | O12086 | [0,64) | 5393 | `true` | may | 37745 |
| exact bits | call argument transfer | O38847 | [0,64) | O64436 | [0,64) | 5550 | `true` | may | 38844 |
| call argument | call argument transfer | O39953 | [0,64) | O17910 | [0,64) | 5708 | `true` | may | 39950 |
| exact bits | call argument transfer | O41052 | [0,64) | O33338 | [0,64) | 5865 | `true` | may | 41049 |
| call argument | call argument transfer | O42158 | [0,64) | O62882 | [0,64) | 6023 | `true` | may | 42155 |
| exact bits | call argument transfer | O43257 | [0,64) | O4561 | [0,64) | 6180 | `true` | may | 43254 |
| call argument | call argument transfer | O44363 | [0,64) | O23860 | [0,64) | 6338 | `true` | may | 44360 |
| exact bits | call argument transfer | O45462 | [0,64) | O22495 | [0,64) | 6495 | `true` | may | 45459 |
| call argument | call argument transfer | O46568 | [0,64) | O37153 | [0,64) | 6653 | `true` | may | 46565 |
| exact bits | call argument transfer | O47667 | [0,64) | O48402 | [0,64) | 6810 | `true` | may | 47664 |
| call argument | call argument transfer | O48773 | [0,64) | O3252 | [0,64) | 6968 | `true` | may | 48770 |
| exact bits | call argument transfer | O49872 | [0,64) | O56263 | [0,64) | 7125 | `true` | may | 49869 |
| call argument | call argument transfer | O50978 | [0,64) | O10483 | [0,64) | 7283 | `true` | may | 50975 |
| exact bits | call argument transfer | O52077 | [0,64) | O12576 | [0,64) | 7440 | `true` | may | 52074 |
| call argument | call argument transfer | O53183 | [0,64) | O32799 | [0,64) | 7598 | `true` | may | 53180 |
| exact bits | call argument transfer | O54282 | [0,64) | O53876 | [0,64) | 7755 | `true` | may | 54279 |
| call argument | call argument transfer | O55388 | [0,64) | O59854 | [0,64) | 7913 | `true` | may | 55385 |
| exact bits | call argument transfer | O56487 | [0,64) | O61044 | [0,64) | 8070 | `true` | may | 56484 |
| call argument | call argument transfer | O57593 | [0,64) | O34171 | [0,64) | 8228 | `true` | may | 57590 |
| exact bits | call argument transfer | O58692 | [0,64) | O9678 | [0,64) | 8385 | `true` | may | 58689 |
| call argument | call argument transfer | O59798 | [0,64) | O7354 | [0,64) | 8543 | `true` | may | 59795 |
| exact bits | call argument transfer | O60897 | [0,64) | O45525 | [0,64) | 8700 | `true` | may | 60894 |
| call argument | call argument transfer | O62014 | [0,64) | O8985 | [0,64) | 8858 | `true` | may | 62011 |
| exact bits | call argument transfer | O63113 | [0,64) | O16223 | [0,64) | 9015 | `true` | may | 63110 |
| call argument | call argument transfer | O64219 | [0,64) | O25785 | [0,64) | 9173 | `true` | may | 64216 |
| exact bits | call argument transfer | O65318 | [0,64) | O47331 | [0,64) | 9330 | `true` | may | 65315 |
| call argument | call argument transfer | O66424 | [0,64) | O1061 | [0,64) | 9488 | `true` | may | 66421 |
| exact bits | call argument transfer | O67523 | [0,64) | O1187 | [0,64) | 9645 | `true` | may | 67520 |
| call argument | call argument transfer | O68629 | [0,64) | O7067 | [0,64) | 9803 | `true` | may | 68626 |
| exact bits | call argument transfer | O69728 | [0,64) | O52007 | [0,64) | 9960 | `true` | may | 69725 |
| same object | call argument transfer | O1656 | [0,64) | O53981 | [0,64) | 237 | `true` | may | 1653 |
| same object | call argument transfer | O3861 | [0,64) | O54982 | [0,64) | 552 | `true` | may | 3858 |
| same object | call argument transfer | O6066 | [0,64) | O53071 | [0,64) | 867 | `true` | may | 6063 |
| same object | call argument transfer | O8271 | [0,64) | O67992 | [0,64) | 1182 | `true` | may | 8268 |
| same object | call argument transfer | O10476 | [0,64) | O1516 | [0,64) | 1497 | `true` | may | 10473 |
| same object | call argument transfer | O12681 | [0,64) | O63694 | [0,64) | 1812 | `true` | may | 12678 |
| same object | call argument transfer | O14886 | [0,64) | O63799 | [0,64) | 2127 | `true` | may | 14883 |
| same object | call argument transfer | O17091 | [0,64) | O69819 | [0,64) | 2442 | `true` | may | 17088 |
| same object | call argument transfer | O19296 | [0,64) | O29313 | [0,64) | 2757 | `true` | may | 19293 |
| same object | call argument transfer | O21501 | [0,64) | O61832 | [0,64) | 3072 | `true` | may | 21498 |
| same object | call argument transfer | O23706 | [0,64) | O19142 | [0,64) | 3387 | `true` | may | 23703 |
| same object | call argument transfer | O25911 | [0,64) | O67061 | [0,64) | 3702 | `true` | may | 25908 |
| same object | call argument transfer | O28116 | [0,64) | O69875 | [0,64) | 4017 | `true` | may | 28113 |
| same object | call argument transfer | O30321 | [0,64) | O61181 | [0,64) | 4332 | `true` | may | 30318 |
| same object | call argument transfer | O32526 | [0,64) | O8607 | [0,64) | 4647 | `true` | may | 32523 |
| same object | call argument transfer | O34731 | [0,64) | O41374 | [0,64) | 4962 | `true` | may | 34728 |
| same object | call argument transfer | O36936 | [0,64) | O55227 | [0,64) | 5277 | `true` | may | 36933 |
| same object | call argument transfer | O39141 | [0,64) | O37090 | [0,64) | 5592 | `true` | may | 39138 |
| same object | call argument transfer | O41346 | [0,64) | O53351 | [0,64) | 5907 | `true` | may | 41343 |
| same object | call argument transfer | O43551 | [0,64) | O45595 | [0,64) | 6222 | `true` | may | 43548 |
| same object | call argument transfer | O45756 | [0,64) | O60043 | [0,64) | 6537 | `true` | may | 45753 |
| same object | call argument transfer | O47961 | [0,64) | O65381 | [0,64) | 6852 | `true` | may | 47958 |
| same object | call argument transfer | O50166 | [0,64) | O50544 | [0,64) | 7167 | `true` | may | 50163 |
| same object | call argument transfer | O52371 | [0,64) | O23664 | [0,64) | 7482 | `true` | may | 52368 |
| same object | call argument transfer | O54576 | [0,64) | O18344 | [0,64) | 7797 | `true` | may | 54573 |
| same object | call argument transfer | O56781 | [0,64) | O59084 | [0,64) | 8112 | `true` | may | 56778 |
| same object | call argument transfer | O58986 | [0,64) | O41899 | [0,64) | 8427 | `true` | may | 58983 |
| same object | call argument transfer | O61202 | [0,64) | O67670 | [0,64) | 8742 | `true` | may | 61199 |
| same object | call argument transfer | O63407 | [0,64) | O52294 | [0,64) | 9057 | `true` | may | 63404 |
| same object | call argument transfer | O65612 | [0,64) | O41381 | [0,64) | 9372 | `true` | may | 65609 |
| same object | call argument transfer | O67817 | [0,64) | O18638 | [0,64) | 9687 | `true` | may | 67814 |
| subobject / delta +16 bytes | address calculation | O61117 | unspecified | O61114 | unspecified | 0 | `true` | must | 61110 |

## Independent machine oracle

### MUST

- All 10,000 graph manifests are scanned in one model generation.
- Exactly 9,999 adjacent call-argument relations connect the root to the leaf.
- The leaf's one machine LOAD is represented by 9,999 bounded caller views with an ordered provenance chain.
- The root RCX entry is recognized as a 64-bit data pointer from the leaf field use.
- Global DFG forward traversal reaches the leaf LOAD and reconstructs the 9,999-call route from compact context IDs.
- The sole machine field observation belongs to the leaf at +0x10 with a four-byte access width; contextual caller views do not fabricate LOADs.

### MAY

- No candidate projection expected.

### MUST NOT

- The analyzer clones a local DFG per callsite.
- The pointer-transfer closure stops at the nested pointer-field depth of four.

## Unresolved frontiers

No unresolved frontiers were returned.
