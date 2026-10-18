# TenThousandFunctionRelayUsesIterativePointerTransfer

A 10,000-function direct-call chain carries one Win64 RCX object pointer to a leaf field read. The model must preserve every adjacent ABI binding, propagate the pointer interpretation to the root without host recursion, and retain the leaf's +0x10 four-byte field.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-ten-thousand-function-relay-v1` |
| Model identity | `psm-model-sha256-v20-f3fe8b30906f86a43b84f1ea3404942ceb43d7ca7d66680fbe8f53812ce3be9f` |
| Rule set | `program-semantic-model.rules.v21` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 10000 / 30001 / 40003 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 9999 / 0 |
| Relations / fields / type uses / frontiers | 40005 / 2 / 30003 / 0 |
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
| G5515 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G5515 | 1 | yes | +0x10/4B / R | F0, F1 |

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

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O61117 (relay_9999 / V4)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O61111 (relay_9999 / op2)` |
| `O1629 (F232 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O1625 (F232 / op2)` |
| `O3281 (F468 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O3277 (F468 / op2)` |
| `O4933 (F704 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O4929 (F704 / op2)` |
| `O6585 (F940 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O6581 (F940 / op2)` |
| `O8244 (F1177 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O8240 (F1177 / op2)` |
| `O9896 (F1413 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O9892 (F1413 / op2)` |
| `O11548 (F1649 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O11544 (F1649 / op2)` |
| `O13200 (F1885 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O13196 (F1885 / op2)` |
| `O14859 (F2122 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O14855 (F2122 / op2)` |
| `O16511 (F2358 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O16507 (F2358 / op2)` |
| `O18163 (F2594 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O18159 (F2594 / op2)` |
| `O19815 (F2830 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O19811 (F2830 / op2)` |
| `O21474 (F3067 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O21470 (F3067 / op2)` |
| `O23126 (F3303 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O23122 (F3303 / op2)` |
| `O24778 (F3539 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O24774 (F3539 / op2)` |
| `O26430 (F3775 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O26426 (F3775 / op2)` |
| `O28089 (F4012 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O28085 (F4012 / op2)` |
| `O29741 (F4248 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O29737 (F4248 / op2)` |
| `O31393 (F4484 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O31389 (F4484 / op2)` |
| `O33045 (F4720 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O33041 (F4720 / op2)` |
| `O34697 (F4956 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O34693 (F4956 / op2)` |
| `O36356 (F5193 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O36352 (F5193 / op2)` |
| `O38008 (F5429 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O38004 (F5429 / op2)` |
| `O39660 (F5665 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O39656 (F5665 / op2)` |
| `O41312 (F5901 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O41308 (F5901 / op2)` |
| `O42971 (F6138 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O42967 (F6138 / op2)` |
| `O44623 (F6374 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O44619 (F6374 / op2)` |
| `O46275 (F6610 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O46271 (F6610 / op2)` |
| `O47927 (F6846 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O47923 (F6846 / op2)` |
| `O49586 (F7083 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O49582 (F7083 / op2)` |
| `O51238 (F7319 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O51234 (F7319 / op2)` |
| `O52890 (F7555 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O52886 (F7555 / op2)` |
| `O54542 (F7791 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O54538 (F7791 / op2)` |
| `O56201 (F8028 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O56197 (F8028 / op2)` |
| `O57853 (F8264 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O57849 (F8264 / op2)` |
| `O59505 (F8500 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O59501 (F8500 / op2)` |
| `O61161 (F8736 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O61157 (F8736 / op2)` |
| `O62813 (F8972 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O62809 (F8972 / op2)` |
| `O64472 (F9209 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O64468 (F9209 / op2)` |
| `O66124 (F9445 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O66120 (F9445 / op2)` |
| `O67776 (F9681 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O67772 (F9681 / op2)` |
| `O69428 (F9917 / V3)` | code pointer | unspecified | upper requirement | none | must | - | `O69424 (F9917 / op2)` |
| `O5583 (F797 / V2)` | data pointer | 64 bits | upper requirement | none | may | C798 / `callsite(psm-function-sha256-v1-1553a50ae2069de99ee79f75a74daa736af15d3a9b454f89e4184df9623e0db3,op=2) && (true)` | `O5580 (F797 / op2)` |
| `O12352 (F1764 / V2)` | data pointer | 64 bits | upper requirement | none | may | C1765 / `callsite(psm-function-sha256-v1-2e2618c95e2987a7fdb5c3f4819131a6d7ea97e893fe42034f771d9fa54cd8e8,op=2) && (true)` | `O12349 (F1764 / op2)` |
| `O11827 (F1689 / V2)` | data pointer | 64 bits | upper requirement | none | may | C1690 / `callsite(psm-function-sha256-v1-2c8eea970b8ee855795273c7ec2dd43059988753c2c6b12e271a4fe9b7e26703,op=2) && (true)` | `O11824 (F1689 / op2)` |
| `O18386 (F2626 / V2)` | data pointer | 64 bits | upper requirement | none | may | C2627 / `callsite(psm-function-sha256-v1-44452a3657041c34db8c2189cc79e7b1785eb86dd9793f6b30fbf83f62da547e,op=2) && (true)` | `O18383 (F2626 / op2)` |
| `O52161 (F7451 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C7452 / `callsite(psm-function-sha256-v1-be914d1ff8494e0aa36808b803d73532f2381786e6f57203aed9918c68ebe817,op=2) && (true)` | `O52158 (F7451 / op2)` |
| `O34003 (F4857 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C4858 / `callsite(psm-function-sha256-v1-7cf8f9c78820a73d65020eec8f8a41bd36d49d47faec51ea287b67c98ca1525e,op=2) && (true)` | `O34000 (F4857 / op2)` |
| `O6696 (F956 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C957 / `callsite(psm-function-sha256-v1-199c6e999d878d286a598e9689a25ededc2b8ffd3ce3ba7faab3c6504617571a,op=2) && (true)` | `O6693 (F956 / op2)` |
| `O48675 (F6953 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C6954 / `callsite(psm-function-sha256-v1-b1750285198ffa25de73e33b8df43133ed2ac3370614f1aec247f0dcfba222d8,op=2) && (true)` | `O48672 (F6953 / op2)` |
| `O42053 (F6007 / V2)` | data pointer | 64 bits | upper requirement | none | may | C6008 / `callsite(psm-function-sha256-v1-99c3d3c7a92feea9497e3c253c20bcbaa6c1e971b6a5596b3b317a77b7426d06,op=2) && (true)` | `O42050 (F6007 / op2)` |
| `O32204 (F4600 / V2)` | data pointer | 64 bits | upper requirement | none | may | C4601 / `callsite(psm-function-sha256-v1-757224429be590f3583f8d546fdfad98b101d7f684481c8ac85fdfcf7a344b1e,op=2) && (true)` | `O32201 (F4600 / op2)` |
| `O2636 (F376 / V2)` | data pointer | 64 bits | upper requirement | none | may | C377 / `callsite(psm-function-sha256-v1-0951bbf517a4f6f8ecf8e3cef564c402d10d87cd7d92019abd61d044b2a52cea,op=2) && (true)` | `O2633 (F376 / op2)` |
| `O47534 (F6790 / V2)` | data pointer | 64 bits | upper requirement | none | may | C6791 / `callsite(psm-function-sha256-v1-ad6fece1fbcb4e2f6bd10d65e2509fbd63f099e5e28304e2507901d3276d8a6a,op=2) && (true)` | `O47531 (F6790 / op2)` |
| `O18967 (F2709 / V2)` | data pointer | 64 bits | upper requirement | none | may | C2710 / `callsite(psm-function-sha256-v1-4610ee1984bd937a85aa70ea39cead34a901820fe578dcec2769a8deb48f3b65,op=2) && (true)` | `O18964 (F2709 / op2)` |
| `O7515 (F1073 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C1074 / `callsite(psm-function-sha256-v1-1cab35b3c3823863c8886e6561ac98ba873933cb12ad79f62fc124d6e6389eb4,op=2) && (true)` | `O7512 (F1073 / op2)` |
| `O63421 (F9059 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C9059 / `callsite(psm-function-sha256-v1-e86b41de8f21b5b38378dde875b7a03d96bc6f3302763b36255145d746e4c260,op=2) && (true)` | `O63418 (F9059 / op2)` |
| `O4407 (F629 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C630 / `callsite(psm-function-sha256-v1-1039f520c86386696b351871de3760181eeea6f12d1feb2040e89f80cd9ed97a,op=2) && (true)` | `O4404 (F629 / op2)` |
| `O35676 (F5096 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C5097 / `callsite(psm-function-sha256-v1-82aeaf57e0412a7acf24b66643af540710eb608754b04ced345272e0efd96e7e,op=2) && (true)` | `O35673 (F5096 / op2)` |
| `O3245 (F463 / V2)` | data pointer | 64 bits | upper requirement | none | may | C464 / `callsite(psm-function-sha256-v1-0b768ad805f333ae9915a6556cfb38af336dc7d2d6aff043eab74b1ec11308a0,op=2) && (true)` | `O3242 (F463 / op2)` |
| `O55206 (F7886 / V2)` | data pointer | 64 bits | upper requirement | none | may | C7887 / `callsite(psm-function-sha256-v1-ca1a756be7f1b281a0cf7176ee911475eca07890c32c0d67316356101a62c441,op=2) && (true)` | `O55203 (F7886 / op2)` |
| `O64443 (F9205 / V2)` | data pointer | 64 bits | upper requirement | none | may | C9205 / `callsite(psm-function-sha256-v1-ec7452d7486db657163f25474ec6ff2e9f21b0b218253822935e9639bbfcaa0a,op=2) && (true)` | `O64440 (F9205 / op2)` |
| `O12807 (F1829 / V2)` | data pointer | 64 bits | upper requirement | none | may | C1830 / `callsite(psm-function-sha256-v1-2fb6e36963e47acb729ed4f70acbc32e839928b8c51c61209302987a1036f22b,op=2) && (true)` | `O12804 (F1829 / op2)` |
| `O69189 (F9883 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C9883 / `callsite(psm-function-sha256-v1-fcf7530fba0f418d3bc7a41ac665fa5bb283ebf53d5d0002330bd649b14251c0,op=2) && (true)` | `O69186 (F9883 / op2)` |
| `O46617 (F6659 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C6660 / `callsite(psm-function-sha256-v1-aaa605e8704c09a6240d495912b17646bccf1925aab26fd60b4ce21f8f5b5606,op=2) && (true)` | `O46614 (F6659 / op2)` |
| `O64030 (F9146 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C9146 / `callsite(psm-function-sha256-v1-eae9078687be13b7150f94d3e0ed3f27c8577bf18b26bbb14e8b3db358fb567c,op=2) && (true)` | `O64027 (F9146 / op2)` |
| `O33121 (F4731 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C4732 / `callsite(psm-function-sha256-v1-790510e81dec51f380046aab7807a79bdfa6852c83a447f677ec9d860cd73aa1,op=2) && (true)` | `O33118 (F4731 / op2)` |
| `O30314 (F4330 / V2)` | data pointer | 64 bits | upper requirement | none | may | C4331 / `callsite(psm-function-sha256-v1-6ebda58b5f60727950cd3c66fb1cc3335085eb73c46282affd48818392d2ee11,op=2) && (true)` | `O30311 (F4330 / op2)` |
| `O64009 (F9143 / V2)` | data pointer | 64 bits | upper requirement | none | may | C9143 / `callsite(psm-function-sha256-v1-ead3b8a7b01cdb404af6fff5bea7c2b295aa5742e87171461d0c4c15b8671650,op=2) && (true)` | `O64006 (F9143 / op2)` |
| `O10770 (F1538 / V2)` | data pointer | 64 bits | upper requirement | none | may | C1539 / `callsite(psm-function-sha256-v1-29043a8f9f094f08b38169d78dca2b82e9980c5207c77b6c8f6708d05cdbb162,op=2) && (true)` | `O10767 (F1538 / op2)` |
| `O59077 (F8439 / V2)` | data pointer | 64 bits | upper requirement | none | may | C8440 / `callsite(psm-function-sha256-v1-d89b4cb35c69143ec42ea088ca20915f141ce347589d474c911907a9c0f3de33,op=2) && (true)` | `O59074 (F8439 / op2)` |
| `O13206 (F1886 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C1887 / `callsite(psm-function-sha256-v1-3142bba87dac6808ae5d1062a8f4659e2edf8be455dca3c1ad3d72b89d3c45b8,op=2) && (true)` | `O13203 (F1886 / op2)` |
| `O56277 (F8039 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C8040 / `callsite(psm-function-sha256-v1-ce2b787f469eee076467973162c47c38df0cbee71a213ca3722d9bc658d2843f,op=2) && (true)` | `O56274 (F8039 / op2)` |
| `O22425 (F3203 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C3204 / `callsite(psm-function-sha256-v1-511c21ce5946a3e30b39ce93738abfcb408c6bf12adf27ad143a596b6a1b9dde,op=2) && (true)` | `O22422 (F3203 / op2)` |
| `O24497 (F3499 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C3500 / `callsite(psm-function-sha256-v1-593d288b814e72290b597fec96f82b2133b41ce4d2c80051409e2892acaa1433,op=2) && (true)` | `O24494 (F3499 / op2)` |
| `O31378 (F4482 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C4483 / `callsite(psm-function-sha256-v1-7290aa872bd17de3c2ff6f0e29c02677197f8439ba8c311d46e7af985b2cdfbd,op=2) && (true)` | `O31375 (F4482 / op2)` |
| `O68027 (F9717 / V2)` | data pointer | 64 bits | upper requirement | none | may | C9717 / `callsite(psm-function-sha256-v1-f88f5df2cd3a2ebc7daaff9f772a6b2ff198955c891baffb95fe54a5255d1daf,op=2) && (true)` | `O68024 (F9717 / op2)` |
| `O58251 (F8321 / V2)` | data pointer | 64 bits | upper requirement | none | may | C8322 / `callsite(psm-function-sha256-v1-d58564e4e99aed768a8816e86c208b03d79355ffaad7cbac1d79741de9596b1d,op=2) && (true)` | `O58248 (F8321 / op2)` |
| `O25491 (F3641 / V2)` | data pointer | 64 bits | upper requirement | none | may | C3642 / `callsite(psm-function-sha256-v1-5d20ca4a8ca97275e1b53d7babc55f376c2024eb725a88ef1138d8e86cf6d0b6,op=2) && (true)` | `O25488 (F3641 / op2)` |
| `O39043 (F5577 / V2)` | data pointer | 64 bits | upper requirement | none | may | C5578 / `callsite(psm-function-sha256-v1-8ebc0eeb7d1025a446df9ea0018684891b72846096475f2d8efdb9f5ff8ae4fa,op=2) && (true)` | `O39040 (F5577 / op2)` |
| `O49109 (F7015 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C7016 / `callsite(psm-function-sha256-v1-b38cbe41f893fec64f8d7656cf0319496f8e67a4871cc0e29d8da4e74c0e9ec9,op=2) && (true)` | `O49106 (F7015 / op2)` |
| `O45259 (F6465 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C6466 / `callsite(psm-function-sha256-v1-a54044d87bd8f88559272fb4c007c80483d71ffbe677bcdff8b4791c30c8d815,op=2) && (true)` | `O45256 (F6465 / op2)` |
| `O18806 (F2686 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C2687 / `callsite(psm-function-sha256-v1-458f929e7a6d9231ae432cda513d82b936530c95b9d264a4e46302e8ed75ed96,op=2) && (true)` | `O18803 (F2686 / op2)` |
| `O43061 (F6151 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C6152 / `callsite(psm-function-sha256-v1-9dae0ae69993e599ffef3a0fa165bb72321d43de5bef6f930ff8a8ef1069e6e7,op=2) && (true)` | `O43058 (F6151 / op2)` |
| `O25680 (F3668 / V2)` | data pointer | 64 bits | upper requirement | none | may | C3669 / `callsite(psm-function-sha256-v1-5de4ecd5e7b8ac0c90d652e7662c7e0e6df8adde8d4e7d731d01fe5f0c48bc26,op=2) && (true)` | `O25677 (F3668 / op2)` |
| `O39183 (F5597 / V2)` | data pointer | 64 bits | upper requirement | none | may | C5598 / `callsite(psm-function-sha256-v1-8f65de2b9c29ff6e2a3f4afc78b01e48a558b8df2feb5b4922e941aba7077f9c,op=2) && (true)` | `O39180 (F5597 / op2)` |
| `O44839 (F6405 / V2)` | data pointer | 64 bits | upper requirement | none | may | C6406 / `callsite(psm-function-sha256-v1-a402b6aad5f3e48bc0adb05b77cabc10726ef877630ee1ce045a4023e8a177e4,op=2) && (true)` | `O44836 (F6405 / op2)` |
| `O68685 (F9811 / V2)` | data pointer | 64 bits | upper requirement | none | may | C9811 / `callsite(psm-function-sha256-v1-fabf3d2b430f03cbce2a2e53c53361799521093eaee4bd3e0acd44bb7bb520a8,op=2) && (true)` | `O68682 (F9811 / op2)` |
| `O66669 (F9523 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C9523 / `callsite(psm-function-sha256-v1-f44b1b0352cc8b535f855b6f87f7c69ae451907abeb729d0095628111562c874,op=2) && (true)` | `O66666 (F9523 / op2)` |
| `O39463 (F5637 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C5638 / `callsite(psm-function-sha256-v1-9065a64805c72059c0dd9f62f951f5e0ff52a3cb3c80f380a2db49a689870bfe,op=2) && (true)` | `O39460 (F5637 / op2)` |
| `O22320 (F3188 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C3189 / `callsite(psm-function-sha256-v1-50a5c7cac7d4856f679023306f3f2e1580ccd0e8ea34bb230af3f7338c810eac,op=2) && (true)` | `O22317 (F3188 / op2)` |
| `O42746 (F6106 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C6107 / `callsite(psm-function-sha256-v1-9c57e599eb57c354723ea2e16efdd57a3edab0a44b9f909478f4dd9fba72367a,op=2) && (true)` | `O42743 (F6106 / op2)` |
| `O13521 (F1931 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C1932 / `callsite(psm-function-sha256-v1-324f1752689ad81f161d34c5a967555068df334bc4137b490ba1840972a017ef,op=2) && (true)` | `O13518 (F1931 / op2)` |
| `O49452 (F7064 / V2)` | data pointer | 64 bits | upper requirement | none | may | C7065 / `callsite(psm-function-sha256-v1-b498b8dd4d6aeec1d638b7a9b1138609b9e53af60a12f365085233b30d22bbab,op=2) && (true)` | `O49449 (F7064 / op2)` |
| `O67600 (F9656 / V2)` | data pointer | 64 bits | upper requirement | none | may | C9656 / `callsite(psm-function-sha256-v1-f77e09e579a6619cdbf3d1b29e35cba2cdaa339230e6f97fac4850926f3e86f1,op=2) && (true)` | `O67597 (F9656 / op2)` |
| `O7718 (F1102 / V2)` | data pointer | 64 bits | upper requirement | none | may | C1103 / `callsite(psm-function-sha256-v1-1d5026f41b6018f281d142bb976b381fd5e04895d353da65e5f05857fa841449,op=2) && (true)` | `O7715 (F1102 / op2)` |
| `O49774 (F7110 / V2)` | data pointer | 64 bits | upper requirement | none | may | C7111 / `callsite(psm-function-sha256-v1-b5ce77227b4c269f1db599047e9751fe0c39ad743b8da1d5b562bcddce430261,op=2) && (true)` | `O49771 (F7110 / op2)` |
| `O58790 (F8398 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C8399 / `callsite(psm-function-sha256-v1-d7846a1bbd741701ffba0bdd7a633fc74bc90822a80ecfbef5c4e991f993bc88,op=2) && (true)` | `O58787 (F8398 / op2)` |
| `O55367 (F7909 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C7910 / `callsite(psm-function-sha256-v1-cacbfdd74a0e04cf9a06a093d0b46622e8b793c0d01aee8d4d746b29cbb15022,op=2) && (true)` | `O55364 (F7909 / op2)` |
| `O8467 (F1209 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C1210 / `callsite(psm-function-sha256-v1-20386f3e40e7c23cdf37af1f8e551f04fc4890bb159dde85c5a0656bf1f88271,op=2) && (true)` | `O8464 (F1209 / op2)` |
| `O62581 (F8939 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C8939 / `callsite(psm-function-sha256-v1-e54cbc276e71467f18b6139fbba3a2f16da05dc292c60d22c1dc3bd9ba115bbc,op=2) && (true)` | `O62578 (F8939 / op2)` |
| `O25631 (F3661 / V2)` | data pointer | 64 bits | upper requirement | none | may | C3662 / `callsite(psm-function-sha256-v1-5daf84ee9938baa2839e627d827445f5a4f832dbb9e312ea1b580212bd03abe6,op=2) && (true)` | `O25628 (F3661 / op2)` |
| `O5912 (F844 / V2)` | data pointer | 64 bits | upper requirement | none | may | C845 / `callsite(psm-function-sha256-v1-16b098d2d3a63b78b39a24d4efe9bfac7a64ce29a77add93efe803b23a6eee49,op=2) && (true)` | `O5909 (F844 / op2)` |
| `O36663 (F5237 / V2)` | data pointer | 64 bits | upper requirement | none | may | C5238 / `callsite(psm-function-sha256-v1-85ca7af668e3729431107407557650b1125f576a53dedcfdc117fbf7cef7a208,op=2) && (true)` | `O36660 (F5237 / op2)` |
| `O49872 (F7124 / V2)` | data pointer | 64 bits | upper requirement | none | may | C7125 / `callsite(psm-function-sha256-v1-b62ec36e3227916504536e252fb791c86ad5e2a15618e5bb0314cf64eb417a0f,op=2) && (true)` | `O49869 (F7124 / op2)` |
| `O3224 (F460 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C461 / `callsite(psm-function-sha256-v1-0b6858f3392b235a50483b8e346c103a5992c28d93fb98c284cd5e640647d094,op=2) && (true)` | `O3221 (F460 / op2)` |
| `O41206 (F5886 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C5887 / `callsite(psm-function-sha256-v1-96b968f85b4682101f1d3d140350a0f5d1185570125ddd4c1d0f0a6aaf4bd6c0,op=2) && (true)` | `O41203 (F5886 / op2)` |
| `O12709 (F1815 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C1816 / `callsite(psm-function-sha256-v1-2f3657540a77d3aa940e794a50ab556c70740db61589214c3e85bb2ab340777d,op=2) && (true)` | `O12706 (F1815 / op2)` |
| `O62763 (F8965 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C8965 / `callsite(psm-function-sha256-v1-e5fec6fabb289612208158d73bf7fd2eb52b8658c332399bc9a0fcbb1735bb8c,op=2) && (true)` | `O62760 (F8965 / op2)` |
| `O62798 (F8970 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C8970 / `callsite(psm-function-sha256-v1-e626a3fe4849240f359a3ac809dc08a2e9fa8d1c061f40222a8c5b641a2e6c15,op=2) && (true)` | `O62795 (F8970 / op2)` |
| `O33177 (F4739 / V2)` | data pointer | 64 bits | upper requirement | none | may | C4740 / `callsite(psm-function-sha256-v1-792839ee2bbb46a2556803d9385beb9c57705e375309118c220c39ec85bccede,op=2) && (true)` | `O33174 (F4739 / op2)` |
| `O44783 (F6397 / V2)` | data pointer | 64 bits | upper requirement | none | may | C6398 / `callsite(psm-function-sha256-v1-a3dacc966c7b6441ac9c00f7d77843b2966ddbbdf1dbe87790e83401e465de39,op=2) && (true)` | `O44780 (F6397 / op2)` |
| `O57523 (F8217 / V2)` | data pointer | 64 bits | upper requirement | none | may | C8218 / `callsite(psm-function-sha256-v1-d2dc9d9b11f5e045e449c182a9b3f1ed06529014746aac027a835e00ffc8d4a9,op=2) && (true)` | `O57520 (F8217 / op2)` |
| `O13647 (F1949 / V2)` | data pointer | 64 bits | upper requirement | none | may | C1950 / `callsite(psm-function-sha256-v1-32fa8fa356a61f4a4be91170e0ab39013b507d3142462b04c4f4deea175b812f,op=2) && (true)` | `O13644 (F1949 / op2)` |
| `O13241 (F1891 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C1892 / `callsite(psm-function-sha256-v1-315725392834bf7a45721e8b437c919156a59bd1adce80a68c4f532817268dab,op=2) && (true)` | `O13238 (F1891 / op2)` |
| `O44832 (F6404 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C6405 / `callsite(psm-function-sha256-v1-a3fd4bb1dc3c64c1b757679556934a4ed7d04bd88a92bff2cd4d9886f4480575,op=2) && (true)` | `O44829 (F6404 / op2)` |
| `O2482 (F354 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C355 / `callsite(psm-function-sha256-v1-08da8bac91380daf558cef13c66812242b3b1ffeeec558ae9929f2db08dde406,op=2) && (true)` | `O2479 (F354 / op2)` |
| `O2958 (F422 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C423 / `callsite(psm-function-sha256-v1-0ab3d632f4c7d2e6909525962609caafa7a3c05d1e9c95141bdcc9b352056907,op=2) && (true)` | `O2955 (F422 / op2)` |
| `O7452 (F1064 / V2)` | data pointer | 64 bits | upper requirement | none | may | C1065 / `callsite(psm-function-sha256-v1-1c659e65494aee85fe319030cf4423ec1eb2d296968349c117c1de0d77a4b880,op=2) && (true)` | `O7449 (F1064 / op2)` |
| `O60463 (F8637 / V2)` | data pointer | 64 bits | upper requirement | none | may | C8638 / `callsite(psm-function-sha256-v1-de1556f422320dbaf1c2f8078731b9176cd5b31191df1aafd02163b042761247,op=2) && (true)` | `O60460 (F8637 / op2)` |
| `O36775 (F5253 / V2)` | data pointer | 64 bits | upper requirement | none | may | C5254 / `callsite(psm-function-sha256-v1-86383560d60966edc6b671946a4f8c1c23ff579c31e6ab43531256fb365aa621,op=2) && (true)` | `O36772 (F5253 / op2)` |
| `O24616 (F3516 / V2)` | data pointer | 64 bits | upper requirement | none | may | C3517 / `callsite(psm-function-sha256-v1-59976f906eea9d7295a7325585832885bfa5ebe7eefd6c4a0452d31ff82239d3,op=2) && (true)` | `O24613 (F3516 / op2)` |
| `O63946 (F9134 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C9134 / `callsite(psm-function-sha256-v1-ea89ef57523d631b3a9687db64257859f703aee81b6c86568c08dd3e2fa4a39c,op=2) && (true)` | `O63943 (F9134 / op2)` |
| `O8019 (F1145 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C1146 / `callsite(psm-function-sha256-v1-1e573e903de1568e6ac688aa5fcb652601d88bfff6a4753c54437e0bc4ce3e94,op=2) && (true)` | `O8016 (F1145 / op2)` |
| `O64702 (F9242 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C9242 / `callsite(psm-function-sha256-v1-ed388f773033fb5e743de545478e679aa07cbd4e05632760483da185104d310f,op=2) && (true)` | `O64699 (F9242 / op2)` |
| `O42949 (F6135 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C6136 / `callsite(psm-function-sha256-v1-9d69bc72f481f1625056dba67fe9936d5923db2461ace920294f5d3ce8af2cc0,op=2) && (true)` | `O42946 (F6135 / op2)` |
| `O20339 (relay_0 / V2)` | data pointer | 64 bits | upper requirement | read pointee | may | C2906 / `callsite(psm-function-sha256-v1-4a3a6d915269d8af25e423724907c09975264b295c6b8bdb8ba1370e89814c0c,op=2) && (true)` | `O20336 (relay_0 / op2)` |

_Showing 128 evenly sampled rows out of 30003; model counts and test assertions cover the complete result._

## Invocation-context field views

Each exact constant-address receiver route, including zero adjustment, can expose a caller-relative view of the callee's field. The caller invocation context and the callee field's local guard context are printed separately because their function-local predicates are not one conjunction. Projected certainty never exceeds either supporting route. Computed or ambiguous receiver routes remain unprojected.

| Callee field observation and local guard | Caller field view | Call binding | Invocation context |
|---|---|---|---|
| relay_9999 O2 / G0 +0x10 / 4 bytes / source guard C0 `true` | function F5514 / G5515 +0x10 / 4 bytes (delta +0x0, may) | function F5514 O2 -> relay_9999 O4 | C5515 / function F5514 / `callsite(psm-function-sha256-v1-8d0f618fb5bc0f04789e835e7368f52f394a034b4b1b89bac1691deabf5152ee,op=2) && (true)` |
| relay_9999 O2 / G5515 +0x10 / 4 bytes / source guard C5515 `true` | — | function F813 O2 -> function F5514 O2 | C814 / function F813 / `callsite(psm-function-sha256-v1-15c25e38fca68496087433d5a36ff5298c087d2e3f2fc9d7a929ccf33413fd62,op=2) && (true)` |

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
