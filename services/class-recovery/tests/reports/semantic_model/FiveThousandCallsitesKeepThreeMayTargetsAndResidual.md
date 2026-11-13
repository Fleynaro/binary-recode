# FiveThousandCallsitesKeepThreeMayTargetsAndResidual

5,000 distinct functions each call through an unresolved RDX function pointer. The immutable analysis overlay lists the same three ABI-matched forwarding targets at every site and retains an unknown fourth alternative. Each known target's RCX-to-RAX argument/return route is therefore a MAY relation, never a must transfer. The report shows three callers and all targets while its model counts and assertions cover the complete 5,000-site fan-out.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-five-thousand-three-way-open-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 5003 / 20006 / 25006 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 15000 / 5000 |
| Relations / fields / type uses / frontiers | 70003 / 0 / 5000 / 15000 |
| Source instructions / exact encodings / observed bytes | 20003 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 16; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `l4_three_way_caller_1376` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_394` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_4830` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_1408` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_3432` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_1037` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_3051` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_3413` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_3047` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_3614` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_3789` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_868` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_288` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_4020` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_498` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `l4_three_way_caller_3873` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

_Showing 16 evenly sampled rows out of 5003; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `l4_three_way_caller_1376` at `ram:0x50005600` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_394` at `ram:0x500018a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_4830` at `ram:0x50012de0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_1408` at `ram:0x50005800` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_3432` at `ram:0x5000d680` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_1037` at `ram:0x500040d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_3051` at `ram:0x5000beb0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_3413` at `ram:0x5000d550` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_3047` at `ram:0x5000be70` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_3614` at `ram:0x5000e1e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_3789` at `ram:0x5000ecd0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_868` at `ram:0x50003640` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_288` at `ram:0x50001200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_4020` at `ram:0x5000fb40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_498` at `ram:0x50001f20` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `l4_three_way_caller_3873` at `ram:0x5000f210` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 16 evenly sampled rows out of 5003; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F0/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F333/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F667/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F1000/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F1334/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F1667/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F2000/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F2333/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F2667/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F3002/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F3335/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F3668/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F4002/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F4335/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F4668/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |
| F5002/O2 | l4_forward_target_c, l4_forward_target_b, l4_forward_target_a | `ram:0x60000000`, `ram:0x60000100`, `ram:0x60000200` | 0 | yes | no |

