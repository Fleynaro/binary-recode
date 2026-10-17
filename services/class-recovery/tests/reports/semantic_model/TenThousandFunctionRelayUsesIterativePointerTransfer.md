# TenThousandFunctionRelayUsesIterativePointerTransfer

A 10,000-function direct-call chain carries one Win64 RCX object pointer to a leaf field read. The model must preserve every adjacent ABI binding, propagate the pointer interpretation to the root without host recursion, and retain the leaf's +0x10 four-byte field.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-ten-thousand-function-relay-v1` |
| Model identity | `psm-model-sha256-v13-0369141ed79e729d5faabd032630398d502d2c2331db5498c00d9694ed8d56b6` |
| Rule set | `program-semantic-model.rules.v15` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 10000 / 30001 / 40003 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 9999 / 0 |
| Relations / fields / type uses / frontiers | 50006 / 1 / 49999 / 0 |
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

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Logical bits | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / R | F0 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G157 | unknown origin | - | - | unknown |
| G314 | unknown origin | - | - | unknown |
| G472 | unknown origin | - | - | unknown |
| G629 | unknown origin | - | - | unknown |
| G787 | unknown origin | - | - | unknown |
| G944 | unknown origin | - | - | unknown |
| G1102 | unknown origin | - | - | unknown |
| G1259 | unknown origin | - | - | unknown |
| G1417 | unknown origin | - | - | unknown |
| G1574 | unknown origin | - | - | unknown |
| G1732 | unknown origin | - | - | unknown |
| G1889 | unknown origin | - | - | unknown |
| G2047 | unknown origin | - | - | unknown |
| G2204 | unknown origin | - | - | unknown |
| G2362 | unknown origin | - | - | unknown |
| G2519 | unknown origin | - | - | unknown |
| G2677 | unknown origin | - | - | unknown |
| G2834 | unknown origin | - | - | unknown |
| G2991 | unknown origin | - | - | unknown |
| G3149 | unknown origin | - | - | unknown |
| G3306 | unknown origin | - | - | unknown |
| G3464 | unknown origin | - | - | unknown |
| G3621 | unknown origin | - | - | unknown |
| G3779 | unknown origin | - | - | unknown |
| G3936 | unknown origin | - | - | unknown |
| G4094 | unknown origin | - | - | unknown |
| G4251 | unknown origin | - | - | unknown |
| G4409 | unknown origin | - | - | unknown |
| G4566 | unknown origin | - | - | unknown |
| G4724 | unknown origin | - | - | unknown |
| G4881 | unknown origin | - | - | unknown |
| G5039 | unknown origin | - | - | unknown |
| G5196 | unknown origin | - | - | unknown |
| G5354 | unknown origin | - | - | unknown |
| G5511 | unknown origin | - | - | unknown |
| G5669 | unknown origin | - | - | unknown |
| G5826 | unknown origin | - | - | unknown |
| G5983 | unknown origin | - | - | unknown |
| G6141 | unknown origin | - | - | unknown |
| G6298 | unknown origin | - | - | unknown |
| G6456 | unknown origin | - | - | unknown |
| G6613 | unknown origin | - | - | unknown |
| G6771 | unknown origin | - | - | unknown |
| G6928 | unknown origin | - | - | unknown |
| G7086 | unknown origin | - | - | unknown |
| G7243 | unknown origin | - | - | unknown |
| G7401 | unknown origin | - | - | unknown |
| G7558 | unknown origin | - | - | unknown |
| G7716 | unknown origin | - | - | unknown |
| G7873 | unknown origin | - | - | unknown |
| G8031 | unknown origin | - | - | unknown |
| G8188 | unknown origin | - | - | unknown |
| G8346 | unknown origin | - | - | unknown |
| G8503 | unknown origin | - | - | unknown |
| G8660 | unknown origin | - | - | unknown |
| G8818 | unknown origin | - | - | unknown |
| G8975 | unknown origin | - | - | unknown |
| G9133 | unknown origin | - | - | unknown |
| G9290 | unknown origin | - | - | unknown |
| G9448 | unknown origin | - | - | unknown |
| G9605 | unknown origin | - | - | unknown |
| G9763 | unknown origin | - | - | unknown |
| G9920 | unknown origin | - | - | unknown |
| G10078 | unknown origin | - | - | unknown |
| G10235 | unknown origin | - | - | unknown |
| G10393 | unknown origin | - | - | unknown |
| G10550 | unknown origin | - | - | unknown |
| G10708 | unknown origin | - | - | unknown |
| G10865 | unknown origin | - | - | unknown |
| G11023 | unknown origin | - | - | unknown |
| G11180 | unknown origin | - | - | unknown |
| G11338 | unknown origin | - | - | unknown |
| G11495 | unknown origin | - | - | unknown |
| G11652 | unknown origin | - | - | unknown |
| G11810 | unknown origin | - | - | unknown |
| G11967 | unknown origin | - | - | unknown |
| G12125 | unknown origin | - | - | unknown |
| G12282 | unknown origin | - | - | unknown |
| G12440 | unknown origin | - | - | unknown |
| G12597 | unknown origin | - | - | unknown |
| G12755 | unknown origin | - | - | unknown |
| G12912 | unknown origin | - | - | unknown |
| G13070 | unknown origin | - | - | unknown |
| G13227 | unknown origin | - | - | unknown |
| G13385 | unknown origin | - | - | unknown |
| G13542 | unknown origin | - | - | unknown |
| G13700 | unknown origin | - | - | unknown |
| G13857 | unknown origin | - | - | unknown |
| G14015 | unknown origin | - | - | unknown |
| G14172 | unknown origin | - | - | unknown |
| G14329 | unknown origin | - | - | unknown |
| G14487 | unknown origin | - | - | unknown |
| G14644 | unknown origin | - | - | unknown |
| G14802 | unknown origin | - | - | unknown |
| G14959 | unknown origin | - | - | unknown |
| G15117 | unknown origin | - | - | unknown |
| G15274 | unknown origin | - | - | unknown |
| G15432 | unknown origin | - | - | unknown |
| G15589 | unknown origin | - | - | unknown |
| G15747 | unknown origin | - | - | unknown |
| G15904 | unknown origin | - | - | unknown |
| G16062 | unknown origin | - | - | unknown |
| G16219 | unknown origin | - | - | unknown |
| G16377 | unknown origin | - | - | unknown |
| G16534 | unknown origin | - | - | unknown |
| G16692 | unknown origin | - | - | unknown |
| G16849 | unknown origin | - | - | unknown |
| G17007 | unknown origin | - | - | unknown |
| G17164 | unknown origin | - | - | unknown |
| G17321 | unknown origin | - | - | unknown |
| G17479 | unknown origin | - | - | unknown |
| G17636 | unknown origin | - | - | unknown |
| G17794 | unknown origin | - | - | unknown |
| G17951 | unknown origin | - | - | unknown |
| G18109 | unknown origin | - | - | unknown |
| G18266 | unknown origin | - | - | unknown |
| G18424 | unknown origin | - | - | unknown |
| G18581 | unknown origin | - | - | unknown |
| G18739 | unknown origin | - | - | unknown |
| G18896 | unknown origin | - | - | unknown |
| G19054 | unknown origin | - | - | unknown |
| G19211 | unknown origin | - | - | unknown |
| G19369 | unknown origin | - | - | unknown |
| G19526 | unknown origin | - | - | unknown |
| G19684 | unknown origin | - | - | unknown |
| G19841 | unknown origin | - | - | unknown |
| G19999 | unknown origin | - | - | unknown |

