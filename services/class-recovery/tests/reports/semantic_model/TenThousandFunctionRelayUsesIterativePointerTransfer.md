# TenThousandFunctionRelayUsesIterativePointerTransfer

A 10,000-function direct-call chain carries one Win64 RCX object pointer to a leaf field read. The model must preserve every adjacent ABI binding, propagate the pointer interpretation to the root without host recursion, and retain the leaf's +0x10 four-byte field.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-ten-thousand-function-relay-v1` |
| Model identity | `psm-model-sha256-v19-96fef9865611e298b65d5939cb8d52d7b381e9f4f0e49dbe00c8806ba0b00b6e` |
| Rule set | `program-semantic-model.rules.v20` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 10000 / 30001 / 40003 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 9999 / 0 |
| Relations / fields / type uses / frontiers | 40005 / 1 / 20002 / 0 |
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

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value and do not claim a pointee type. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|
| `O61117 (relay_9999 / V4)` | data pointer | 64 bits | lower alternative | must | C0 / `true` | `O61111 (relay_9999 / op2)` |
| `O1076 (F153 / V3)` | code pointer | unspecified | upper requirement | must | - | `O1072 (F153 / op2)` |
| `O2175 (F310 / V3)` | code pointer | unspecified | upper requirement | must | - | `O2171 (F310 / op2)` |
| `O3281 (F468 / V3)` | code pointer | unspecified | upper requirement | must | - | `O3277 (F468 / op2)` |
| `O4380 (F625 / V3)` | code pointer | unspecified | upper requirement | must | - | `O4376 (F625 / op2)` |
| `O5486 (F783 / V3)` | code pointer | unspecified | upper requirement | must | - | `O5482 (F783 / op2)` |
| `O6585 (F940 / V3)` | code pointer | unspecified | upper requirement | must | - | `O6581 (F940 / op2)` |
| `O7691 (F1098 / V3)` | code pointer | unspecified | upper requirement | must | - | `O7687 (F1098 / op2)` |
| `O8790 (F1255 / V3)` | code pointer | unspecified | upper requirement | must | - | `O8786 (F1255 / op2)` |
| `O9896 (F1413 / V3)` | code pointer | unspecified | upper requirement | must | - | `O9892 (F1413 / op2)` |
| `O10995 (F1570 / V3)` | code pointer | unspecified | upper requirement | must | - | `O10991 (F1570 / op2)` |
| `O12101 (F1728 / V3)` | code pointer | unspecified | upper requirement | must | - | `O12097 (F1728 / op2)` |
| `O13200 (F1885 / V3)` | code pointer | unspecified | upper requirement | must | - | `O13196 (F1885 / op2)` |
| `O14306 (F2043 / V3)` | code pointer | unspecified | upper requirement | must | - | `O14302 (F2043 / op2)` |
| `O15405 (F2200 / V3)` | code pointer | unspecified | upper requirement | must | - | `O15401 (F2200 / op2)` |
| `O16511 (F2358 / V3)` | code pointer | unspecified | upper requirement | must | - | `O16507 (F2358 / op2)` |
| `O17610 (F2515 / V3)` | code pointer | unspecified | upper requirement | must | - | `O17606 (F2515 / op2)` |
| `O18716 (F2673 / V3)` | code pointer | unspecified | upper requirement | must | - | `O18712 (F2673 / op2)` |
| `O19815 (F2830 / V3)` | code pointer | unspecified | upper requirement | must | - | `O19811 (F2830 / op2)` |
| `O20921 (F2988 / V3)` | code pointer | unspecified | upper requirement | must | - | `O20917 (F2988 / op2)` |
| `O22020 (F3145 / V3)` | code pointer | unspecified | upper requirement | must | - | `O22016 (F3145 / op2)` |
| `O23126 (F3303 / V3)` | code pointer | unspecified | upper requirement | must | - | `O23122 (F3303 / op2)` |
| `O24225 (F3460 / V3)` | code pointer | unspecified | upper requirement | must | - | `O24221 (F3460 / op2)` |
| `O25331 (F3618 / V3)` | code pointer | unspecified | upper requirement | must | - | `O25327 (F3618 / op2)` |
| `O26430 (F3775 / V3)` | code pointer | unspecified | upper requirement | must | - | `O26426 (F3775 / op2)` |
| `O27536 (F3933 / V3)` | code pointer | unspecified | upper requirement | must | - | `O27532 (F3933 / op2)` |
| `O28635 (F4090 / V3)` | code pointer | unspecified | upper requirement | must | - | `O28631 (F4090 / op2)` |
| `O29741 (F4248 / V3)` | code pointer | unspecified | upper requirement | must | - | `O29737 (F4248 / op2)` |
| `O30840 (F4405 / V3)` | code pointer | unspecified | upper requirement | must | - | `O30836 (F4405 / op2)` |
| `O31946 (F4563 / V3)` | code pointer | unspecified | upper requirement | must | - | `O31942 (F4563 / op2)` |
| `O33045 (F4720 / V3)` | code pointer | unspecified | upper requirement | must | - | `O33041 (F4720 / op2)` |
| `O34151 (F4878 / V3)` | code pointer | unspecified | upper requirement | must | - | `O34147 (F4878 / op2)` |
| `O35250 (F5035 / V3)` | code pointer | unspecified | upper requirement | must | - | `O35246 (F5035 / op2)` |
| `O36356 (F5193 / V3)` | code pointer | unspecified | upper requirement | must | - | `O36352 (F5193 / op2)` |
| `O37455 (F5350 / V3)` | code pointer | unspecified | upper requirement | must | - | `O37451 (F5350 / op2)` |
| `O38561 (F5508 / V3)` | code pointer | unspecified | upper requirement | must | - | `O38557 (F5508 / op2)` |
| `O39660 (F5665 / V3)` | code pointer | unspecified | upper requirement | must | - | `O39656 (F5665 / op2)` |
| `O40766 (F5823 / V3)` | code pointer | unspecified | upper requirement | must | - | `O40762 (F5823 / op2)` |
| `O41865 (F5980 / V3)` | code pointer | unspecified | upper requirement | must | - | `O41861 (F5980 / op2)` |
| `O42971 (F6138 / V3)` | code pointer | unspecified | upper requirement | must | - | `O42967 (F6138 / op2)` |
| `O44070 (F6295 / V3)` | code pointer | unspecified | upper requirement | must | - | `O44066 (F6295 / op2)` |
| `O45176 (F6453 / V3)` | code pointer | unspecified | upper requirement | must | - | `O45172 (F6453 / op2)` |
| `O46275 (F6610 / V3)` | code pointer | unspecified | upper requirement | must | - | `O46271 (F6610 / op2)` |
| `O47374 (F6767 / V3)` | code pointer | unspecified | upper requirement | must | - | `O47370 (F6767 / op2)` |
| `O48480 (F6925 / V3)` | code pointer | unspecified | upper requirement | must | - | `O48476 (F6925 / op2)` |
| `O49579 (F7082 / V3)` | code pointer | unspecified | upper requirement | must | - | `O49575 (F7082 / op2)` |
| `O50685 (F7240 / V3)` | code pointer | unspecified | upper requirement | must | - | `O50681 (F7240 / op2)` |
| `O51784 (F7397 / V3)` | code pointer | unspecified | upper requirement | must | - | `O51780 (F7397 / op2)` |
| `O52890 (F7555 / V3)` | code pointer | unspecified | upper requirement | must | - | `O52886 (F7555 / op2)` |
| `O53989 (F7712 / V3)` | code pointer | unspecified | upper requirement | must | - | `O53985 (F7712 / op2)` |
| `O55095 (F7870 / V3)` | code pointer | unspecified | upper requirement | must | - | `O55091 (F7870 / op2)` |
| `O56194 (F8027 / V3)` | code pointer | unspecified | upper requirement | must | - | `O56190 (F8027 / op2)` |
| `O57300 (F8185 / V3)` | code pointer | unspecified | upper requirement | must | - | `O57296 (F8185 / op2)` |
| `O58399 (F8342 / V3)` | code pointer | unspecified | upper requirement | must | - | `O58395 (F8342 / op2)` |
| `O59505 (F8500 / V3)` | code pointer | unspecified | upper requirement | must | - | `O59501 (F8500 / op2)` |
| `O60604 (F8657 / V3)` | code pointer | unspecified | upper requirement | must | - | `O60600 (F8657 / op2)` |
| `O61721 (F8816 / V3)` | code pointer | unspecified | upper requirement | must | - | `O61717 (F8816 / op2)` |
| `O62820 (F8973 / V3)` | code pointer | unspecified | upper requirement | must | - | `O62816 (F8973 / op2)` |
| `O63926 (F9131 / V3)` | code pointer | unspecified | upper requirement | must | - | `O63922 (F9131 / op2)` |
| `O65025 (F9288 / V3)` | code pointer | unspecified | upper requirement | must | - | `O65021 (F9288 / op2)` |
| `O66131 (F9446 / V3)` | code pointer | unspecified | upper requirement | must | - | `O66127 (F9446 / op2)` |
| `O67230 (F9603 / V3)` | code pointer | unspecified | upper requirement | must | - | `O67226 (F9603 / op2)` |
| `O68336 (F9761 / V3)` | code pointer | unspecified | upper requirement | must | - | `O68332 (F9761 / op2)` |
| `O69435 (F9918 / V3)` | code pointer | unspecified | upper requirement | must | - | `O69431 (F9918 / op2)` |
| `O45861 (F6551 / V2)` | data pointer | 64 bits | upper requirement | may | C6552 / `callsite(psm-function-sha256-v1-a7a9fdba88ed973c127b3c554798507fbb50354bc4a0f327fa8a55ed7dbd35e3,op=2) && (true)` | `O45858 (F6551 / op2)` |
| `O45672 (F6524 / V2)` | data pointer | 64 bits | upper requirement | may | C6525 / `callsite(psm-function-sha256-v1-a6ec8850c573bdbd453a83bf6c332bbcc5bcfa29a205165be65e4ef1644a9c10,op=2) && (true)` | `O45669 (F6524 / op2)` |
| `O45798 (F6542 / V2)` | data pointer | 64 bits | upper requirement | may | C6543 / `callsite(psm-function-sha256-v1-a77554fd5d14c234239edbe8448515134eb7caa71b2c6eb51984af2dd5803ea8,op=2) && (true)` | `O45795 (F6542 / op2)` |
| `O52161 (F7451 / V2)` | data pointer | 64 bits | upper requirement | may | C7452 / `callsite(psm-function-sha256-v1-be914d1ff8494e0aa36808b803d73532f2381786e6f57203aed9918c68ebe817,op=2) && (true)` | `O52158 (F7451 / op2)` |
| `O60232 (F8604 / V2)` | data pointer | 64 bits | upper requirement | may | C8605 / `callsite(psm-function-sha256-v1-dd5585e6377a90427c79e355408a391a3cffb2ad87d595215d0b538264d9bb8f,op=2) && (true)` | `O60229 (F8604 / op2)` |
| `O53645 (F7663 / V2)` | data pointer | 64 bits | upper requirement | may | C7664 / `callsite(psm-function-sha256-v1-c3ee10fcb274fae9fd98fb1b12c036684b65f46c91edaf283c865403ada7099a,op=2) && (true)` | `O53642 (F7663 / op2)` |
| `O13850 (F1978 / V2)` | data pointer | 64 bits | upper requirement | may | C1979 / `callsite(psm-function-sha256-v1-33ea196bcbb74499681a9501774f3d02bf82703d9a84f02000fdaee51ab68d2d,op=2) && (true)` | `O13847 (F1978 / op2)` |
| `O1404 (F200 / V2)` | data pointer | 64 bits | upper requirement | may | C201 / `callsite(psm-function-sha256-v1-04e7a17c9fe274b77502b88363aa7ca520bba6ab747545565978dad0573d0f6a,op=2) && (true)` | `O1401 (F200 / op2)` |
| `O48871 (F6981 / V2)` | data pointer | 64 bits | upper requirement | may | C6982 / `callsite(psm-function-sha256-v1-b271bbbe61d20456fb3ebb1417099447875bf24a6a2fc46f43b10972d4a78f2c,op=2) && (true)` | `O48868 (F6981 / op2)` |
| `O58545 (F8363 / V2)` | data pointer | 64 bits | upper requirement | may | C8364 / `callsite(psm-function-sha256-v1-d6c4016a7dd70d376ed7593c44e616ae2af141b254967e205051ea1a5eb814f3,op=2) && (true)` | `O58542 (F8363 / op2)` |
| `O58083 (F8297 / V2)` | data pointer | 64 bits | upper requirement | may | C8298 / `callsite(psm-function-sha256-v1-d4d965f3efb5322fa29709d3c6dd9578e1e0409dc598bded368b60915ab8f925,op=2) && (true)` | `O58080 (F8297 / op2)` |
| `O37727 (F5389 / V2)` | data pointer | 64 bits | upper requirement | may | C5390 / `callsite(psm-function-sha256-v1-89fc7f4a9cf1b75ca8f31e1a0ca8a99e6fd2dd1f4abacfcad6014b8c2690668f,op=2) && (true)` | `O37724 (F5389 / op2)` |
| `O52483 (F7497 / V2)` | data pointer | 64 bits | upper requirement | may | C7498 / `callsite(psm-function-sha256-v1-bfb5de919b2d48d81ecb0e6355cae69290f44549024df9d1a9974adc3f0291ad,op=2) && (true)` | `O52480 (F7497 / op2)` |
| `O49445 (F7063 / V2)` | data pointer | 64 bits | upper requirement | may | C7064 / `callsite(psm-function-sha256-v1-b496aa236042da6e881a513dc0b00aade79a067aba42aa39f95973d917f9dbef,op=2) && (true)` | `O49442 (F7063 / op2)` |
| `O56060 (F8008 / V2)` | data pointer | 64 bits | upper requirement | may | C8009 / `callsite(psm-function-sha256-v1-cd29de4980206ba32f70a788a4e2812b5ead252ad2a03673d1b4f53c3b4ac56b,op=2) && (true)` | `O56057 (F8008 / op2)` |
| `O44734 (F6390 / V2)` | data pointer | 64 bits | upper requirement | may | C6391 / `callsite(psm-function-sha256-v1-a3a8587742359607963a0f71334caa694320ced7775023cfdd8aa4cc81031a03,op=2) && (true)` | `O44731 (F6390 / op2)` |
| `O8033 (F1147 / V2)` | data pointer | 64 bits | upper requirement | may | C1148 / `callsite(psm-function-sha256-v1-1e61628e74023ccc600912753ab814c814b94bae5107910fee30b7c8ec594ac3,op=2) && (true)` | `O8030 (F1147 / op2)` |
| `O25267 (F3609 / V2)` | data pointer | 64 bits | upper requirement | may | C3610 / `callsite(psm-function-sha256-v1-5c408c0767e4f124acc69005ce86dbf14a00ebd136fd1986452cc836da11eb1f,op=2) && (true)` | `O25264 (F3609 / op2)` |
| `O26506 (F3786 / V2)` | data pointer | 64 bits | upper requirement | may | C3787 / `callsite(psm-function-sha256-v1-60d7ef7b2e96d3bb281099651dc52a427f2214c17e3280d41345b47371178e40,op=2) && (true)` | `O26503 (F3786 / op2)` |
| `O4211 (F601 / V2)` | data pointer | 64 bits | upper requirement | may | C602 / `callsite(psm-function-sha256-v1-0f5c9ba39e980681883fb88387ab3514e7e2b20bf4de21783e70f9bddb64bcb7,op=2) && (true)` | `O4208 (F601 / op2)` |
| `O25295 (F3613 / V2)` | data pointer | 64 bits | upper requirement | may | C3614 / `callsite(psm-function-sha256-v1-5c44e3638c374feff25976859324a44cdf57e4bd44830e9bd12927c72a8f88a6,op=2) && (true)` | `O25292 (F3613 / op2)` |
| `O32855 (F4693 / V2)` | data pointer | 64 bits | upper requirement | may | C4694 / `callsite(psm-function-sha256-v1-77fbbea0e35f6c64d5c78b8f4144cc094610cd12dcbeb50f6b41b56de4cc0783,op=2) && (true)` | `O32852 (F4693 / op2)` |
| `O52259 (F7465 / V2)` | data pointer | 64 bits | upper requirement | may | C7466 / `callsite(psm-function-sha256-v1-bf05a0733b1f39cefed1a2222323f7c8feaa6725b84f22dfbafe0d3b6de677c7,op=2) && (true)` | `O52256 (F7465 / op2)` |
| `O31875 (F4553 / V2)` | data pointer | 64 bits | upper requirement | may | C4554 / `callsite(psm-function-sha256-v1-7422edaf04ae97168db56ead265f92a3840f97c8e5c887ac9ced347433b53056,op=2) && (true)` | `O31872 (F4553 / op2)` |
| `O24497 (F3499 / V2)` | data pointer | 64 bits | upper requirement | may | C3500 / `callsite(psm-function-sha256-v1-593d288b814e72290b597fec96f82b2133b41ce4d2c80051409e2892acaa1433,op=2) && (true)` | `O24494 (F3499 / op2)` |
| `O11708 (F1672 / V2)` | data pointer | 64 bits | upper requirement | may | C1673 / `callsite(psm-function-sha256-v1-2c3a9c07badbf5a88990afc12e8e1e925bd05056d679c84d1bb3975c7a429de7,op=2) && (true)` | `O11705 (F1672 / op2)` |
| `O57411 (F8201 / V2)` | data pointer | 64 bits | upper requirement | may | C8202 / `callsite(psm-function-sha256-v1-d28662bbeeb518db3a7e7948d887ed0a8b9d1ea6e18b7e7ac8d18727b99da987,op=2) && (true)` | `O57408 (F8201 / op2)` |
| `O18036 (F2576 / V2)` | data pointer | 64 bits | upper requirement | may | C2577 / `callsite(psm-function-sha256-v1-43478970313028f54c70761804970ddea4dec9823402107502778e3a2ef383eb,op=2) && (true)` | `O18033 (F2576 / op2)` |
| `O10651 (F1521 / V2)` | data pointer | 64 bits | upper requirement | may | C1522 / `callsite(psm-function-sha256-v1-28978175f148c4dd9077a6f81a0183a8aa1fccde8b2b4fbdd240cdb20bceaef1,op=2) && (true)` | `O10648 (F1521 / op2)` |
| `O62497 (F8927 / V2)` | data pointer | 64 bits | upper requirement | may | C8927 / `callsite(psm-function-sha256-v1-e503ef3dd21fe3e3d894f1ebc2b48317091a64e8ae56e0166a85f5c4972e7a4f,op=2) && (true)` | `O62494 (F8927 / op2)` |
| `O18806 (F2686 / V2)` | data pointer | 64 bits | upper requirement | may | C2687 / `callsite(psm-function-sha256-v1-458f929e7a6d9231ae432cda513d82b936530c95b9d264a4e46302e8ed75ed96,op=2) && (true)` | `O18803 (F2686 / op2)` |
| `O16174 (F2310 / V2)` | data pointer | 64 bits | upper requirement | may | C2311 / `callsite(psm-function-sha256-v1-3c99ec42a6d10c546f1c8f50f28a050a05d9086050433118fdab25d67b4efcd2,op=2) && (true)` | `O16171 (F2310 / op2)` |
| `O51979 (F7425 / V2)` | data pointer | 64 bits | upper requirement | may | C7426 / `callsite(psm-function-sha256-v1-bdf9eddde4b12e8e337bd4c63de66748b907d980d7c4824a4e8534299fba793f,op=2) && (true)` | `O51976 (F7425 / op2)` |
| `O2937 (F419 / V2)` | data pointer | 64 bits | upper requirement | may | C420 / `callsite(psm-function-sha256-v1-0a88bc05af8591ecf44145631a2b1b3dc989304d54c046b06e6eb4395eb4bb7b,op=2) && (true)` | `O2934 (F419 / op2)` |
| `O368 (F52 / V2)` | data pointer | 64 bits | upper requirement | may | C53 / `callsite(psm-function-sha256-v1-017e256049392543b6f50ee768fedfa6cf29d5a238021030619bd113d4c01355,op=2) && (true)` | `O365 (F52 / op2)` |
| `O10574 (F1510 / V2)` | data pointer | 64 bits | upper requirement | may | C1511 / `callsite(psm-function-sha256-v1-2857226d2aebc1d9cd5468d6cec12177f1299a9fc7d49e0d21e08aa7431d7a5f,op=2) && (true)` | `O10571 (F1510 / op2)` |
| `O22320 (F3188 / V2)` | data pointer | 64 bits | upper requirement | may | C3189 / `callsite(psm-function-sha256-v1-50a5c7cac7d4856f679023306f3f2e1580ccd0e8ea34bb230af3f7338c810eac,op=2) && (true)` | `O22317 (F3188 / op2)` |
| `O67432 (F9632 / V2)` | data pointer | 64 bits | upper requirement | may | C9632 / `callsite(psm-function-sha256-v1-f7007e4840ba90017b4e1545a882733eb585a8b13a2b4d87c41511b817a97e9e,op=2) && (true)` | `O67429 (F9632 / op2)` |
| `O16888 (F2412 / V2)` | data pointer | 64 bits | upper requirement | may | C2413 / `callsite(psm-function-sha256-v1-3f65ddb2ce4b9926e5e9240c438112172e8a4a59699c2a7a343f7354231505ac,op=2) && (true)` | `O16885 (F2412 / op2)` |
| `O33135 (F4733 / V2)` | data pointer | 64 bits | upper requirement | may | C4734 / `callsite(psm-function-sha256-v1-791130cdfedbe70f4ea8b2891fead1ccbfec804e2e02ae412cf035784eef9e19,op=2) && (true)` | `O33132 (F4733 / op2)` |
| `O8313 (F1187 / V2)` | data pointer | 64 bits | upper requirement | may | C1188 / `callsite(psm-function-sha256-v1-1f9ab4e64365e4b20fc794d59770aeab79917f7e6feb5a30edda15dbf4231795,op=2) && (true)` | `O8310 (F1187 / op2)` |
| `O4029 (F575 / V2)` | data pointer | 64 bits | upper requirement | may | C576 / `callsite(psm-function-sha256-v1-0ea30d4f934c785206a16328a5fc0bd629b0e5cb9705559f7d4319cfe2a4badd,op=2) && (true)` | `O4026 (F575 / op2)` |
| `O55367 (F7909 / V2)` | data pointer | 64 bits | upper requirement | may | C7910 / `callsite(psm-function-sha256-v1-cacbfdd74a0e04cf9a06a093d0b46622e8b793c0d01aee8d4d746b29cbb15022,op=2) && (true)` | `O55364 (F7909 / op2)` |
| `O22012 (F3144 / V2)` | data pointer | 64 bits | upper requirement | may | C3145 / `callsite(psm-function-sha256-v1-4f8112dcc8f6f0e4a44104ecf291c3b09af4e83aed5ef5d259ddea9ad643262b,op=2) && (true)` | `O22009 (F3144 / op2)` |
| `O57810 (F8258 / V2)` | data pointer | 64 bits | upper requirement | may | C8259 / `callsite(psm-function-sha256-v1-d3cf4b2e57ec7f9d2d7c07be0b5af1454b3be130ef1a31cc2ddec704082db1a1,op=2) && (true)` | `O57807 (F8258 / op2)` |
| `O26562 (F3794 / V2)` | data pointer | 64 bits | upper requirement | may | C3795 / `callsite(psm-function-sha256-v1-611bfdd665de6113a2aff8abcc13e6813a591576fb11b3073622becbd12a2ecd,op=2) && (true)` | `O26559 (F3794 / op2)` |
| `O60218 (F8602 / V2)` | data pointer | 64 bits | upper requirement | may | C8603 / `callsite(psm-function-sha256-v1-dd4aac31ea82ea98e049517b33efdd51dc051a6ebadafd936e83024aed175922,op=2) && (true)` | `O60215 (F8602 / op2)` |
| `O6745 (F963 / V2)` | data pointer | 64 bits | upper requirement | may | C964 / `callsite(psm-function-sha256-v1-19c606ab67bdd1c35da88e60be1149a582764d56dc1088bf7c745a1577ba2ef0,op=2) && (true)` | `O6742 (F963 / op2)` |
| `O41206 (F5886 / V2)` | data pointer | 64 bits | upper requirement | may | C5887 / `callsite(psm-function-sha256-v1-96b968f85b4682101f1d3d140350a0f5d1185570125ddd4c1d0f0a6aaf4bd6c0,op=2) && (true)` | `O41203 (F5886 / op2)` |
| `O7802 (F1114 / V2)` | data pointer | 64 bits | upper requirement | may | C1115 / `callsite(psm-function-sha256-v1-1d84d1bec5d4d6b176e55e2bae10e99ab5429335aa5e1fd5a0f18a7aa2f984b1,op=2) && (true)` | `O7799 (F1114 / op2)` |
| `O65388 (F9340 / V2)` | data pointer | 64 bits | upper requirement | may | C9340 / `callsite(psm-function-sha256-v1-eff120e5aa313bb74e20516fb149d82aa886334c98e156ff7e9996c0686d2b78,op=2) && (true)` | `O65385 (F9340 / op2)` |
| `O13157 (F1879 / V2)` | data pointer | 64 bits | upper requirement | may | C1880 / `callsite(psm-function-sha256-v1-3113b12632df6a0ecc8ceb1e0aaea9b9a94ca368a5c9683aff2d5bd972f507e0,op=2) && (true)` | `O13154 (F1879 / op2)` |
| `O55612 (F7944 / V2)` | data pointer | 64 bits | upper requirement | may | C7945 / `callsite(psm-function-sha256-v1-cba7e1d8b426b413c008d21c7963e9a343f109f56362d46a7de230888dab1b56,op=2) && (true)` | `O55609 (F7944 / op2)` |
| `O37216 (F5316 / V2)` | data pointer | 64 bits | upper requirement | may | C5317 / `callsite(psm-function-sha256-v1-881f0f17850785062f600c05d3f8f26e097ae12047de7484dd0751a6ddf0bb7d,op=2) && (true)` | `O37213 (F5316 / op2)` |
| `O13241 (F1891 / V2)` | data pointer | 64 bits | upper requirement | may | C1892 / `callsite(psm-function-sha256-v1-315725392834bf7a45721e8b437c919156a59bd1adce80a68c4f532817268dab,op=2) && (true)` | `O13238 (F1891 / op2)` |
| `O41871 (F5981 / V2)` | data pointer | 64 bits | upper requirement | may | C5982 / `callsite(psm-function-sha256-v1-9931e276ba40c63dad1cb7d4ce50071a2033a6d3329a64adeb82deae241d0f4d,op=2) && (true)` | `O41868 (F5981 / op2)` |
| `O48052 (F6864 / V2)` | data pointer | 64 bits | upper requirement | may | C6865 / `callsite(psm-function-sha256-v1-af33afabbb8eb2399b48968562895fef9ddd1a70aa012713d0b39ae827059582,op=2) && (true)` | `O48049 (F6864 / op2)` |
| `O9202 (F1314 / V2)` | data pointer | 64 bits | upper requirement | may | C1315 / `callsite(psm-function-sha256-v1-22fd5b9cf22ae589a3d2a5d0abe5d84a018aedd539383576da1dd973840965bc,op=2) && (true)` | `O9199 (F1314 / op2)` |
| `O32001 (F4571 / V2)` | data pointer | 64 bits | upper requirement | may | C4572 / `callsite(psm-function-sha256-v1-74bd036fd07e74a9c67c50ab76f4c62267c6a73d1bd1e51f2eae6c58a6ad3d11,op=2) && (true)` | `O31998 (F4571 / op2)` |
| `O57712 (F8244 / V2)` | data pointer | 64 bits | upper requirement | may | C8245 / `callsite(psm-function-sha256-v1-d370b9dc6f88846a6b7dfac1ff4b39523b4d60e15c31ba67df3a3a7ae309a19b,op=2) && (true)` | `O57709 (F8244 / op2)` |
| `O63946 (F9134 / V2)` | data pointer | 64 bits | upper requirement | may | C9134 / `callsite(psm-function-sha256-v1-ea89ef57523d631b3a9687db64257859f703aee81b6c86568c08dd3e2fa4a39c,op=2) && (true)` | `O63943 (F9134 / op2)` |
| `O31196 (F4456 / V2)` | data pointer | 64 bits | upper requirement | may | C4457 / `callsite(psm-function-sha256-v1-71e231f1a6dd75d47df392129a07f88507d85094076cfb3f1dede28d4b259e10,op=2) && (true)` | `O31193 (F4456 / op2)` |
| `O21081 (F3011 / V2)` | data pointer | 64 bits | upper requirement | may | C3012 / `callsite(psm-function-sha256-v1-4c8a8d098f073355e35b372e90b6ba9b9064aa5f7cf5ca44219f2e85447cc494,op=2) && (true)` | `O21078 (F3011 / op2)` |
| `O20339 (relay_0 / V2)` | data pointer | 64 bits | upper requirement | may | C2906 / `callsite(psm-function-sha256-v1-4a3a6d915269d8af25e423724907c09975264b295c6b8bdb8ba1370e89814c0c,op=2) && (true)` | `O20336 (relay_0 / op2)` |

_Showing 128 evenly sampled rows out of 20002; model counts and test assertions cover the complete result._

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