_Showing 16 evenly sampled rows out of 5000; model counts and test assertions cover the complete result._

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F0/O2"])
  STATIC_TARGET_0_0(["ram:0x60000000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_TARGET_0_1(["ram:0x60000100"])
  STATIC_TARGET_0_1 --> STATIC_CALL_0
  STATIC_TARGET_0_2(["ram:0x60000200"])
  STATIC_TARGET_0_2 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
  STATIC_CALL_333(["CALLIND F333/O2"])
  STATIC_TARGET_333_0(["ram:0x60000000"])
  STATIC_TARGET_333_0 --> STATIC_CALL_333
  STATIC_TARGET_333_1(["ram:0x60000100"])
  STATIC_TARGET_333_1 --> STATIC_CALL_333
  STATIC_TARGET_333_2(["ram:0x60000200"])
  STATIC_TARGET_333_2 --> STATIC_CALL_333
  STATIC_UNKNOWN_333(["residual unknown target"])
  STATIC_CALL_333 -.-> STATIC_UNKNOWN_333
  STATIC_CALL_666(["CALLIND F667/O2"])
  STATIC_TARGET_666_0(["ram:0x60000000"])
  STATIC_TARGET_666_0 --> STATIC_CALL_666
  STATIC_TARGET_666_1(["ram:0x60000100"])
  STATIC_TARGET_666_1 --> STATIC_CALL_666
  STATIC_TARGET_666_2(["ram:0x60000200"])
  STATIC_TARGET_666_2 --> STATIC_CALL_666
  STATIC_UNKNOWN_666(["residual unknown target"])
  STATIC_CALL_666 -.-> STATIC_UNKNOWN_666
  STATIC_CALL_999(["CALLIND F1000/O2"])
  STATIC_TARGET_999_0(["ram:0x60000000"])
  STATIC_TARGET_999_0 --> STATIC_CALL_999
  STATIC_TARGET_999_1(["ram:0x60000100"])
  STATIC_TARGET_999_1 --> STATIC_CALL_999
  STATIC_TARGET_999_2(["ram:0x60000200"])
  STATIC_TARGET_999_2 --> STATIC_CALL_999
  STATIC_UNKNOWN_999(["residual unknown target"])
  STATIC_CALL_999 -.-> STATIC_UNKNOWN_999
  STATIC_CALL_1333(["CALLIND F1334/O2"])
  STATIC_TARGET_1333_0(["ram:0x60000000"])
  STATIC_TARGET_1333_0 --> STATIC_CALL_1333
  STATIC_TARGET_1333_1(["ram:0x60000100"])
  STATIC_TARGET_1333_1 --> STATIC_CALL_1333
  STATIC_TARGET_1333_2(["ram:0x60000200"])
  STATIC_TARGET_1333_2 --> STATIC_CALL_1333
  STATIC_UNKNOWN_1333(["residual unknown target"])
  STATIC_CALL_1333 -.-> STATIC_UNKNOWN_1333
  STATIC_CALL_1666(["CALLIND F1667/O2"])
  STATIC_TARGET_1666_0(["ram:0x60000000"])
  STATIC_TARGET_1666_0 --> STATIC_CALL_1666
  STATIC_TARGET_1666_1(["ram:0x60000100"])
  STATIC_TARGET_1666_1 --> STATIC_CALL_1666
  STATIC_TARGET_1666_2(["ram:0x60000200"])
  STATIC_TARGET_1666_2 --> STATIC_CALL_1666
  STATIC_UNKNOWN_1666(["residual unknown target"])
  STATIC_CALL_1666 -.-> STATIC_UNKNOWN_1666
  STATIC_CALL_1999(["CALLIND F2000/O2"])
  STATIC_TARGET_1999_0(["ram:0x60000000"])
  STATIC_TARGET_1999_0 --> STATIC_CALL_1999
  STATIC_TARGET_1999_1(["ram:0x60000100"])
  STATIC_TARGET_1999_1 --> STATIC_CALL_1999
  STATIC_TARGET_1999_2(["ram:0x60000200"])
  STATIC_TARGET_1999_2 --> STATIC_CALL_1999
  STATIC_UNKNOWN_1999(["residual unknown target"])
  STATIC_CALL_1999 -.-> STATIC_UNKNOWN_1999
  STATIC_CALL_2332(["CALLIND F2333/O2"])
  STATIC_TARGET_2332_0(["ram:0x60000000"])
  STATIC_TARGET_2332_0 --> STATIC_CALL_2332
  STATIC_TARGET_2332_1(["ram:0x60000100"])
  STATIC_TARGET_2332_1 --> STATIC_CALL_2332
  STATIC_TARGET_2332_2(["ram:0x60000200"])
  STATIC_TARGET_2332_2 --> STATIC_CALL_2332
  STATIC_UNKNOWN_2332(["residual unknown target"])
  STATIC_CALL_2332 -.-> STATIC_UNKNOWN_2332
  STATIC_CALL_2666(["CALLIND F2667/O2"])
  STATIC_TARGET_2666_0(["ram:0x60000000"])
  STATIC_TARGET_2666_0 --> STATIC_CALL_2666
  STATIC_TARGET_2666_1(["ram:0x60000100"])
  STATIC_TARGET_2666_1 --> STATIC_CALL_2666
  STATIC_TARGET_2666_2(["ram:0x60000200"])
  STATIC_TARGET_2666_2 --> STATIC_CALL_2666
  STATIC_UNKNOWN_2666(["residual unknown target"])
  STATIC_CALL_2666 -.-> STATIC_UNKNOWN_2666
  STATIC_CALL_2999(["CALLIND F3002/O2"])
  STATIC_TARGET_2999_0(["ram:0x60000000"])
  STATIC_TARGET_2999_0 --> STATIC_CALL_2999
  STATIC_TARGET_2999_1(["ram:0x60000100"])
  STATIC_TARGET_2999_1 --> STATIC_CALL_2999
  STATIC_TARGET_2999_2(["ram:0x60000200"])
  STATIC_TARGET_2999_2 --> STATIC_CALL_2999
  STATIC_UNKNOWN_2999(["residual unknown target"])
  STATIC_CALL_2999 -.-> STATIC_UNKNOWN_2999
  STATIC_CALL_3332(["CALLIND F3335/O2"])
  STATIC_TARGET_3332_0(["ram:0x60000000"])
  STATIC_TARGET_3332_0 --> STATIC_CALL_3332
  STATIC_TARGET_3332_1(["ram:0x60000100"])
  STATIC_TARGET_3332_1 --> STATIC_CALL_3332
  STATIC_TARGET_3332_2(["ram:0x60000200"])
  STATIC_TARGET_3332_2 --> STATIC_CALL_3332
  STATIC_UNKNOWN_3332(["residual unknown target"])
  STATIC_CALL_3332 -.-> STATIC_UNKNOWN_3332
  STATIC_CALL_3665(["CALLIND F3668/O2"])
  STATIC_TARGET_3665_0(["ram:0x60000000"])
  STATIC_TARGET_3665_0 --> STATIC_CALL_3665
  STATIC_TARGET_3665_1(["ram:0x60000100"])
  STATIC_TARGET_3665_1 --> STATIC_CALL_3665
  STATIC_TARGET_3665_2(["ram:0x60000200"])
  STATIC_TARGET_3665_2 --> STATIC_CALL_3665
  STATIC_UNKNOWN_3665(["residual unknown target"])
  STATIC_CALL_3665 -.-> STATIC_UNKNOWN_3665
  STATIC_CALL_3999(["CALLIND F4002/O2"])
  STATIC_TARGET_3999_0(["ram:0x60000000"])
  STATIC_TARGET_3999_0 --> STATIC_CALL_3999
  STATIC_TARGET_3999_1(["ram:0x60000100"])
  STATIC_TARGET_3999_1 --> STATIC_CALL_3999
  STATIC_TARGET_3999_2(["ram:0x60000200"])
  STATIC_TARGET_3999_2 --> STATIC_CALL_3999
  STATIC_UNKNOWN_3999(["residual unknown target"])
  STATIC_CALL_3999 -.-> STATIC_UNKNOWN_3999
  STATIC_CALL_4332(["CALLIND F4335/O2"])
  STATIC_TARGET_4332_0(["ram:0x60000000"])
  STATIC_TARGET_4332_0 --> STATIC_CALL_4332
  STATIC_TARGET_4332_1(["ram:0x60000100"])
  STATIC_TARGET_4332_1 --> STATIC_CALL_4332
  STATIC_TARGET_4332_2(["ram:0x60000200"])
  STATIC_TARGET_4332_2 --> STATIC_CALL_4332
  STATIC_UNKNOWN_4332(["residual unknown target"])
  STATIC_CALL_4332 -.-> STATIC_UNKNOWN_4332
  STATIC_CALL_4665(["CALLIND F4668/O2"])
  STATIC_TARGET_4665_0(["ram:0x60000000"])
  STATIC_TARGET_4665_0 --> STATIC_CALL_4665
  STATIC_TARGET_4665_1(["ram:0x60000100"])
  STATIC_TARGET_4665_1 --> STATIC_CALL_4665
  STATIC_TARGET_4665_2(["ram:0x60000200"])
  STATIC_TARGET_4665_2 --> STATIC_CALL_4665
  STATIC_UNKNOWN_4665(["residual unknown target"])
  STATIC_CALL_4665 -.-> STATIC_UNKNOWN_4665
  STATIC_CALL_4999(["CALLIND F5002/O2"])
  STATIC_TARGET_4999_0(["ram:0x60000000"])
  STATIC_TARGET_4999_0 --> STATIC_CALL_4999
  STATIC_TARGET_4999_1(["ram:0x60000100"])
  STATIC_TARGET_4999_1 --> STATIC_CALL_4999
  STATIC_TARGET_4999_2(["ram:0x60000200"])
  STATIC_TARGET_4999_2 --> STATIC_CALL_4999
  STATIC_UNKNOWN_4999(["residual unknown target"])
  STATIC_CALL_4999 -.-> STATIC_UNKNOWN_4999
```

## Function l4_forward_target_a

Entry: `ram:0x60000000`; graph revision: 1; operations: 2; values: 2.

### Independent source-model oracle

```c
The three listed targets forward RCX to RAX. This one static CALLIND belongs to a 5,000-site set; every site also retains an unresolved target alternative.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x60000000 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x60000000 | 1 | RETURN | - | register:0x0:8 |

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

## Function l4_forward_target_b

Entry: `ram:0x60000100`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
The three listed targets forward RCX to RAX. This one static CALLIND belongs to a 5,000-site set; every site also retains an unresolved target alternative.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x60000100 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x60000100 | 1 | RETURN | - | register:0x0:8 |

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

## Function l4_forward_target_c

Entry: `ram:0x60000200`; graph revision: 3; operations: 2; values: 2.

### Independent source-model oracle

```c
The three listed targets forward RCX to RAX. This one static CALLIND belongs to a 5,000-site set; every site also retains an unresolved target alternative.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x60000200 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x60000200 | 1 | RETURN | - | register:0x0:8 |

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

## Function l4_three_way_caller_0

Entry: `ram:0x50000000`; graph revision: 4; operations: 4; values: 5.

### Independent source-model oracle

```c
The three listed targets forward RCX to RAX. This one static CALLIND belongs to a 5,000-site set; every site also retains an unresolved target alternative.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50000000 | 0 | COPY | register:0x8:8 | const:0x90000000:8 |
| ram:0x50000001 | 0 | CALLIND | - | register:0x10:8 |
| ram:0x50000002 | 0 | COPY | unique:0x50000100:8 | register:0x0:8 |
| ram:0x50000003 | 0 | RETURN | - | unique:0x50000100:8 |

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

## Function l4_three_way_caller_2500

Entry: `ram:0x50009c40`; graph revision: 2504; operations: 4; values: 5.

### Independent source-model oracle

```c
The three listed targets forward RCX to RAX. This one static CALLIND belongs to a 5,000-site set; every site also retains an unresolved target alternative.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50009c40 | 0 | COPY | register:0x8:8 | const:0x90004e20:8 |
| ram:0x50009c41 | 0 | CALLIND | - | register:0x10:8 |
| ram:0x50009c42 | 0 | COPY | unique:0x50009d40:8 | register:0x0:8 |
| ram:0x50009c43 | 0 | RETURN | - | unique:0x50009d40:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / unconditional| B_F4_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function l4_three_way_caller_4999

Entry: `ram:0x50013870`; graph revision: 5003; operations: 4; values: 5.

### Independent source-model oracle

```c
The three listed targets forward RCX to RAX. This one static CALLIND belongs to a 5,000-site set; every site also retains an unresolved target alternative.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x50013870 | 0 | COPY | register:0x8:8 | const:0x90009c38:8 |
| ram:0x50013871 | 0 | CALLIND | - | register:0x10:8 |
| ram:0x50013872 | 0 | COPY | unique:0x50013970:8 | register:0x0:8 |
| ram:0x50013873 | 0 | RETURN | - | unique:0x50013970:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F5([function entry])
  B_F5_1["block 1"]
  B_F5_2["block 2"]
  ENTRY_F5 -->|entry e1| B_F5_1
  B_F5_1 -->|e2 / unconditional| B_F5_2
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
| 0 | O4 (F0/V1), O6 (F0/V3) |
| 666 | O3001 (F333/V1), O3003 (F333/V3) |
| 1333 | O6002 (F667/V1), O6004 (F667/V3) |
| 2000 | O9000 (F1000/V2), O9002 (F1000/V4) |
| 2667 | O12005 (F1334/V1), O12007 (F1334/V3) |
| 3334 | O15003 (F1667/V2), O15005 (F1667/V4) |
| 4000 | O18000 (F2000/V2), O18002 (F2000/V4) |
| 4667 | O21005 (F2334/V1), O21007 (F2334/V3) |
| 5334 | O24003 (F2667/V2), O24005 (F2667/V4) |
| 6001 | O27007 (F3002/V1), O27009 (F3002/V3) |
| 6668 | O30005 (F3335/V2), O30007 (F3335/V4) |
| 7334 | O33002 (F3668/V2), O33004 (F3668/V4) |
| 8001 | O36007 (F4002/V1), O36009 (F4002/V3) |
| 8668 | O39005 (F4335/V2), O39007 (F4335/V4) |
| 9335 | O42010 (F4669/V1), O42012 (F4669/V3) |
| 10002 | O45008 (F5002/V2), O45010 (F5002/V4) |

_Showing 16 evenly sampled rows out of 10003; model counts and test assertions cover the complete result._

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O4, O6 | `copy.same-width.bits.v1` |
| 666 | O3001, O3003 | `copy.same-width.bits.v1` |
| 1333 | O6002, O6004 | `copy.same-width.bits.v1` |
| 2000 | O9000, O9002 | `copy.same-width.bits.v1` |
| 2667 | O12005, O12007 | `copy.same-width.bits.v1` |
| 3334 | O15003, O15005 | `copy.same-width.bits.v1` |
| 4000 | O18000, O18002 | `copy.same-width.bits.v1` |
| 4667 | O21005, O21007 | `copy.same-width.bits.v1` |
| 5334 | O24003, O24005 | `copy.same-width.bits.v1` |
| 6001 | O27007, O27009 | `copy.same-width.bits.v1` |
| 6668 | O30005, O30007 | `copy.same-width.bits.v1` |
| 7334 | O33002, O33004 | `copy.same-width.bits.v1` |
| 8001 | O36007, O36009 | `copy.same-width.bits.v1` |
| 8668 | O39005, O39007 | `copy.same-width.bits.v1` |
| 9335 | O42010, O42012 | `copy.same-width.bits.v1` |
| 10002 | O45008, O45010 | `copy.same-width.bits.v1` |

_Showing 16 evenly sampled rows out of 10003; model counts and test assertions cover the complete result._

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
| `O8 (F0 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (F0 / op2)` |
| `O3005 (F333 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2998 (F333 / op2)` |
| `O6006 (F667 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O5999 (F667 / op2)` |
| `O9003 (F1000 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O8996 (F1000 / op2)` |
| `O12009 (F1334 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O12002 (F1334 / op2)` |
| `O15006 (F1667 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O14999 (F1667 / op2)` |
| `O18003 (F2000 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17996 (F2000 / op2)` |
| `O21000 (F2333 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O20993 (F2333 / op2)` |
| `O24006 (F2667 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23999 (F2667 / op2)` |
| `O27011 (F3002 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O27004 (F3002 / op2)` |
| `O30008 (F3335 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O30001 (F3335 / op2)` |
| `O33005 (F3668 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O32998 (F3668 / op2)` |
| `O36011 (F4002 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O36004 (F4002 / op2)` |
| `O39008 (F4335 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O39001 (F4335 / op2)` |
| `O42005 (F4668 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O41998 (F4668 / op2)` |
| `O45011 (F5002 / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O45004 (F5002 / op2)` |

_Showing 16 evenly sampled rows out of 5000; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | O26408 | - | - | No typed atoms | - | - | - | - |
| C1333 | 0 | yes | F333 | O3001 | - | - | No typed atoms | - | - | - | - |
| C2666 | 0 | yes | F667 | O6002 | - | - | No typed atoms | - | - | - | - |
| C3999 | 0 | yes | F1000 | O8999 | - | - | No typed atoms | - | - | - | - |
| C5333 | 0 | yes | F1334 | O12005 | - | - | No typed atoms | - | - | - | - |
| C6666 | 0 | yes | F1667 | O15002 | - | - | No typed atoms | - | - | - | - |
| C7999 | 0 | yes | F2000 | O17999 | - | - | No typed atoms | - | - | - | - |
| C9332 | 0 | yes | F2334 | O26408 | - | - | No typed atoms | - | - | - | - |
| C10666 | 0 | yes | F2667 | O24002 | - | - | No typed atoms | - | - | - | - |
| C11999 | 0 | yes | F3002 | O27007 | - | - | No typed atoms | - | - | - | - |
| C13332 | 0 | yes | F3336 | O26408 | - | - | No typed atoms | - | - | - | - |
| C14665 | 0 | yes | F3669 | O33010 | - | - | No typed atoms | - | - | - | - |
| C15999 | 0 | yes | F4002 | O36007 | - | - | No typed atoms | - | - | - | - |
| C17332 | 0 | yes | F4336 | O26408 | - | - | No typed atoms | - | - | - | - |
| C18665 | 0 | yes | F4669 | O42010 | - | - | No typed atoms | - | - | - | - |
| C19999 | 0 | yes | F5002 | O45007 | - | - | No typed atoms | - | - | - | - |

_Showing 16 evenly sampled rows out of 20000; model counts and test assertions cover the complete result._

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

The diagram and following table show 16 evenly sampled relations out of 70003; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O5["F0 / V2"]
  O7["F0 / V4"]
  O3002["F333 / V2"]
  O4907["F545 / V1"]
  O4908["F545 / V2"]
  O6507["F723 / V2"]
  O9998["F1111 / V1"]
  O13499["F1500 / V1"]
  O17000["F1889 / V1"]
  O20501["F2278 / V1"]
  O20996["F2333 / V1"]
  O20998["F2333 / V3"]
  O24002["F2667 / V1"]
  O24171["F2686 / V1"]
  O24172["F2686 / V2"]
  O26407["F2935 / V1"]
  O26408["F2935 / V2"]
  O27512["F3058 / V2"]
  O31013["F3447 / V2"]
  O34514["F3836 / V2"]
  O38015["F4225 / V2"]
  O41516["F4614 / V2"]
  O42002["F4668 / V2"]
  O42004["F4668 / V4"]
  O45007["F5002 / V1"]
  O7 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O5
  O20996 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20994| O20998
  O42004 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O41997| O42002
  O3002 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1332 / boundary O2998| O26408
  O6507 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2888 / boundary O6503| O26408
  O4907 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4443 / boundary O9995| O9998
  O24171 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5998 / boundary O13496| O13499
  O24171 -.->|call return / call return transfer / 0..64 to 0..64 / c7554 / boundary O16997| O17000
  O26407 -.->|exact bits / call return transfer / 0..64 to 0..64 / c9109 / boundary O20498| O20501
  O26407 -.->|call return / call return transfer / 0..64 to 0..64 / c10665 / boundary O23999| O24002
  O27512 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c12220 / boundary O27508| O4908
  O31013 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c13776 / boundary O31009| O24172
  O34514 -.->|call argument / call argument transfer / 0..64 to 0..64 / c15332 / boundary O34510| O24172
  O38015 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c16888 / boundary O38011| O26408
  O41516 -.->|call argument / call argument transfer / 0..64 to 0..64 / c18444 / boundary O41512| O26408
  O4907 -.->|exact bits / call return transfer / 0..64 to 0..64 / c19999 / boundary O45004| O45007
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | exact identity | O7 | [0,64) | O5 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O20996 | [0,64) | O20998 | [0,64) | - | `true` | must | 20994 |
| exact bits | exact identity | O42004 | [0,64) | O42002 | [0,64) | - | `true` | must | 41997 |
| exact bits | call argument transfer | O3002 | [0,64) | O26408 | [0,64) | 1332 | `true` | may | 2998 |
| call argument | call argument transfer | O6507 | [0,64) | O26408 | [0,64) | 2888 | `true` | may | 6503 |
| exact bits | call return transfer | O4907 | [0,64) | O9998 | [0,64) | 4443 | `target(l4_forward_target_c@ram:1610613248)` | may | 9995 |
| exact bits | call return transfer | O24171 | [0,64) | O13499 | [0,64) | 5998 | `target(l4_forward_target_b@ram:1610612992)` | may | 13496 |
| call return | call return transfer | O24171 | [0,64) | O17000 | [0,64) | 7554 | `target(l4_forward_target_b@ram:1610612992)` | may | 16997 |
| exact bits | call return transfer | O26407 | [0,64) | O20501 | [0,64) | 9109 | `target(l4_forward_target_a@ram:1610612736)` | may | 20498 |
| call return | call return transfer | O26407 | [0,64) | O24002 | [0,64) | 10665 | `target(l4_forward_target_a@ram:1610612736)` | may | 23999 |
| exact bits | call argument transfer | O27512 | [0,64) | O4908 | [0,64) | 12220 | `true` | may | 27508 |
| exact bits | call argument transfer | O31013 | [0,64) | O24172 | [0,64) | 13776 | `true` | may | 31009 |
| call argument | call argument transfer | O34514 | [0,64) | O24172 | [0,64) | 15332 | `true` | may | 34510 |
| exact bits | call argument transfer | O38015 | [0,64) | O26408 | [0,64) | 16888 | `true` | may | 38011 |
| call argument | call argument transfer | O41516 | [0,64) | O26408 | [0,64) | 18444 | `true` | may | 41512 |
| exact bits | call return transfer | O4907 | [0,64) | O45007 | [0,64) | 19999 | `target(l4_forward_target_c@ram:1610613248)` | may | 45004 |

## Independent machine oracle

### MUST

- Every one of the 5,000 static CALLIND boundaries retains exactly three distinct target identities and three target addresses.
- Every known target receives one MAY RCX argument relation and contributes one MAY RAX return relation per callsite.
- Every callsite keeps a residual unknown frontier; no static target set is claimed exhaustive.

### MAY

- The function pointer always names one of the three installed target bodies.
- Any listed candidate's argument and return transfer is guaranteed despite the open target remainder.

### MUST NOT

- The 5,000 caller bodies each retain one static indirect boundary; three target identities are shared without per-call graph cloning.

## Unresolved frontiers

- **static_dispatch_symbolic_input** at `function#0/O2`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_symbolic_input** at `function#1000/O2`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_symbolic_input** at `function#2000/O2`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_symbolic_input** at `function#3002/O2`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_symbolic_input** at `function#4002/O2`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **static_dispatch_symbolic_input** at `function#5002/O2`: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **residual_unknown_call_target** at `function#499/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#1000/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#1500/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#2000/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#2500/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#3002/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#3502/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#4002/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#4502/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
- **residual_unknown_call_target** at `function#5002/V1` / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.

_Showing 16 evenly sampled rows out of 15000; model counts and test assertions cover the complete result._