_Showing 128 evenly sampled rows out of 20000; model counts and test assertions cover the complete result._

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation use. Pointer rows constrain the address value; they do not claim a pointee type. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|
| `O61117 (relay_9999 / V4)` | data pointer | 64 bits | must | C0 / `true` | `O61111 (relay_9999 / op2)` |
| `O2742 (F391 / V3)` | code pointer | unspecified | must | - | `O2738 (F391 / op2)` |
| `O5500 (F785 / V3)` | code pointer | unspecified | must | - | `O5496 (F785 / op2)` |
| `O8258 (F1179 / V3)` | code pointer | unspecified | must | - | `O8254 (F1179 / op2)` |
| `O11009 (F1572 / V3)` | code pointer | unspecified | must | - | `O11005 (F1572 / op2)` |
| `O13767 (F1966 / V3)` | code pointer | unspecified | must | - | `O13763 (F1966 / op2)` |
| `O16525 (F2360 / V3)` | code pointer | unspecified | must | - | `O16521 (F2360 / op2)` |
| `O19276 (F2753 / V3)` | code pointer | unspecified | must | - | `O19272 (F2753 / op2)` |
| `O22034 (F3147 / V3)` | code pointer | unspecified | must | - | `O22030 (F3147 / op2)` |
| `O24792 (F3541 / V3)` | code pointer | unspecified | must | - | `O24788 (F3541 / op2)` |
| `O27543 (F3934 / V3)` | code pointer | unspecified | must | - | `O27539 (F3934 / op2)` |
| `O30301 (F4328 / V3)` | code pointer | unspecified | must | - | `O30297 (F4328 / op2)` |
| `O33059 (F4722 / V3)` | code pointer | unspecified | must | - | `O33055 (F4722 / op2)` |
| `O35810 (F5115 / V3)` | code pointer | unspecified | must | - | `O35806 (F5115 / op2)` |
| `O38568 (F5509 / V3)` | code pointer | unspecified | must | - | `O38564 (F5509 / op2)` |
| `O41326 (F5903 / V3)` | code pointer | unspecified | must | - | `O41322 (F5903 / op2)` |
| `O44077 (F6296 / V3)` | code pointer | unspecified | must | - | `O44073 (F6296 / op2)` |
| `O46835 (F6690 / V3)` | code pointer | unspecified | must | - | `O46831 (F6690 / op2)` |
| `O49593 (F7084 / V3)` | code pointer | unspecified | must | - | `O49589 (F7084 / op2)` |
| `O52351 (F7478 / V3)` | code pointer | unspecified | must | - | `O52347 (F7478 / op2)` |
| `O55102 (F7871 / V3)` | code pointer | unspecified | must | - | `O55098 (F7871 / op2)` |
| `O57860 (F8265 / V3)` | code pointer | unspecified | must | - | `O57856 (F8265 / op2)` |
| `O60618 (F8659 / V3)` | code pointer | unspecified | must | - | `O60614 (F8659 / op2)` |
| `O63380 (F9053 / V3)` | code pointer | unspecified | must | - | `O63376 (F9053 / op2)` |
| `O66138 (F9447 / V3)` | code pointer | unspecified | must | - | `O66134 (F9447 / op2)` |
| `O68896 (F9841 / V3)` | code pointer | unspecified | must | - | `O68892 (F9841 / op2)` |
| `O62370 (F8909 / V1)` | data pointer | 64 bits | may | C8909 / `callsite(psm-function-sha256-v1-e4a59032ced6e3a2a46f24989c026891b849f56002c20da71db88d045ab83a50,op=2) && (true)` | `O62367 (F8909 / op1)` |
| `O39749 (F5678 / V1)` | data pointer | 64 bits | may | C6119 / `callsite(psm-function-sha256-v1-9cbe0607d5fbbb6199b21038538722300782745555e0d064f44e345632510725,op=2) && (true)` | `O39746 (F5678 / op1)` |
| `O41653 (F5950 / V1)` | data pointer | 64 bits | may | C5951 / `callsite(psm-function-sha256-v1-9862f74d2d0f7ecb617786a74686bd40c5457d730e12c1b93f7d89fbbcd95106,op=2) && (true)` | `O41650 (F5950 / op1)` |
| `O13808 (F1972 / V2)` | data pointer | 64 bits | may | C1973 / `callsite(psm-function-sha256-v1-33af108ac9f6e3a90ce3b6fcb619647773d0482c69cfc518c8ae9e92f9cff629,op=2) && (true)` | `O13805 (F1972 / op2)` |
| `O58159 (F8308 / V1)` | data pointer | 64 bits | may | C1024 / `callsite(psm-function-sha256-v1-1b88d820e4397c480a07954415dbbe9fa624f3ee8d015989e48c8576386eab62,op=2) && (true)` | `O58156 (F8308 / op1)` |
| `O22936 (F3276 / V2)` | data pointer | 64 bits | may | C4443 / `callsite(psm-function-sha256-v1-71952f05ee0c2c1e07d47f5f2a46949a926a8bc18b342d6582cdba97deff51ea,op=2) && (true)` | `O31095 (F4442 / op2)` |
| `O29747 (F4249 / V2)` | data pointer | 64 bits | may | C4811 / `callsite(psm-function-sha256-v1-7b8c9c72ab93bc17d743f45c634dd6df6c6e570fb91feaeeb6e31fb5c1f71b35,op=2) && (true)` | `O33671 (F4810 / op2)` |
| `O46168 (F6595 / V1)` | data pointer | 64 bits | may | C6596 / `callsite(psm-function-sha256-v1-a8e71f0a784cee7f3e7325574ea41855d0501ddb89b99bacb63affafc2c44f31,op=2) && (true)` | `O46165 (F6595 / op1)` |
| `O38945 (F5563 / V2)` | data pointer | 64 bits | may | C8098 / `callsite(psm-function-sha256-v1-cfb799d419c1dba58e965351d600e2c9eae70ca58a3aff36919e372b3debe20c,op=2) && (true)` | `O56680 (F8097 / op2)` |
| `O9453 (F1350 / V1)` | data pointer | 64 bits | may | C2343 / `callsite(psm-function-sha256-v1-3d8af017367f9ea9fdfda2c4edb176b9a246c57e89fdc528c23bda54481ee82f,op=2) && (true)` | `O9450 (F1350 / op1)` |
| `O2412 (F344 / V2)` | data pointer | 64 bits | may | C669 / `callsite(psm-function-sha256-v1-1114ccea01ce7925fff07d7eda564534ad8397b7b1fd8f61bd1ccf877ad32bd7,op=2) && (true)` | `O4677 (F668 / op2)` |
| `O28682 (F4097 / V1)` | data pointer | 64 bits | may | C4601 / `callsite(psm-function-sha256-v1-757224429be590f3583f8d546fdfad98b101d7f684481c8ac85fdfcf7a344b1e,op=2) && (true)` | `O28679 (F4097 / op1)` |
| `O45413 (F6487 / V2)` | data pointer | 64 bits | may | C6488 / `callsite(psm-function-sha256-v1-a5faabf09d85ce6a72bf8bb274723f122465d168ff3ba8870815de7fd5dd0539,op=2) && (true)` | `O45410 (F6487 / op2)` |
| `O48871 (F6981 / V2)` | data pointer | 64 bits | may | C9884 / `callsite(psm-function-sha256-v1-fcfc7cae5bd469bdd7dd368e742059df3d1ce5ec6168daa858e14cbd260f11ad,op=2) && (true)` | `O69193 (F9884 / op2)` |
| `O5807 (F829 / V2)` | data pointer | 64 bits | may | C830 / `callsite(psm-function-sha256-v1-16264f76db66b2ee58958aef531114e91d12b438156d54c6a0e0863179b9011d,op=2) && (true)` | `O5804 (F829 / op2)` |
| `O41380 (F5911 / V1)` | data pointer | 64 bits | may | C9372 / `callsite(psm-function-sha256-v1-f0df98d9206227b5c02521cd18627b3a8176719ee12fd94934e540b8904239d6,op=2) && (true)` | `O41377 (F5911 / op1)` |
| `O38895 (F5556 / V1)` | data pointer | 64 bits | may | C5557 / `callsite(psm-function-sha256-v1-8e37dc34a41469a56ecfd598aeb426d0110b096c806038b563acb492df43e7ac,op=2) && (true)` | `O38892 (F5556 / op1)` |
| `O10252 (F1464 / V2)` | data pointer | 64 bits | may | C1465 / `callsite(psm-function-sha256-v1-272864574b17eb81966bf80f678040dd3bc70271ea4094ca4207864a8aa7c031,op=2) && (true)` | `O10249 (F1464 / op2)` |
| `O22417 (F3202 / V1)` | data pointer | 64 bits | may | C7657 / `callsite(psm-function-sha256-v1-c3bd2a5cf2421a6f0dab57e864b29cf5a14ca4b7a420cacf7432c0e81879117f,op=2) && (true)` | `O22414 (F3202 / op1)` |
| `O67998 (F9713 / V1)` | data pointer | 64 bits | may | C9713 / `callsite(psm-function-sha256-v1-f87fac0d299a368f916b9796e3f266239380a901f8c90909f3a84822ba374a37,op=2) && (true)` | `O67995 (F9713 / op1)` |
| `O18861 (F2694 / V1)` | data pointer | 64 bits | may | C6144 / `callsite(psm-function-sha256-v1-9d9326cf468822cd19fcf3bb234c25824a2ff5db7e1f2d7032dc22b06879cee1,op=2) && (true)` | `O18858 (F2694 / op1)` |
| `O5050 (F721 / V1)` | data pointer | 64 bits | may | C722 / `callsite(psm-function-sha256-v1-12b41f4aa55c18a5b6befd72e7219d5e91146d82f7d171d953b2e7be4dba9e0e,op=2) && (true)` | `O5047 (F721 / op1)` |
| `O30538 (F4362 / V2)` | data pointer | 64 bits | may | C4363 / `callsite(psm-function-sha256-v1-6f706c3b72e602eebdb8dddbea3f97a40ec8a1589f2dab718ee532eeaddf0304,op=2) && (true)` | `O30535 (F4362 / op2)` |
| `O21423 (F3060 / V1)` | data pointer | 64 bits | may | C3061 / `callsite(psm-function-sha256-v1-4dc594df111d56953cc68208017305407faf3c8dc981b5f4d311e54cd533a941,op=2) && (true)` | `O21420 (F3060 / op1)` |
| `O59224 (F8460 / V2)` | data pointer | 64 bits | may | C8461 / `callsite(psm-function-sha256-v1-d935c5a2d0b79b585502db8e6fb7ef817700a9d3c62c5a9a748d5b93442ba024,op=2) && (true)` | `O59221 (F8460 / op2)` |
| `O8592 (F1227 / V1)` | data pointer | 64 bits | may | C6108 / `callsite(psm-function-sha256-v1-9c596fda66d4ee9d356cb4e2a0cea4d1e52bf87df3aab106c26fe40c1ff90eb2,op=2) && (true)` | `O8589 (F1227 / op1)` |
| `O47065 (F6723 / V2)` | data pointer | 64 bits | may | C561 / `callsite(psm-function-sha256-v1-0e3cb8667dde064abac3791634badb3dec2e96195e440fa05549f3d85c3aa015,op=2) && (true)` | `O3921 (F560 / op2)` |
| `O3328 (F475 / V1)` | data pointer | 64 bits | may | C7206 / `callsite(psm-function-sha256-v1-b853257f6929d957030a45bfa599925d59171f0c0447a8ca3609d76c8c5db6a6,op=2) && (true)` | `O3325 (F475 / op1)` |
| `O30075 (F4296 / V1)` | data pointer | 64 bits | may | C4297 / `callsite(psm-function-sha256-v1-6decff7c37a719b55af34e11c713cad74bf8c8c87f8b14511cc28d47e42fca91,op=2) && (true)` | `O30072 (F4296 / op1)` |
| `O830 (F118 / V2)` | data pointer | 64 bits | may | C119 / `callsite(psm-function-sha256-v1-0302d79935e5f929137f7845cb50d8eaa7d0918e056a668ff93fea7d4641ab04,op=2) && (true)` | `O827 (F118 / op2)` |
| `O64750 (F9249 / V1)` | data pointer | 64 bits | may | C3933 / `callsite(psm-function-sha256-v1-6473ffa553cd761ad116e120f0ae43e3d8e228390e2ee0d8a031468ffeb3e478,op=2) && (true)` | `O64747 (F9249 / op1)` |
| `O50159 (F7165 / V2)` | data pointer | 64 bits | may | C1800 / `callsite(psm-function-sha256-v1-2ee7331e44edb0ab2727e71414344c891ae0ea96dc6820b68072f530c47e07e0,op=2) && (true)` | `O12594 (F1799 / op2)` |
| `O15508 (F2215 / V1)` | data pointer | 64 bits | may | C3716 / `callsite(psm-function-sha256-v1-5f1a2fb0552b0c9935a459ad3a80f06197c5d639f6e26f935a11656208be8ebb,op=2) && (true)` | `O15505 (F2215 / op1)` |
| `O50249 (F7178 / V1)` | data pointer | 64 bits | may | C7179 / `callsite(psm-function-sha256-v1-b79a09ca60b64d1c0234302f4270363975938849d563801dfb4dad0769498ffe,op=2) && (true)` | `O50246 (F7178 / op1)` |
| `O47310 (F6758 / V2)` | data pointer | 64 bits | may | C8930 / `callsite(psm-function-sha256-v1-e5128c577500f62d5ba19af3d9f3da60fe490e78fbadfeaf9da0d6fb787b4633,op=2) && (true)` | `O62515 (F8930 / op2)` |
| `O44628 (F6375 / V1)` | data pointer | 64 bits | may | C6376 / `callsite(psm-function-sha256-v1-a3384eb68cb89fe0baeab68ffc0f3571515bd4a3000fe6907b896906728d0050,op=2) && (true)` | `O44625 (F6375 / op1)` |
| `O29887 (F4269 / V2)` | data pointer | 64 bits | may | C4270 / `callsite(psm-function-sha256-v1-6d4ba42bd74486ea868e796e2d10c80a81835fcc23b78f7e0237da850857fb8b,op=2) && (true)` | `O29884 (F4269 / op2)` |
| `O31874 (F4553 / V1)` | data pointer | 64 bits | may | C6091 / `callsite(psm-function-sha256-v1-9bf082caf5e3423cce26ec4912e4c7fe327325f73f0d757380426db31fa1fc1b,op=2) && (true)` | `O31871 (F4553 / op1)` |
| `O31328 (F4475 / V1)` | data pointer | 64 bits | may | C4476 / `callsite(psm-function-sha256-v1-726c0c96f1c66cd9827c3622381c010f3f4e284c08ddb3d15fb515ce494005ba,op=2) && (true)` | `O31325 (F4475 / op1)` |
| `O15684 (F2240 / V2)` | data pointer | 64 bits | may | C2241 / `callsite(psm-function-sha256-v1-3ab316c7d87b73181d126184b524152931fa0997100beb09ebacdd8a9f38dc1a,op=2) && (true)` | `O15681 (F2240 / op2)` |
| `O34695 (F4956 / V1)` | data pointer | 64 bits | may | C4957 / `callsite(psm-function-sha256-v1-7f3abb76b8688192764a8974a21a9998df038faf262af4099bf21893eefd755a,op=2) && (true)` | `O34692 (F4956 / op1)` |
| `O46785 (F6683 / V2)` | data pointer | 64 bits | may | C6684 / `callsite(psm-function-sha256-v1-ab1670222409179f09411084c393dd0f40b3eb471f10f1cc60952568a02241f1,op=2) && (true)` | `O46782 (F6683 / op2)` |
| `O20870 (F2981 / V1)` | data pointer | 64 bits | may | C2982 / `callsite(psm-function-sha256-v1-4bcfc33b0ec38fed551d0b6d97d8e70dab7f7cab163087eb08470f6c61150459,op=2) && (true)` | `O20867 (F2981 / op1)` |
| `O12394 (F1770 / V2)` | data pointer | 64 bits | may | C1771 / `callsite(psm-function-sha256-v1-2e3cb43a322461cf52fa5eb425c7c626ac72e519c36f1edcf9f76e2f1dcc91a0,op=2) && (true)` | `O12391 (F1770 / op2)` |
| `O66661 (F9522 / V1)` | data pointer | 64 bits | may | C1473 / `callsite(psm-function-sha256-v1-27579d3b6ff33f8d291de97b7dba48830b50350ba0548cbc98f4978bd4eb82ce,op=2) && (true)` | `O66658 (F9522 / op1)` |
| `O10091 (F1441 / V2)` | data pointer | 64 bits | may | C1049 / `callsite(psm-function-sha256-v1-1c038e6502f28f6928438f25ed1fc2a28d501be9248354e8214acdecb78e2993,op=2) && (true)` | `O7337 (F1048 / op2)` |
| `O494 (F70 / V2)` | data pointer | 64 bits | may | C8568 / `callsite(psm-function-sha256-v1-dc28ad44f0e345bdf507aca530b436d1da07a7db9ced7bac4104724abbb1c017,op=2) && (true)` | `O59970 (F8567 / op2)` |
| `O40044 (F5720 / V2)` | data pointer | 64 bits | may | C685 / `callsite(psm-function-sha256-v1-119fff18edc4dbc4705c250d7b98d15191f4d78aa8868187721295a3d550ed44,op=2) && (true)` | `O4789 (F684 / op2)` |
| `O49459 (F7065 / V2)` | data pointer | 64 bits | may | C7066 / `callsite(psm-function-sha256-v1-b49e3ba72714ce90eacc3d26d062072b86a4cc484425ef5f6e3b0d4fef3ade17,op=2) && (true)` | `O49456 (F7065 / op2)` |
| `O44250 (F6321 / V1)` | data pointer | 64 bits | may | C6322 / `callsite(psm-function-sha256-v1-a1d1e37a012e08c939ad51bc66fbf9c5d2bba5c01786620c211b730251b193ce,op=2) && (true)` | `O44247 (F6321 / op1)` |
| `O8530 (F1218 / V2)` | data pointer | 64 bits | may | C1219 / `callsite(psm-function-sha256-v1-209ecaa30284f197d4b521da32829f21194718f191decfd5d90645c4be742b48,op=2) && (true)` | `O8527 (F1218 / op2)` |
| `O6213 (F887 / V2)` | data pointer | 64 bits | may | C3396 / `callsite(psm-function-sha256-v1-56a86ca041ce29b78c8c8de3473814cd08d9ad851aebca1acbfe240dbcae7a61,op=2) && (true)` | `O23766 (F3395 / op2)` |
| `O12702 (F1814 / V2)` | data pointer | 64 bits | may | C1784 / `callsite(psm-function-sha256-v1-2e8f88ff1caa2a846174cd4196901f93954a15c0736f1c1f56d03011685d9b43,op=2) && (true)` | `O12482 (F1783 / op2)` |
| `O2937 (F419 / V2)` | data pointer | 64 bits | may | C6406 / `callsite(psm-function-sha256-v1-a402b6aad5f3e48bc0adb05b77cabc10726ef877630ee1ce045a4023e8a177e4,op=2) && (true)` | `O44836 (F6405 / op2)` |
| `O15536 (F2219 / V1)` | data pointer | 64 bits | may | C231 / `callsite(psm-function-sha256-v1-05bdc3293d5eb2f5f4fef15ae1d37db077475e849416651f0edbbc0d846ab0fd,op=2) && (true)` | `O15533 (F2219 / op1)` |
| `O39358 (F5622 / V2)` | data pointer | 64 bits | may | C5623 / `callsite(psm-function-sha256-v1-8ff658ca53268ccaef45eb98289226ae74397580eea2d2b1fcab619cac93d063,op=2) && (true)` | `O39355 (F5622 / op2)` |
| `O22088 (F3155 / V1)` | data pointer | 64 bits | may | C3156 / `callsite(psm-function-sha256-v1-4fc2f27646d77ab615ea3a5627e5c4f3f26a404ddca98c3871fd7df2f28750aa,op=2) && (true)` | `O22085 (F3155 / op1)` |
| `O62573 (F8938 / V1)` | data pointer | 64 bits | may | C8938 / `callsite(psm-function-sha256-v1-e544b08aed452e3bbb986ae2a32c449eb0b24b792d286dfc104c71f9b6cf8817,op=2) && (true)` | `O62570 (F8938 / op1)` |
| `O21675 (F3096 / V1)` | data pointer | 64 bits | may | C9720 / `callsite(psm-function-sha256-v1-f8925841602c478947fc85edea5aa46a3c84294b0feab9baefa75a11706e16b1,op=2) && (true)` | `O21672 (F3096 / op1)` |
| `O55317 (F7902 / V1)` | data pointer | 64 bits | may | C7903 / `callsite(psm-function-sha256-v1-caae5cb60c5851154c35da81caecd588d4182f454e65e3e2dd8f2251c756c52b,op=2) && (true)` | `O55314 (F7902 / op1)` |
| `O69861 (F9979 / V2)` | data pointer | 64 bits | may | C9979 / `callsite(psm-function-sha256-v1-ffa353fee24f8a7fd23695163c86f8296456767d87a803509f6175566dc89c3e,op=2) && (true)` | `O69858 (F9979 / op2)` |
| `O25875 (F3696 / V1)` | data pointer | 64 bits | may | C3697 / `callsite(psm-function-sha256-v1-5ec923da24a17a43d3bbbf5ae6ea7946bf4d0677d92433adf3db51e0f26c2e4b,op=2) && (true)` | `O25872 (F3696 / op1)` |
| `O39302 (F5614 / V2)` | data pointer | 64 bits | may | C5615 / `callsite(psm-function-sha256-v1-8fd400ecc8e419ccca89cab7c8c7c7cd2c0d9646adc4676da1fd6e4b184fd85a,op=2) && (true)` | `O39299 (F5614 / op2)` |
| `O59630 (F8518 / V2)` | data pointer | 64 bits | may | C8519 / `callsite(psm-function-sha256-v1-daed9e7c7813206189eaaffa5eb04590a747940ccd8d595f80befc284a7a9501,op=2) && (true)` | `O59627 (F8518 / op2)` |
| `O56081 (F8011 / V2)` | data pointer | 64 bits | may | C5953 / `callsite(psm-function-sha256-v1-98718a00face7314ffe127f243051adf34a84b649d1e28161d72d580800eed9c,op=2) && (true)` | `O41665 (F5952 / op2)` |
| `O31048 (F4435 / V1)` | data pointer | 64 bits | may | C9481 / `callsite(psm-function-sha256-v1-f3729d0d6bcf0e5e66e2907599d175437d07ed9d6ad69c8fc5cc56f280e59bce,op=2) && (true)` | `O31045 (F4435 / op1)` |
| `O67628 (F9660 / V2)` | data pointer | 64 bits | may | C110 / `callsite(psm-function-sha256-v1-02cfc4f581245e7bcac1ec713e0f00f61d5036849e8c7c0e11888ac1553a5bc8,op=2) && (true)` | `O764 (F109 / op2)` |
| `O39883 (F5697 / V2)` | data pointer | 64 bits | may | C5698 / `callsite(psm-function-sha256-v1-91b801258ef31ec4629e4fd69159844433e37b19aaf0cabc16aeef39e4c5a8fe,op=2) && (true)` | `O39880 (F5697 / op2)` |
| `O12925 (F1846 / V1)` | data pointer | 64 bits | may | C1847 / `callsite(psm-function-sha256-v1-304b2efed9b256f454847eaa752a5ccedb06379cf45536e8aa9a2fabc2221dc5,op=2) && (true)` | `O12922 (F1846 / op1)` |
| `O15117 (F2159 / V2)` | data pointer | 64 bits | may | C2160 / `callsite(psm-function-sha256-v1-38998070c46234ec5b0a581abea5dace98da62b8a75d3f4f39bb22c04297fb19,op=2) && (true)` | `O15114 (F2159 / op2)` |
| `O3426 (F489 / V1)` | data pointer | 64 bits | may | C3480 / `callsite(psm-function-sha256-v1-58e59fe5b8d3e6321b9a07f9457010c41afa81a944384cbb26b032d683cdb820,op=2) && (true)` | `O3423 (F489 / op1)` |
| `O25630 (F3661 / V1)` | data pointer | 64 bits | may | C3662 / `callsite(psm-function-sha256-v1-5daf84ee9938baa2839e627d827445f5a4f832dbb9e312ea1b580212bd03abe6,op=2) && (true)` | `O25627 (F3661 / op1)` |
| `O48339 (F6905 / V2)` | data pointer | 64 bits | may | C6906 / `callsite(psm-function-sha256-v1-b03cc77b1e3dcf34a5e30ec888b22b5b4cba907ed007c8682dc6005a77ab80fb,op=2) && (true)` | `O48336 (F6905 / op2)` |
| `O69804 (F9971 / V1)` | data pointer | 64 bits | may | C986 / `callsite(psm-function-sha256-v1-1a942fef2bdcefdf24a21d2ad2f054dcb7b24e386a0c487f8d55ebc8a10e4ef6,op=2) && (true)` | `O69801 (F9971 / op1)` |
| `O68622 (F9802 / V2)` | data pointer | 64 bits | may | C9802 / `callsite(psm-function-sha256-v1-fa88bca9f7d227ebafbe6e6e8eeac77d95096532e7d8e3461a42bba5e5493a2e,op=2) && (true)` | `O68619 (F9802 / op2)` |
| `O40295 (F5756 / V1)` | data pointer | 64 bits | may | C6123 / `callsite(psm-function-sha256-v1-9cccac3345eea91de7a294ab620c8c635369fc3be92478815d57053caf0338ad,op=2) && (true)` | `O40292 (F5756 / op1)` |
| `O33141 (F4734 / V1)` | data pointer | 64 bits | may | C4735 / `callsite(psm-function-sha256-v1-791a3a52d9827256589965445686390a39fe4060013a9bc4d6e0e587427f4cb0,op=2) && (true)` | `O33138 (F4734 / op1)` |
| `O41206 (F5886 / V2)` | data pointer | 64 bits | may | C9551 / `callsite(psm-function-sha256-v1-f4fc2e923812610a59e469f115b31c68ed9b39b42494f872932c00fec0500f47,op=2) && (true)` | `O66862 (F9551 / op2)` |
| `O24091 (F3441 / V2)` | data pointer | 64 bits | may | C3442 / `callsite(psm-function-sha256-v1-57f372724dbb783afa9413f01faeca75b0b8fc37aac936638a41ae953490ed06,op=2) && (true)` | `O24088 (F3441 / op2)` |
| `O37895 (F5413 / V2)` | data pointer | 64 bits | may | C5414 / `callsite(psm-function-sha256-v1-8a5914b799ebade2b9ed9e493463b0d08222601f3b88fae3a7486b150c3e62b8,op=2) && (true)` | `O37892 (F5413 / op2)` |
| `O13135 (F1876 / V1)` | data pointer | 64 bits | may | C1868 / `callsite(psm-function-sha256-v1-30de0fc34a7b07b229a6717b81db320e0de0270c244ed3782f0fe34c915beaf7,op=2) && (true)` | `O13132 (F1876 / op1)` |
| `O8117 (F1159 / V2)` | data pointer | 64 bits | may | C5258 / `callsite(psm-function-sha256-v1-865112cf0d1ee5740ac3901fe4421c014fba9e1c85f3ef3cbff502cef02ef0f7,op=2) && (true)` | `O36800 (F5257 / op2)` |
| `O5604 (F800 / V2)` | data pointer | 64 bits | may | C7304 / `callsite(psm-function-sha256-v1-bac08a57d2e0f5f87eb4ca5a04742399fcd80be72d41590db58764c0ab043aa9,op=2) && (true)` | `O51122 (F7303 / op2)` |
| `O44782 (F6397 / V1)` | data pointer | 64 bits | may | C6398 / `callsite(psm-function-sha256-v1-a3dacc966c7b6441ac9c00f7d77843b2966ddbbdf1dbe87790e83401e465de39,op=2) && (true)` | `O44779 (F6397 / op1)` |
| `O30390 (F4341 / V1)` | data pointer | 64 bits | may | C9454 / `callsite(psm-function-sha256-v1-f2d2a807f4d50258c8cf9e0da37ef7e9098e583dc809cb039b1c925c817ccf94,op=2) && (true)` | `O30387 (F4341 / op1)` |
| `O49521 (F7074 / V1)` | data pointer | 64 bits | may | C7075 / `callsite(psm-function-sha256-v1-b50f2ba93430d9e2d1ed26f221ee6130250a0aee4f066056e9dd70f181b1d22f,op=2) && (true)` | `O49518 (F7074 / op1)` |
| `O8600 (F1228 / V2)` | data pointer | 64 bits | may | C2204 / `callsite(psm-function-sha256-v1-39c6622af98ec05e9fb87e7567fe385161fbb7b30b22d669c0237eecdc6abe2e,op=2) && (true)` | `O15422 (F2203 / op2)` |
| `O12785 (F1826 / V1)` | data pointer | 64 bits | may | C1827 / `callsite(psm-function-sha256-v1-2f9c0d6ef161c3c0fd181d7488ae957d1cb27ca307a881c8472d4244b681cd82,op=2) && (true)` | `O12782 (F1826 / op1)` |
| `O11596 (F1656 / V2)` | data pointer | 64 bits | may | C1753 / `callsite(psm-function-sha256-v1-2de6be1fe6fae2b90931e394965c3d5c8cd37970291a79002b025b78c10569c5,op=2) && (true)` | `O12265 (F1752 / op2)` |
| `O2482 (F354 / V2)` | data pointer | 64 bits | may | C7666 / `callsite(psm-function-sha256-v1-c3ef421ec36d1e1a91000d16613321180f85bdaf53b123462e39c4893c06a592,op=2) && (true)` | `O53656 (F7665 / op2)` |
| `O47729 (F6818 / V1)` | data pointer | 64 bits | may | C6819 / `callsite(psm-function-sha256-v1-ae32b1733796b0151f33bcd6d32e4c2b3164baff472a0160b1bc5b7b4e74e1b0,op=2) && (true)` | `O47726 (F6818 / op1)` |
| `O41829 (F5975 / V2)` | data pointer | 64 bits | may | C5976 / `callsite(psm-function-sha256-v1-990a02b92a1bfaf9cbd7890f7e3ff0139c2130fe2477ab89ab10790c9443b38c,op=2) && (true)` | `O41826 (F5975 / op2)` |
| `O19267 (F2752 / V1)` | data pointer | 64 bits | may | C2753 / `callsite(psm-function-sha256-v1-471addca382b0af25f0badb9c85cea3b41b13cfe70bb8b13cd75567330c5e8e8,op=2) && (true)` | `O19264 (F2752 / op1)` |
| `O17322 (F2474 / V2)` | data pointer | 64 bits | may | C2475 / `callsite(psm-function-sha256-v1-40c9ee986ac88cd1d9d61f1cc43d761475e908a43ffaf14c9869d88689a96313,op=2) && (true)` | `O17319 (F2474 / op2)` |
| `O27359 (F3908 / V1)` | data pointer | 64 bits | may | C3909 / `callsite(psm-function-sha256-v1-63ee605208dd801e881d03a34f6a148e398f684559d14078524cd751205e56ae,op=2) && (true)` | `O27356 (F3908 / op1)` |
| `O62084 (F8868 / V2)` | data pointer | 64 bits | may | C3517 / `callsite(psm-function-sha256-v1-59976f906eea9d7295a7325585832885bfa5ebe7eefd6c4a0452d31ff82239d3,op=2) && (true)` | `O24613 (F3516 / op2)` |
| `O46567 (F6652 / V1)` | data pointer | 64 bits | may | C6575 / `callsite(psm-function-sha256-v1-a8552fe14c354463451dc71b42bea084a3c7daa26943d4c50d526f8a79d5d4c8,op=2) && (true)` | `O46564 (F6652 / op1)` |
| `O62006 (F8857 / V1)` | data pointer | 64 bits | may | C8857 / `callsite(psm-function-sha256-v1-e37edd040f80d49250b2806c1682ea94eb941a8c54b223df936a3343223b01fd,op=2) && (true)` | `O62003 (F8857 / op1)` |
| `O67089 (F9583 / V2)` | data pointer | 64 bits | may | C9583 / `callsite(psm-function-sha256-v1-f5d38c26a6e5021ef33ee44338b64da06d31a51f321e7b22144dae0e2d71994f,op=2) && (true)` | `O67086 (F9583 / op2)` |
| `O8123 (F1160 / V1)` | data pointer | 64 bits | may | C1161 / `callsite(psm-function-sha256-v1-1ecb43af7de73dc2282829016cd86d93b9ffbc697d611e7064166b1e64a853ee,op=2) && (true)` | `O8120 (F1160 / op1)` |
| `O52329 (F7475 / V2)` | data pointer | 64 bits | may | C5854 / `callsite(psm-function-sha256-v1-95e9e64caa8a42141c3168304cecd8c82a46da65d8d18263f5b4c17b9f149cc8,op=2) && (true)` | `O40972 (F5853 / op2)` |
| `O61114 (relay_9999 / V1)` | data pointer | 64 bits | may | C5515 / `callsite(psm-function-sha256-v1-8d0f618fb5bc0f04789e835e7368f52f394a034b4b1b89bac1691deabf5152ee,op=2) && (true)` | `O61110 (relay_9999 / op1)` |

_Showing 128 evenly sampled rows out of 49999; model counts and test assertions cover the complete result._

## Invocation-context field views

Each row keeps the callee's local observation and shows a caller-relative field row only when an exact, unguarded constant address adjustment can be composed through that callsite; certainty never exceeds the call binding. Guarded, computed, or ambiguous routes remain unprojected.

| Callee field observation | Caller field view | Call binding | Invocation context |
|---|---|---|---|
| relay_9999 O2 / G0 +0x10 / 4 bytes | — | function F5514 O2 -> relay_9999 O4 | C5515 / function F5514 / `callsite(psm-function-sha256-v1-8d0f618fb5bc0f04789e835e7368f52f394a034b4b1b89bac1691deabf5152ee,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C78 | 0 | yes | F77 | O17490 | - | - | No typed atoms | - | - | - | - |
| C157 | 0 | yes | F156 | O31630 | - | - | No typed atoms | - | - | - | - |
| C236 | 0 | yes | F235 | O69259 | - | - | No typed atoms | - | - | - | - |
| C314 | 0 | yes | F313 | O69560 | - | - | No typed atoms | - | - | - | - |
| C393 | 0 | yes | F392 | O28396 | - | - | No typed atoms | - | - | - | - |
| C472 | 0 | yes | F471 | O31280 | - | - | No typed atoms | - | - | - | - |
| C551 | 0 | yes | F550 | O52938 | - | - | No typed atoms | - | - | - | - |
| C629 | 0 | yes | F628 | O42025 | - | - | No typed atoms | - | - | - | - |
| C708 | 0 | yes | F707 | O30902 | - | - | No typed atoms | - | - | - | - |
| C787 | 0 | yes | F786 | O63645 | - | - | No typed atoms | - | - | - | - |
| C866 | 0 | yes | F865 | O16643 | - | - | No typed atoms | - | - | - | - |
| C944 | 0 | yes | F943 | O25351 | - | - | No typed atoms | - | - | - | - |
| C1023 | 0 | yes | F1022 | O56774 | - | - | No typed atoms | - | - | - | - |
| C1102 | 0 | yes | F1101 | O22089 | - | - | No typed atoms | - | - | - | - |
| C1181 | 0 | yes | F1180 | O7480 | - | - | No typed atoms | - | - | - | - |
| C1259 | 0 | yes | F1258 | O1075 | - | - | No typed atoms | - | - | - | - |
| C1338 | 0 | yes | F1337 | O44356 | - | - | No typed atoms | - | - | - | - |
| C1417 | 0 | yes | F1416 | O27542 | - | - | No typed atoms | - | - | - | - |
| C1496 | 0 | yes | F1495 | O11925 | - | - | No typed atoms | - | - | - | - |
| C1574 | 0 | yes | F1573 | O29012 | - | - | No typed atoms | - | - | - | - |
| C1653 | 0 | yes | F1652 | O22999 | - | - | No typed atoms | - | - | - | - |
| C1732 | 0 | yes | F1731 | O8733 | - | - | No typed atoms | - | - | - | - |
| C1811 | 0 | yes | F1810 | O61720 | - | - | No typed atoms | - | - | - | - |
| C1889 | 0 | yes | F1888 | O11806 | - | - | No typed atoms | - | - | - | - |
| C1968 | 0 | yes | F1967 | O68188 | - | - | No typed atoms | - | - | - | - |
| C2047 | 0 | yes | F2046 | O1929 | - | - | No typed atoms | - | - | - | - |
| C2125 | 0 | yes | F2124 | O35858 | - | - | No typed atoms | - | - | - | - |
| C2204 | 0 | yes | F2203 | O8600 | - | - | No typed atoms | - | - | - | - |
| C2283 | 0 | yes | F2282 | O9195 | - | - | No typed atoms | - | - | - | - |
| C2362 | 0 | yes | F2361 | O49277 | - | - | No typed atoms | - | - | - | - |
| C2440 | 0 | yes | F2439 | O48899 | - | - | No typed atoms | - | - | - | - |
| C2519 | 0 | yes | F2518 | O28508 | - | - | No typed atoms | - | - | - | - |
| C2598 | 0 | yes | F2597 | O68650 | - | - | No typed atoms | - | - | - | - |
| C2677 | 0 | yes | F2676 | O508 | - | - | No typed atoms | - | - | - | - |
| C2755 | 0 | yes | F2754 | O49284 | - | - | No typed atoms | - | - | - | - |
| C2834 | 0 | yes | F2833 | O69399 | - | - | No typed atoms | - | - | - | - |
| C2913 | 0 | yes | F2912 | O62238 | - | - | No typed atoms | - | - | - | - |
| C2992 | 0 | yes | F2991 | O13927 | - | - | No typed atoms | - | - | - | - |
| C3070 | 0 | yes | F3069 | O63841 | - | - | No typed atoms | - | - | - | - |
| C3149 | 0 | yes | F3148 | O53512 | - | - | No typed atoms | - | - | - | - |
| C3228 | 0 | yes | F3227 | O62287 | - | - | No typed atoms | - | - | - | - |
| C3307 | 0 | yes | F3306 | O5065 | - | - | No typed atoms | - | - | - | - |
| C3385 | 0 | yes | F3384 | O38973 | - | - | No typed atoms | - | - | - | - |
| C3464 | 0 | yes | F3463 | O58818 | - | - | No typed atoms | - | - | - | - |
| C3543 | 0 | yes | F3542 | O50229 | - | - | No typed atoms | - | - | - | - |
| C3622 | 0 | yes | F3621 | O9979 | - | - | No typed atoms | - | - | - | - |
| C3700 | 0 | yes | F3699 | O48178 | - | - | No typed atoms | - | - | - | - |
| C3779 | 0 | yes | F3778 | O35312 | - | - | No typed atoms | - | - | - | - |
| C3858 | 0 | yes | F3857 | O8572 | - | - | No typed atoms | - | - | - | - |
| C3937 | 0 | yes | F3936 | O19667 | - | - | No typed atoms | - | - | - | - |
| C4015 | 0 | yes | F4014 | O21732 | - | - | No typed atoms | - | - | - | - |
| C4094 | 0 | yes | F4093 | O62553 | - | - | No typed atoms | - | - | - | - |
| C4173 | 0 | yes | F4172 | O67817 | - | - | No typed atoms | - | - | - | - |
| C4251 | 0 | yes | F4250 | O24749 | - | - | No typed atoms | - | - | - | - |
| C4330 | 0 | yes | F4329 | O14256 | - | - | No typed atoms | - | - | - | - |
| C4409 | 0 | yes | F4408 | O20514 | - | - | No typed atoms | - | - | - | - |
| C4488 | 0 | yes | F4487 | O44447 | - | - | No typed atoms | - | - | - | - |
| C4566 | 0 | yes | F4565 | O69210 | - | - | No typed atoms | - | - | - | - |
| C4645 | 0 | yes | F4644 | O9307 | - | - | No typed atoms | - | - | - | - |
| C4724 | 0 | yes | F4723 | O60631 | - | - | No typed atoms | - | - | - | - |
| C4803 | 0 | yes | F4802 | O28102 | - | - | No typed atoms | - | - | - | - |
| C4881 | 0 | yes | F4880 | O66760 | - | - | No typed atoms | - | - | - | - |
| C4960 | 0 | yes | F4959 | O64254 | - | - | No typed atoms | - | - | - | - |
| C5039 | 0 | yes | F5038 | O62462 | - | - | No typed atoms | - | - | - | - |
| C5118 | 0 | yes | F5117 | O39869 | - | - | No typed atoms | - | - | - | - |
| C5196 | 0 | yes | F5195 | O7760 | - | - | No typed atoms | - | - | - | - |
| C5275 | 0 | yes | F5274 | O10819 | - | - | No typed atoms | - | - | - | - |
| C5354 | 0 | yes | F5353 | O47121 | - | - | No typed atoms | - | - | - | - |
| C5433 | 0 | yes | F5432 | O39708 | - | - | No typed atoms | - | - | - | - |
| C5511 | 0 | yes | F5510 | O16587 | - | - | No typed atoms | - | - | - | - |
| C5590 | 0 | yes | F5589 | O45658 | - | - | No typed atoms | - | - | - | - |
| C5669 | 0 | yes | F5668 | O63316 | - | - | No typed atoms | - | - | - | - |
| C5748 | 0 | yes | F5747 | O6206 | - | - | No typed atoms | - | - | - | - |
| C5826 | 0 | yes | F5825 | O49634 | - | - | No typed atoms | - | - | - | - |
| C5905 | 0 | yes | F5904 | O7095 | - | - | No typed atoms | - | - | - | - |
| C5984 | 0 | yes | F5983 | O29593 | - | - | No typed atoms | - | - | - | - |
| C6062 | 0 | yes | F6061 | O64387 | - | - | No typed atoms | - | - | - | - |
| C6141 | 0 | yes | F6140 | O32582 | - | - | No typed atoms | - | - | - | - |
| C6220 | 0 | yes | F6219 | O13598 | - | - | No typed atoms | - | - | - | - |
| C6299 | 0 | yes | F6298 | O55045 | - | - | No typed atoms | - | - | - | - |
| C6377 | 0 | yes | F6376 | O31840 | - | - | No typed atoms | - | - | - | - |
| C6456 | 0 | yes | F6455 | O9097 | - | - | No typed atoms | - | - | - | - |
| C6535 | 0 | yes | F6534 | O655 | - | - | No typed atoms | - | - | - | - |
| C6614 | 0 | yes | F6613 | O34493 | - | - | No typed atoms | - | - | - | - |
| C6692 | 0 | yes | F6691 | O1334 | - | - | No typed atoms | - | - | - | - |
| C6771 | 0 | yes | F6770 | O16069 | - | - | No typed atoms | - | - | - | - |
| C6850 | 0 | yes | F6849 | O22131 | - | - | No typed atoms | - | - | - | - |
| C6929 | 0 | yes | F6928 | O62112 | - | - | No typed atoms | - | - | - | - |
| C7007 | 0 | yes | F7006 | O43502 | - | - | No typed atoms | - | - | - | - |
| C7086 | 0 | yes | F7085 | O17175 | - | - | No typed atoms | - | - | - | - |
| C7165 | 0 | yes | F7164 | O10000 | - | - | No typed atoms | - | - | - | - |
| C7244 | 0 | yes | F7243 | O15782 | - | - | No typed atoms | - | - | - | - |
| C7322 | 0 | yes | F7321 | O37251 | - | - | No typed atoms | - | - | - | - |
| C7401 | 0 | yes | F7400 | O39743 | - | - | No typed atoms | - | - | - | - |
| C7480 | 0 | yes | F7479 | O25687 | - | - | No typed atoms | - | - | - | - |
| C7559 | 0 | yes | F7558 | O56179 | - | - | No typed atoms | - | - | - | - |
| C7637 | 0 | yes | F7636 | O7410 | - | - | No typed atoms | - | - | - | - |
| C7716 | 0 | yes | F7715 | O53862 | - | - | No typed atoms | - | - | - | - |
| C7795 | 0 | yes | F7794 | O60925 | - | - | No typed atoms | - | - | - | - |
| C7874 | 0 | yes | F7873 | O67733 | - | - | No typed atoms | - | - | - | - |
| C7952 | 0 | yes | F7951 | O3399 | - | - | No typed atoms | - | - | - | - |
| C8031 | 0 | yes | F8030 | O34409 | - | - | No typed atoms | - | - | - | - |
| C8110 | 0 | yes | F8109 | O55290 | - | - | No typed atoms | - | - | - | - |
| C8188 | 0 | yes | F8187 | O13024 | - | - | No typed atoms | - | - | - | - |
| C8267 | 0 | yes | F8266 | O54058 | - | - | No typed atoms | - | - | - | - |
| C8346 | 0 | yes | F8345 | O40891 | - | - | No typed atoms | - | - | - | - |
| C8425 | 0 | yes | F8424 | O12023 | - | - | No typed atoms | - | - | - | - |
| C8503 | 0 | yes | F8502 | O48150 | - | - | No typed atoms | - | - | - | - |
| C8582 | 0 | yes | F8581 | O25470 | - | - | No typed atoms | - | - | - | - |
| C8661 | 0 | yes | F8660 | O51804 | - | - | No typed atoms | - | - | - | - |
| C8740 | 0 | yes | F8740 | O67096 | - | - | No typed atoms | - | - | - | - |
| C8818 | 0 | yes | F8818 | O49228 | - | - | No typed atoms | - | - | - | - |
| C8897 | 0 | yes | F8897 | O2769 | - | - | No typed atoms | - | - | - | - |
| C8976 | 0 | yes | F8976 | O56396 | - | - | No typed atoms | - | - | - | - |
| C9055 | 0 | yes | F9055 | O55262 | - | - | No typed atoms | - | - | - | - |
| C9133 | 0 | yes | F9133 | O8929 | - | - | No typed atoms | - | - | - | - |
| C9212 | 0 | yes | F9212 | O51650 | - | - | No typed atoms | - | - | - | - |
| C9291 | 0 | yes | F9291 | O60533 | - | - | No typed atoms | - | - | - | - |
| C9370 | 0 | yes | F9370 | O56501 | - | - | No typed atoms | - | - | - | - |
| C9448 | 0 | yes | F9448 | O16146 | - | - | No typed atoms | - | - | - | - |
| C9527 | 0 | yes | F9527 | O21935 | - | - | No typed atoms | - | - | - | - |
| C9606 | 0 | yes | F9606 | O44377 | - | - | No typed atoms | - | - | - | - |
| C9685 | 0 | yes | F9685 | O40688 | - | - | No typed atoms | - | - | - | - |
| C9763 | 0 | yes | F9763 | O49053 | - | - | No typed atoms | - | - | - | - |
| C9842 | 0 | yes | F9842 | O35984 | - | - | No typed atoms | - | - | - | - |
| C9921 | 0 | yes | F9921 | O28746 | - | - | No typed atoms | - | - | - | - |

_Showing 128 evenly sampled rows out of 10001; model counts and test assertions cover the complete result._

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 128 evenly sampled relations out of 50006; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O816["F116 / V2"]
  O1117["F159 / V2"]
  O2188["F312 / V2"]
  O2201["F314 / V1"]
  O2202["F314 / V2"]
  O2335["F333 / V2"]
  O2377["F339 / V2"]
  O2747["F392 / V1"]
  O2748["F392 / V2"]
  O3567["F509 / V2"]
  O3875["F553 / V2"]
  O4330["F618 / V2"]
  O4876["F696 / V2"]
  O4946["F706 / V2"]
  O4959["F708 / V1"]
  O4960["F708 / V2"]
  O5233["F747 / V2"]
  O5505["F786 / V1"]
  O5506["F786 / V2"]
  O6325["F903 / V2"]
  O6626["F946 / V2"]
  O7704["F1100 / V2"]
  O7717["F1102 / V1"]
  O7718["F1102 / V2"]
  O8263["F1180 / V1"]
  O8264["F1180 / V2"]
  O8544["F1220 / V2"]
  O9020["F1288 / V2"]
  O9083["F1297 / V2"]
  O9307["F1329 / V2"]
  O9384["F1340 / V2"]
  O9510["F1358 / V2"]
  O9678["F1382 / V2"]
  O10462["F1494 / V2"]
  O10475["F1496 / V1"]
  O10476["F1496 / V2"]
  O11014["F1573 / V1"]
  O11015["F1573 / V2"]
  O11505["F1643 / V2"]
  O11589["F1655 / V2"]
  O11841["F1691 / V2"]
  O12044["F1720 / V2"]
  O12142["F1734 / V2"]
  O13024["F1860 / V2"]
  O13045["F1863 / V2"]
  O13213["F1887 / V2"]
  O13226["F1889 / V1"]
  O13227["F1889 / V2"]
  O13577["F1939 / V2"]
  O13598["F1942 / V2"]
  O13772["F1967 / V1"]
  O13773["F1967 / V2"]
  O14592["F2084 / V2"]
  O14900["F2128 / V2"]
  O15292["F2184 / V2"]
  O15740["F2248 / V2"]
  O15859["F2265 / V2"]
  O15971["F2281 / V2"]
  O15984["F2283 / V1"]
  O15985["F2283 / V2"]
  O16530["F2361 / V1"]
  O16531["F2361 / V2"]
  O17350["F2478 / V2"]
  O17651["F2521 / V2"]
  O17903["F2557 / V2"]
  O18729["F2675 / V2"]
  O18742["F2677 / V1"]
  O18743["F2677 / V2"]
  O19288["F2755 / V1"]
  O19289["F2755 / V2"]
  O20108["F2872 / V2"]
  O20409["F2915 / V2"]
  O21487["F3069 / V2"]
  O21500["F3071 / V1"]
  O21501["F3071 / V2"]
  O22039["F3148 / V1"]
  O22040["F3148 / V2"]
  O22866["F3266 / V2"]
  O23153["F3307 / V2"]
  O23167["F3309 / V2"]
  O23216["F3316 / V2"]
  O24238["F3462 / V2"]
  O24251["F3464 / V1"]
  O24252["F3464 / V2"]
  O24749["F3535 / V2"]
  O24797["F3542 / V1"]
  O24798["F3542 / V2"]
  O25330["F3618 / V2"]
  O25470["F3638 / V2"]
  O25617["F3659 / V2"]
  O25785["F3683 / V2"]
  O25925["F3703 / V2"]
  O26996["F3856 / V2"]
  O27009["F3858 / V1"]
  O27010["F3858 / V2"]
  O27555["F3936 / V1"]
  O27556["F3936 / V2"]
  O28375["F4053 / V2"]
  O28676["F4096 / V2"]
  O29754["F4250 / V2"]
  O29767["F4252 / V1"]
  O29768["F4252 / V2"]
  O30313["F4330 / V1"]
  O30314["F4330 / V2"]
  O31133["F4447 / V2"]
  O31287["F4469 / V2"]
  O31434["F4490 / V2"]
  O31735["F4533 / V2"]
  O32232["F4604 / V2"]
  O32463["F4637 / V2"]
  O32512["F4644 / V2"]
  O32525["F4646 / V1"]
  O32526["F4646 / V2"]
  O32799["F4685 / V2"]
  O33064["F4723 / V1"]
  O33065["F4723 / V2"]
  O33226["F4746 / V2"]
  O33891["F4841 / V2"]
  O34192["F4884 / V2"]
  O34402["F4914 / V2"]
  O35263["F5037 / V2"]
  O35276["F5039 / V1"]
  O35277["F5039 / V2"]
  O35424["F5060 / V2"]
  O35487["F5069 / V2"]
  O35822["F5117 / V1"]
  O35823["F5117 / V2"]
  O36642["F5234 / V2"]
  O36950["F5278 / V2"]
  O38021["F5431 / V2"]
  O38034["F5433 / V1"]
  O38035["F5433 / V2"]
  O38580["F5511 / V1"]
  O38581["F5511 / V2"]
  O39400["F5628 / V2"]
  O39701["F5671 / V2"]
  O39743["F5677 / V2"]
  O40702["F5814 / V2"]
  O40779["F5825 / V2"]
  O40792["F5827 / V1"]
  O40793["F5827 / V2"]
  O41338["F5905 / V1"]
  O41339["F5905 / V2"]
  O41633["F5947 / V2"]
  O42088["F6012 / V2"]
  O42158["F6022 / V2"]
  O42263["F6037 / V2"]
  O42326["F6046 / V2"]
  O42459["F6065 / V2"]
  O42578["F6082 / V2"]
  O43502["F6214 / V2"]
  O43537["F6219 / V2"]
  O43550["F6221 / V1"]
  O43551["F6221 / V2"]
  O44089["F6298 / V1"]
  O44090["F6298 / V2"]
  O44132["F6304 / V2"]
  O44559["F6365 / V2"]
  O44909["F6415 / V2"]
  O45217["F6459 / V2"]
  O46288["F6612 / V2"]
  O46301["F6614 / V1"]
  O46302["F6614 / V2"]
  O46847["F6692 / V1"]
  O46848["F6692 / V2"]
  O47667["F6809 / V2"]
  O47751["F6821 / V2"]
  O47975["F6853 / V2"]
  O48402["F6914 / V2"]
  O48451["F6921 / V2"]
  O49046["F7006 / V2"]
  O49053["F7007 / V2"]
  O49059["F7008 / V1"]
  O49060["F7008 / V2"]
  O49605["F7086 / V1"]
  O49606["F7086 / V2"]
  O49634["F7090 / V2"]
  O50425["F7203 / V2"]
  O50460["F7208 / V2"]
  O50726["F7246 / V2"]
  O51755["F7393 / V2"]
  O51804["F7400 / V2"]
  O51817["F7402 / V1"]
  O51818["F7402 / V2"]
  O51958["F7422 / V2"]
  O52007["F7429 / V2"]
  O52363["F7480 / V1"]
  O52364["F7480 / V2"]
  O53183["F7597 / V2"]
  O53484["F7640 / V2"]
  O54562["F7794 / V2"]
  O54575["F7796 / V1"]
  O54576["F7796 / V2"]
  O55017["F7859 / V2"]
  O55024["F7860 / V2"]
  O55114["F7873 / V1"]
  O55115["F7873 / V2"]
  O55934["F7990 / V2"]
  O56242["F8034 / V2"]
  O56396["F8056 / V2"]
  O56501["F8071 / V2"]
  O57313["F8187 / V2"]
  O57326["F8189 / V1"]
  O57327["F8189 / V2"]
  O57872["F8267 / V1"]
  O57873["F8267 / V2"]
  O58692["F8384 / V2"]
  O59000["F8428 / V2"]
  O60071["F8581 / V2"]
  O60084["F8583 / V1"]
  O60085["F8583 / V2"]
  O60302["F8614 / V2"]
  O60323["F8617 / V2"]
  O60630["F8661 / V1"]
  O60631["F8661 / V2"]
  O60638["F8662 / V2"]
  O60806["F8686 / V2"]
  O60925["F8703 / V2"]
  O61114["F8730 / V1"]
  O61117["F8730 / V4"]
  O61342["F8762 / V2"]
  O61461["F8779 / V2"]
  O61664["F8808 / V2"]
  O61762["F8822 / V2"]
  O62840["F8976 / V2"]
  O62853["F8978 / V1"]
  O62854["F8978 / V2"]
  O62882["F8982 / V2"]
  O63218["F9030 / V2"]
  O63364["F9051 / V1"]
  O63365["F9051 / V2"]
  O63386["F9054 / V2"]
  O63841["F9119 / V2"]
  O63995["F9141 / V2"]
  O64219["F9173 / V2"]
  O64520["F9216 / V2"]
  O65171["F9309 / V2"]
  O65318["F9330 / V2"]
  O65598["F9370 / V2"]
  O65611["F9372 / V1"]
  O65612["F9372 / V2"]
  O66115["F9444 / V1"]
  O66116["F9444 / V2"]
  O66704["F9528 / V2"]
  O66963["F9565 / V2"]
  O66970["F9566 / V2"]
  O67278["F9610 / V2"]
  O68349["F9763 / V2"]
  O68362["F9765 / V1"]
  O68363["F9765 / V2"]
  O68873["F9838 / V1"]
  O68874["F9838 / V2"]
  O69728["F9960 / V2"]
  O61117 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O61111| O61114
  O2748 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2744| O2747
  O5506 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O5502| O5505
  O8264 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8260| O8263
  O11015 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11011| O11014
  O13773 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13769| O13772
  O16531 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O16527| O16530
  O19289 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O19285| O19288
  O22040 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O22036| O22039
  O24798 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O24794| O24797
  O27556 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O27552| O27555
  O30314 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O30310| O30313
  O33065 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O33061| O33064
  O35823 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O35819| O35822
  O38581 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O38577| O38580
  O41339 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O41335| O41338
  O44090 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O44086| O44089
  O46848 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O46844| O46847
  O49606 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O49602| O49605
  O52364 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O52360| O52363
  O55115 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O55111| O55114
  O57873 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O57869| O57872
  O60631 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O60627| O60630
  O63365 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O63361| O63364
  O66116 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O66112| O66115
  O68874 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O68870| O68873
  O816 -.->|call argument / call argument transfer / 0..64 to 0..64 / c117 / boundary O813| O12044
  O2188 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c313 / boundary O2185| O8544
  O3567 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c510 / boundary O3564| O32463
  O4946 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c707 / boundary O4943| O47751
  O6325 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c904 / boundary O6322| O65318
  O7704 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1101 / boundary O7701| O2335
  O9083 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1298 / boundary O9080| O51755
  O10462 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1495 / boundary O10459| O31735
  O11841 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1692 / boundary O11838| O42263
  O13213 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1888 / boundary O13210| O32232
  O14592 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2085 / boundary O14589| O66704
  O15971 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2282 / boundary O15968| O9510
  O17350 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2479 / boundary O17347| O61664
  O18729 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2676 / boundary O18726| O63995
  O20108 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2873 / boundary O20105| O24238
  O21487 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3070 / boundary O21484| O63841
  O22866 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3267 / boundary O22863| O11589
  O24238 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3463 / boundary O24235| O15740
  O25617 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3660 / boundary O25614| O61342
  O26996 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3857 / boundary O26993| O40702
  O28375 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4054 / boundary O28372| O17903
  O29754 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4251 / boundary O29751| O24749
  O31133 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4448 / boundary O31130| O11505
  O32512 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4645 / boundary O32509| O9307
  O33891 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4842 / boundary O33888| O44132
  O35263 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5038 / boundary O35260| O60806
  O36642 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5235 / boundary O36639| O2377
  O38021 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5432 / boundary O38018| O60302
  O39400 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5629 / boundary O39397| O66963
  O40779 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5826 / boundary O40776| O49634
  O42158 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6023 / boundary O42155| O62882
  O43537 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6220 / boundary O43534| O13598
  O44909 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6416 / boundary O44906| O25330
  O46288 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6613 / boundary O46285| O13045
  O47667 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6810 / boundary O47664| O48402
  O49046 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7007 / boundary O49043| O43502
  O50425 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7204 / boundary O50422| O51958
  O51804 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7401 / boundary O51801| O39743
  O53183 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7598 / boundary O53180| O32799
  O54562 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7795 / boundary O54559| O60925
  O55934 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7991 / boundary O55931| O9020
  O57313 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8188 / boundary O57310| O13024
  O58692 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8385 / boundary O58689| O9678
  O60071 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8582 / boundary O60068| O25470
  O61461 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8779 / boundary O61458| O42326
  O62840 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8976 / boundary O62837| O56396
  O64219 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9173 / boundary O64216| O25785
  O65598 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9370 / boundary O65595| O56501
  O66970 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9566 / boundary O66967| O44559
  O68349 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9763 / boundary O68346| O49053
  O69728 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9960 / boundary O69725| O52007
  O2202 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2198| O2201
  O4960 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O4956| O4959
  O7718 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O7714| O7717
  O10476 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O10472| O10475
  O13227 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O13223| O13226
  O15985 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O15981| O15984
  O18743 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O18739| O18742
  O21501 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O21497| O21500
  O24252 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O24248| O24251
  O27010 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O27006| O27009
  O29768 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O29764| O29767
  O32526 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O32522| O32525
  O35277 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O35273| O35276
  O38035 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O38031| O38034
  O40793 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O40789| O40792
  O43551 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O43547| O43550
  O46302 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O46298| O46301
  O49060 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O49056| O49059
  O51818 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O51814| O51817
  O54576 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O54572| O54575
  O57327 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O57323| O57326
  O60085 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O60081| O60084
  O62854 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O62850| O62853
  O65612 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O65608| O65611
  O68363 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O68359| O68362
  O1117 -.->|same object / call argument transfer / 0..64 to 0..64 / c160 / boundary O1114| O35424
  O3875 -.->|same object / call argument transfer / 0..64 to 0..64 / c554 / boundary O3872| O15859
  O6626 -.->|same object / call argument transfer / 0..64 to 0..64 / c947 / boundary O6623| O50460
  O9384 -.->|same object / call argument transfer / 0..64 to 0..64 / c1341 / boundary O9381| O35487
  O12142 -.->|same object / call argument transfer / 0..64 to 0..64 / c1735 / boundary O12139| O60638
  O14900 -.->|same object / call argument transfer / 0..64 to 0..64 / c2129 / boundary O14897| O63218
  O17651 -.->|same object / call argument transfer / 0..64 to 0..64 / c2522 / boundary O17648| O55017
  O20409 -.->|same object / call argument transfer / 0..64 to 0..64 / c2916 / boundary O20406| O63386
  O23167 -.->|same object / call argument transfer / 0..64 to 0..64 / c3310 / boundary O23164| O34402
  O25925 -.->|same object / call argument transfer / 0..64 to 0..64 / c3704 / boundary O25922| O15292
  O28676 -.->|same object / call argument transfer / 0..64 to 0..64 / c4097 / boundary O28673| O23216
  O31434 -.->|same object / call argument transfer / 0..64 to 0..64 / c4491 / boundary O31431| O42088
  O34192 -.->|same object / call argument transfer / 0..64 to 0..64 / c4885 / boundary O34189| O13577
  O36950 -.->|same object / call argument transfer / 0..64 to 0..64 / c5279 / boundary O36947| O65171
  O39701 -.->|same object / call argument transfer / 0..64 to 0..64 / c5672 / boundary O39698| O31287
  O42459 -.->|same object / call argument transfer / 0..64 to 0..64 / c6066 / boundary O42456| O23153
  O45217 -.->|same object / call argument transfer / 0..64 to 0..64 / c6460 / boundary O45214| O48451
  O47975 -.->|same object / call argument transfer / 0..64 to 0..64 / c6854 / boundary O47972| O4330
  O50726 -.->|same object / call argument transfer / 0..64 to 0..64 / c7247 / boundary O50723| O4876
  O53484 -.->|same object / call argument transfer / 0..64 to 0..64 / c7641 / boundary O53481| O42578
  O56242 -.->|same object / call argument transfer / 0..64 to 0..64 / c8035 / boundary O56239| O5233
  O59000 -.->|same object / call argument transfer / 0..64 to 0..64 / c8429 / boundary O58997| O60323
  O61762 -.->|same object / call argument transfer / 0..64 to 0..64 / c8822 / boundary O61759| O41633
  O64520 -.->|same object / call argument transfer / 0..64 to 0..64 / c9216 / boundary O64517| O55024
  O67278 -.->|same object / call argument transfer / 0..64 to 0..64 / c9610 / boundary O67275| O33226
  O61117 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5515 / boundary O61110| O61114
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O61117 | unspecified | O61114 | unspecified | 0 | `true` | must | 61111 |
| exact bits | exact identity | O2748 | [0,64) | O2747 | [0,64) | - | `true` | must | 2744 |
| exact bits | exact identity | O5506 | [0,64) | O5505 | [0,64) | - | `true` | must | 5502 |
| exact bits | exact identity | O8264 | [0,64) | O8263 | [0,64) | - | `true` | must | 8260 |
| exact bits | exact identity | O11015 | [0,64) | O11014 | [0,64) | - | `true` | must | 11011 |
| exact bits | exact identity | O13773 | [0,64) | O13772 | [0,64) | - | `true` | must | 13769 |
| exact bits | exact identity | O16531 | [0,64) | O16530 | [0,64) | - | `true` | must | 16527 |
| exact bits | exact identity | O19289 | [0,64) | O19288 | [0,64) | - | `true` | must | 19285 |
| exact bits | exact identity | O22040 | [0,64) | O22039 | [0,64) | - | `true` | must | 22036 |
| exact bits | exact identity | O24798 | [0,64) | O24797 | [0,64) | - | `true` | must | 24794 |
| exact bits | exact identity | O27556 | [0,64) | O27555 | [0,64) | - | `true` | must | 27552 |
| exact bits | exact identity | O30314 | [0,64) | O30313 | [0,64) | - | `true` | must | 30310 |
| exact bits | exact identity | O33065 | [0,64) | O33064 | [0,64) | - | `true` | must | 33061 |
| exact bits | exact identity | O35823 | [0,64) | O35822 | [0,64) | - | `true` | must | 35819 |
| exact bits | exact identity | O38581 | [0,64) | O38580 | [0,64) | - | `true` | must | 38577 |
| exact bits | exact identity | O41339 | [0,64) | O41338 | [0,64) | - | `true` | must | 41335 |
| exact bits | exact identity | O44090 | [0,64) | O44089 | [0,64) | - | `true` | must | 44086 |
| exact bits | exact identity | O46848 | [0,64) | O46847 | [0,64) | - | `true` | must | 46844 |
| exact bits | exact identity | O49606 | [0,64) | O49605 | [0,64) | - | `true` | must | 49602 |
| exact bits | exact identity | O52364 | [0,64) | O52363 | [0,64) | - | `true` | must | 52360 |
| exact bits | exact identity | O55115 | [0,64) | O55114 | [0,64) | - | `true` | must | 55111 |
| exact bits | exact identity | O57873 | [0,64) | O57872 | [0,64) | - | `true` | must | 57869 |
| exact bits | exact identity | O60631 | [0,64) | O60630 | [0,64) | - | `true` | must | 60627 |
| exact bits | exact identity | O63365 | [0,64) | O63364 | [0,64) | - | `true` | must | 63361 |
| exact bits | exact identity | O66116 | [0,64) | O66115 | [0,64) | - | `true` | must | 66112 |
| exact bits | exact identity | O68874 | [0,64) | O68873 | [0,64) | - | `true` | must | 68870 |
| call argument | call argument transfer | O816 | [0,64) | O12044 | [0,64) | 117 | `true` | may | 813 |
| exact bits | call argument transfer | O2188 | [0,64) | O8544 | [0,64) | 313 | `true` | may | 2185 |
| exact bits | call argument transfer | O3567 | [0,64) | O32463 | [0,64) | 510 | `true` | may | 3564 |
| exact bits | call argument transfer | O4946 | [0,64) | O47751 | [0,64) | 707 | `true` | may | 4943 |
| exact bits | call argument transfer | O6325 | [0,64) | O65318 | [0,64) | 904 | `true` | may | 6322 |
| call argument | call argument transfer | O7704 | [0,64) | O2335 | [0,64) | 1101 | `true` | may | 7701 |
| call argument | call argument transfer | O9083 | [0,64) | O51755 | [0,64) | 1298 | `true` | may | 9080 |
| call argument | call argument transfer | O10462 | [0,64) | O31735 | [0,64) | 1495 | `true` | may | 10459 |
| call argument | call argument transfer | O11841 | [0,64) | O42263 | [0,64) | 1692 | `true` | may | 11838 |
| exact bits | call argument transfer | O13213 | [0,64) | O32232 | [0,64) | 1888 | `true` | may | 13210 |
| exact bits | call argument transfer | O14592 | [0,64) | O66704 | [0,64) | 2085 | `true` | may | 14589 |
| exact bits | call argument transfer | O15971 | [0,64) | O9510 | [0,64) | 2282 | `true` | may | 15968 |
| exact bits | call argument transfer | O17350 | [0,64) | O61664 | [0,64) | 2479 | `true` | may | 17347 |
| call argument | call argument transfer | O18729 | [0,64) | O63995 | [0,64) | 2676 | `true` | may | 18726 |
| call argument | call argument transfer | O20108 | [0,64) | O24238 | [0,64) | 2873 | `true` | may | 20105 |
| call argument | call argument transfer | O21487 | [0,64) | O63841 | [0,64) | 3070 | `true` | may | 21484 |
| call argument | call argument transfer | O22866 | [0,64) | O11589 | [0,64) | 3267 | `true` | may | 22863 |
| exact bits | call argument transfer | O24238 | [0,64) | O15740 | [0,64) | 3463 | `true` | may | 24235 |
| exact bits | call argument transfer | O25617 | [0,64) | O61342 | [0,64) | 3660 | `true` | may | 25614 |
| exact bits | call argument transfer | O26996 | [0,64) | O40702 | [0,64) | 3857 | `true` | may | 26993 |
| exact bits | call argument transfer | O28375 | [0,64) | O17903 | [0,64) | 4054 | `true` | may | 28372 |
| call argument | call argument transfer | O29754 | [0,64) | O24749 | [0,64) | 4251 | `true` | may | 29751 |
| call argument | call argument transfer | O31133 | [0,64) | O11505 | [0,64) | 4448 | `true` | may | 31130 |
| call argument | call argument transfer | O32512 | [0,64) | O9307 | [0,64) | 4645 | `true` | may | 32509 |
| call argument | call argument transfer | O33891 | [0,64) | O44132 | [0,64) | 4842 | `true` | may | 33888 |
| exact bits | call argument transfer | O35263 | [0,64) | O60806 | [0,64) | 5038 | `true` | may | 35260 |
| exact bits | call argument transfer | O36642 | [0,64) | O2377 | [0,64) | 5235 | `true` | may | 36639 |
| exact bits | call argument transfer | O38021 | [0,64) | O60302 | [0,64) | 5432 | `true` | may | 38018 |
| call argument | call argument transfer | O39400 | [0,64) | O66963 | [0,64) | 5629 | `true` | may | 39397 |
| call argument | call argument transfer | O40779 | [0,64) | O49634 | [0,64) | 5826 | `true` | may | 40776 |
| call argument | call argument transfer | O42158 | [0,64) | O62882 | [0,64) | 6023 | `true` | may | 42155 |
| call argument | call argument transfer | O43537 | [0,64) | O13598 | [0,64) | 6220 | `true` | may | 43534 |
| exact bits | call argument transfer | O44909 | [0,64) | O25330 | [0,64) | 6416 | `true` | may | 44906 |
| exact bits | call argument transfer | O46288 | [0,64) | O13045 | [0,64) | 6613 | `true` | may | 46285 |
| exact bits | call argument transfer | O47667 | [0,64) | O48402 | [0,64) | 6810 | `true` | may | 47664 |
| exact bits | call argument transfer | O49046 | [0,64) | O43502 | [0,64) | 7007 | `true` | may | 49043 |
| call argument | call argument transfer | O50425 | [0,64) | O51958 | [0,64) | 7204 | `true` | may | 50422 |
| call argument | call argument transfer | O51804 | [0,64) | O39743 | [0,64) | 7401 | `true` | may | 51801 |
| call argument | call argument transfer | O53183 | [0,64) | O32799 | [0,64) | 7598 | `true` | may | 53180 |
| call argument | call argument transfer | O54562 | [0,64) | O60925 | [0,64) | 7795 | `true` | may | 54559 |
| exact bits | call argument transfer | O55934 | [0,64) | O9020 | [0,64) | 7991 | `true` | may | 55931 |
| exact bits | call argument transfer | O57313 | [0,64) | O13024 | [0,64) | 8188 | `true` | may | 57310 |
| exact bits | call argument transfer | O58692 | [0,64) | O9678 | [0,64) | 8385 | `true` | may | 58689 |
| exact bits | call argument transfer | O60071 | [0,64) | O25470 | [0,64) | 8582 | `true` | may | 60068 |
| call argument | call argument transfer | O61461 | [0,64) | O42326 | [0,64) | 8779 | `true` | may | 61458 |
| call argument | call argument transfer | O62840 | [0,64) | O56396 | [0,64) | 8976 | `true` | may | 62837 |
| call argument | call argument transfer | O64219 | [0,64) | O25785 | [0,64) | 9173 | `true` | may | 64216 |
| call argument | call argument transfer | O65598 | [0,64) | O56501 | [0,64) | 9370 | `true` | may | 65595 |
| exact bits | call argument transfer | O66970 | [0,64) | O44559 | [0,64) | 9566 | `true` | may | 66967 |
| exact bits | call argument transfer | O68349 | [0,64) | O49053 | [0,64) | 9763 | `true` | may | 68346 |
| exact bits | call argument transfer | O69728 | [0,64) | O52007 | [0,64) | 9960 | `true` | may | 69725 |
| same object | exact identity | O2202 | [0,64) | O2201 | [0,64) | - | `true` | must | 2198 |
| same object | exact identity | O4960 | [0,64) | O4959 | [0,64) | - | `true` | must | 4956 |
| same object | exact identity | O7718 | [0,64) | O7717 | [0,64) | - | `true` | must | 7714 |
| same object | exact identity | O10476 | [0,64) | O10475 | [0,64) | - | `true` | must | 10472 |
| same object | exact identity | O13227 | [0,64) | O13226 | [0,64) | - | `true` | must | 13223 |
| same object | exact identity | O15985 | [0,64) | O15984 | [0,64) | - | `true` | must | 15981 |
| same object | exact identity | O18743 | [0,64) | O18742 | [0,64) | - | `true` | must | 18739 |
| same object | exact identity | O21501 | [0,64) | O21500 | [0,64) | - | `true` | must | 21497 |
| same object | exact identity | O24252 | [0,64) | O24251 | [0,64) | - | `true` | must | 24248 |
| same object | exact identity | O27010 | [0,64) | O27009 | [0,64) | - | `true` | must | 27006 |
| same object | exact identity | O29768 | [0,64) | O29767 | [0,64) | - | `true` | must | 29764 |
| same object | exact identity | O32526 | [0,64) | O32525 | [0,64) | - | `true` | must | 32522 |
| same object | exact identity | O35277 | [0,64) | O35276 | [0,64) | - | `true` | must | 35273 |
| same object | exact identity | O38035 | [0,64) | O38034 | [0,64) | - | `true` | must | 38031 |
| same object | exact identity | O40793 | [0,64) | O40792 | [0,64) | - | `true` | must | 40789 |
| same object | exact identity | O43551 | [0,64) | O43550 | [0,64) | - | `true` | must | 43547 |
| same object | exact identity | O46302 | [0,64) | O46301 | [0,64) | - | `true` | must | 46298 |
| same object | exact identity | O49060 | [0,64) | O49059 | [0,64) | - | `true` | must | 49056 |
| same object | exact identity | O51818 | [0,64) | O51817 | [0,64) | - | `true` | must | 51814 |
| same object | exact identity | O54576 | [0,64) | O54575 | [0,64) | - | `true` | must | 54572 |
| same object | exact identity | O57327 | [0,64) | O57326 | [0,64) | - | `true` | must | 57323 |
| same object | exact identity | O60085 | [0,64) | O60084 | [0,64) | - | `true` | must | 60081 |
| same object | exact identity | O62854 | [0,64) | O62853 | [0,64) | - | `true` | must | 62850 |
| same object | exact identity | O65612 | [0,64) | O65611 | [0,64) | - | `true` | must | 65608 |
| same object | exact identity | O68363 | [0,64) | O68362 | [0,64) | - | `true` | must | 68359 |
| same object | call argument transfer | O1117 | [0,64) | O35424 | [0,64) | 160 | `true` | may | 1114 |
| same object | call argument transfer | O3875 | [0,64) | O15859 | [0,64) | 554 | `true` | may | 3872 |
| same object | call argument transfer | O6626 | [0,64) | O50460 | [0,64) | 947 | `true` | may | 6623 |
| same object | call argument transfer | O9384 | [0,64) | O35487 | [0,64) | 1341 | `true` | may | 9381 |
| same object | call argument transfer | O12142 | [0,64) | O60638 | [0,64) | 1735 | `true` | may | 12139 |
| same object | call argument transfer | O14900 | [0,64) | O63218 | [0,64) | 2129 | `true` | may | 14897 |
| same object | call argument transfer | O17651 | [0,64) | O55017 | [0,64) | 2522 | `true` | may | 17648 |
| same object | call argument transfer | O20409 | [0,64) | O63386 | [0,64) | 2916 | `true` | may | 20406 |
| same object | call argument transfer | O23167 | [0,64) | O34402 | [0,64) | 3310 | `true` | may | 23164 |
| same object | call argument transfer | O25925 | [0,64) | O15292 | [0,64) | 3704 | `true` | may | 25922 |
| same object | call argument transfer | O28676 | [0,64) | O23216 | [0,64) | 4097 | `true` | may | 28673 |
| same object | call argument transfer | O31434 | [0,64) | O42088 | [0,64) | 4491 | `true` | may | 31431 |
| same object | call argument transfer | O34192 | [0,64) | O13577 | [0,64) | 4885 | `true` | may | 34189 |
| same object | call argument transfer | O36950 | [0,64) | O65171 | [0,64) | 5279 | `true` | may | 36947 |
| same object | call argument transfer | O39701 | [0,64) | O31287 | [0,64) | 5672 | `true` | may | 39698 |
| same object | call argument transfer | O42459 | [0,64) | O23153 | [0,64) | 6066 | `true` | may | 42456 |
| same object | call argument transfer | O45217 | [0,64) | O48451 | [0,64) | 6460 | `true` | may | 45214 |
| same object | call argument transfer | O47975 | [0,64) | O4330 | [0,64) | 6854 | `true` | may | 47972 |
| same object | call argument transfer | O50726 | [0,64) | O4876 | [0,64) | 7247 | `true` | may | 50723 |
| same object | call argument transfer | O53484 | [0,64) | O42578 | [0,64) | 7641 | `true` | may | 53481 |
| same object | call argument transfer | O56242 | [0,64) | O5233 | [0,64) | 8035 | `true` | may | 56239 |
| same object | call argument transfer | O59000 | [0,64) | O60323 | [0,64) | 8429 | `true` | may | 58997 |
| same object | call argument transfer | O61762 | [0,64) | O41633 | [0,64) | 8822 | `true` | may | 61759 |
| same object | call argument transfer | O64520 | [0,64) | O55024 | [0,64) | 9216 | `true` | may | 64517 |
| same object | call argument transfer | O67278 | [0,64) | O33226 | [0,64) | 9610 | `true` | may | 67275 |
| subobject / delta +16 bytes | address calculation | O61117 | unspecified | O61114 | unspecified | 5515 | `callsite(psm-function-sha256-v1-8d0f618fb5bc0f04789e835e7368f52f394a034b4b1b89bac1691deabf5152ee,op=2) && (true)` | may | 61110 |

## Independent machine oracle

### MUST

- All 10,000 graph manifests are scanned in one model generation.
- Exactly 9,999 adjacent call-argument relations connect the root to the leaf.
- The root RCX entry is recognized as a 64-bit data pointer from the leaf field use.
- Global DFG forward traversal reaches the leaf LOAD and reconstructs the 9,999-call route from compact context IDs.
- The sole field observation belongs to the leaf at +0x10 with a four-byte access width.

### MAY

- No candidate projection expected.

### MUST NOT

- The analyzer clones a local DFG per callsite.
- The pointer-transfer closure stops at the nested pointer-field depth of four.

## Unresolved frontiers

No unresolved frontiers were returned.
