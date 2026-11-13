# TwoHundredThousandFunctionInventoryKeepsPerCallContexts

A 200,000-function program contains 199,999 callers that pass an untouched RCX input to one shared handler. The semantic index must materialize the demanded caller-entry slices without adding Low P-code COPY rows. The test checks the default whole-program function tier, exact Low P-code operation coverage, per-call argument facts, and distinct invocation contexts without conflating inventory scale with extreme call depth. The reports show two caller graphs and the handler while their semantic summary records whole-model counts. The raw DFG traversal starts at caller 0's RETURN constant: its backward slice is complete and source-less, while the forward diagram shows the local return edge. The semantic relation graph shows the symbolic caller sources and exact assertions cover all 199,999 bindings.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scale-two-hundred-thousand-function-fanin-v2` |
| Global DFG target epoch | 50 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 200000 / 400000 / 400000 |
| Symbolic implicit-entry ports | 199999 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 199999 / 0 |
| Relations / fields / type uses / frontiers | 399999 / 0 / 199999 / 0 |
| Source instructions / exact encodings / observed bytes | 400000 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |
| Detail rows per section | Up to 128; oversized sections are evenly sampled |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `scale_caller_40374` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_175593` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_6491` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_44200` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_38333` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_125131` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_164945` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_64433` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_113550` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_79196` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_103309` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_158125` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_141125` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_18901` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_149660` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_40021` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_62954` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_141730` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_174895` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_170750` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_947` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_91069` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_39698` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_154919` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_95429` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_77648` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_142793` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_45624` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_68023` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_119359` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_190899` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_101968` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_169720` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_140953` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_14934` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_178697` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_195754` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_135683` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_72063` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_77359` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_159737` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_46133` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_33053` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_66303` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_171721` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_107363` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_67999` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_7340` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_163896` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_118525` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_7260` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_134255` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_23342` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_197913` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_156272` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_26700` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_135658` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_54609` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_32410` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_21505` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_159355` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_124985` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_138879` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_111235` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_103523` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_73589` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_191540` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_191359` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_6161` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_55928` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_132807` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_90925` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_163491` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_127908` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_50571` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_126789` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_165514` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_128251` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_86937` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_117681` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_126516` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_121388` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_168001` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_157397` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_95464` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_137141` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_32333` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_186527` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_28121` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_176443` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_94273` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_91342` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_167198` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_125327` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_35661` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_179488` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_55082` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_169275` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_173781` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_92101` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_183675` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_198311` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_195139` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_60608` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_66880` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_88849` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_83255` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_18393` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_109012` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_157603` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_74994` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_30405` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_191084` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_127941` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_187477` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_16135` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_65696` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_153262` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_113011` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_17100` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_85391` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_28387` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_104236` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_165993` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_176361` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_45702` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_51866` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `scale_caller_167312` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

_Showing 128 evenly sampled rows out of 200000; model counts and test assertions cover the complete result._

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `scale_caller_40374` at `ram:0x3009db60` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_175593` at `ram:0x302ade90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_6491` at `ram:0x300195b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_44200` at `ram:0x300aca80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_38333` at `ram:0x30095bd0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_125131` at `ram:0x301e8cb0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_164945` at `ram:0x30284510` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_64433` at `ram:0x300fbb10` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_113550` at `ram:0x301bb8e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_79196` at `ram:0x301355c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_103309` at `ram:0x301938d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_158125` at `ram:0x30269ad0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_141125` at `ram:0x30227450` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_18901` at `ram:0x30049d50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_149660` at `ram:0x302489c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_40021` at `ram:0x3009c550` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_62954` at `ram:0x300f5ea0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_141730` at `ram:0x30229a20` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_174895` at `ram:0x302ab2f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_170750` at `ram:0x3029afe0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_947` at `ram:0x30003b30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_91069` at `ram:0x30163bd0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_39698` at `ram:0x3009b120` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_154919` at `ram:0x3025d270` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_95429` at `ram:0x30174c50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_77648` at `ram:0x3012f500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_142793` at `ram:0x3022dc90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_45624` at `ram:0x300b2380` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_68023` at `ram:0x30109b70` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_119359` at `ram:0x301d23f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_190899` at `ram:0x302e9b30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_101968` at `ram:0x3018e500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_169720` at `ram:0x30296f80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_140953` at `ram:0x30226990` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_14934` at `ram:0x3003a560` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_178697` at `ram:0x302ba090` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_195754` at `ram:0x302fcaa0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_135683` at `ram:0x30212030` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_72063` at `ram:0x301197f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_77359` at `ram:0x3012e2f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_159737` at `ram:0x3026ff90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_46133` at `ram:0x300b4350` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_33053` at `ram:0x300811d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_66303` at `ram:0x30102ff0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_171721` at `ram:0x3029ec90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_107363` at `ram:0x301a3630` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_67999` at `ram:0x301099f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_7340` at `ram:0x3001cac0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_163896` at `ram:0x30280380` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_118525` at `ram:0x301cefd0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_7260` at `ram:0x3001c5c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_134255` at `ram:0x3020c6f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_23342` at `ram:0x3005b2e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_197913` at `ram:0x30305190` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_156272` at `ram:0x30262700` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_26700` at `ram:0x300684c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_135658` at `ram:0x30211ea0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_54609` at `ram:0x300d5510` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_32410` at `ram:0x3007e9a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_21505` at `ram:0x30054010` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_159355` at `ram:0x3026e7b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_124985` at `ram:0x301e8390` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_138879` at `ram:0x3021e7f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_111235` at `ram:0x301b2830` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_103523` at `ram:0x30194630` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_73589` at `ram:0x3011f750` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_191540` at `ram:0x302ec340` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_191359` at `ram:0x302eb7f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_6161` at `ram:0x30018110` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_55928` at `ram:0x300da780` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_132807` at `ram:0x30206c70` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_90925` at `ram:0x301632d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_163491` at `ram:0x3027ea30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_127908` at `ram:0x301f3a40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_50571` at `ram:0x300c58b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_126789` at `ram:0x301ef450` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_165514` at `ram:0x302868a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_128251` at `ram:0x301f4fb0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_86937` at `ram:0x30153990` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_117681` at `ram:0x301cbb10` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_126516` at `ram:0x301ee340` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_121388` at `ram:0x301da2c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_168001` at `ram:0x30290410` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_157397` at `ram:0x30266d50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_95464` at `ram:0x30174e80` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_137141` at `ram:0x30217b50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_32333` at `ram:0x3007e4d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_186527` at `ram:0x302d89f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_28121` at `ram:0x3006dd90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_176443` at `ram:0x302b13b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_94273` at `ram:0x30170410` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_91342` at `ram:0x30164ce0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_167198` at `ram:0x3028d1e0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_125327` at `ram:0x301e98f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_35661` at `ram:0x3008b4d0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_179488` at `ram:0x302bd200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_55082` at `ram:0x300d72a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_169275` at `ram:0x302953b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_173781` at `ram:0x302a6d50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_92101` at `ram:0x30167c50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_183675` at `ram:0x302cd7b0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_198311` at `ram:0x30306a70` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_195139` at `ram:0x302fa430` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_60608` at `ram:0x300ecc00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_66880` at `ram:0x30105400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_88849` at `ram:0x3015b110` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_83255` at `ram:0x30145370` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_18393` at `ram:0x30047d90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_109012` at `ram:0x301a9d40` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_157603` at `ram:0x30267a30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_74994` at `ram:0x30124f20` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_30405` at `ram:0x30076c50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_191084` at `ram:0x302ea6c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_127941` at `ram:0x301f3c50` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_187477` at `ram:0x302dc550` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_16135` at `ram:0x3003f070` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_65696` at `ram:0x30100a00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_153262` at `ram:0x30256ae0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_113011` at `ram:0x301b9730` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_17100` at `ram:0x30042cc0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_85391` at `ram:0x3014d8f0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_28387` at `ram:0x3006ee30` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_104236` at `ram:0x301972c0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_165993` at `ram:0x30288690` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_176361` at `ram:0x302b0e90` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_45702` at `ram:0x300b2860` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_51866` at `ram:0x300ca9a0` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `scale_caller_167312` at `ram:0x3028d900` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

_Showing 128 evenly sampled rows out of 200000; model counts and test assertions cover the complete result._

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function scale_caller_0

Entry: `ram:0x30000000`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
// Caller 0: forwards its untouched symbolic RCX input to the shared handler.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x30000001 | 0 | CALL | - | const:0x3030d3f0:8 |
| ram:0x30000002 | 0 | RETURN | - | const:0x0:8 |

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

## Function scale_caller_100000

Entry: `ram:0x30186a00`; graph revision: 100002; operations: 2; values: 2.

### Independent source-model oracle

```c
// Middle caller: contributes an independent context at the shared handler.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x30186a01 | 0 | CALL | - | const:0x3030d3f0:8 |
| ram:0x30186a02 | 0 | RETURN | - | const:0x0:8 |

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

## Function scale_shared_handler

Entry: `ram:0x3030d3f0`; graph revision: 1; operations: 2; values: 2.

### Independent source-model oracle

```c
// Shared handler: reads RCX and returns the value through RAX.
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x3030d3f0 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x3030d3f1 | 0 | RETURN | - | register:0x0:8 |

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
| 0 | O773110 (F193277/V1), O773111 (F193277/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O773110, O773111 | `copy.same-width.bits.v1` |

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
| `O2 (F0 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O0 (F0 / op1)` |
| `O6298 (F1574 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O6296 (F1574 / op1)` |
| `O12598 (F3149 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O12596 (F3149 / op1)` |
| `O18898 (F4724 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O18896 (F4724 / op1)` |
| `O25198 (F6299 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25196 (F6299 / op1)` |
| `O31494 (F7873 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O31492 (F7873 / op1)` |
| `O37794 (F9448 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O37792 (F9448 / op1)` |
| `O44094 (F11023 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O44092 (F11023 / op1)` |
| `O50394 (F12598 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O50392 (F12598 / op1)` |
| `O56694 (F14173 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O56692 (F14173 / op1)` |
| `O62990 (F15747 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O62988 (F15747 / op1)` |
| `O69290 (F17322 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O69288 (F17322 / op1)` |
| `O75590 (F18897 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O75588 (F18897 / op1)` |
| `O81890 (F20472 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O81888 (F20472 / op1)` |
| `O88190 (F22047 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O88188 (F22047 / op1)` |
| `O94486 (F23621 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O94484 (F23621 / op1)` |
| `O100786 (F25196 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O100784 (F25196 / op1)` |
| `O107086 (F26771 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O107084 (F26771 / op1)` |
| `O113386 (F28346 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O113384 (F28346 / op1)` |
| `O119682 (F29920 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O119680 (F29920 / op1)` |
| `O125982 (F31495 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O125980 (F31495 / op1)` |
| `O132282 (F33070 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O132280 (F33070 / op1)` |
| `O138582 (F34645 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O138580 (F34645 / op1)` |
| `O144882 (F36220 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O144880 (F36220 / op1)` |
| `O151178 (F37794 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O151176 (F37794 / op1)` |
| `O157478 (F39369 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O157476 (F39369 / op1)` |
| `O163778 (F40944 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O163776 (F40944 / op1)` |
| `O170078 (F42519 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O170076 (F42519 / op1)` |
| `O176378 (F44094 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O176376 (F44094 / op1)` |
| `O182674 (F45668 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O182672 (F45668 / op1)` |
| `O188974 (F47243 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O188972 (F47243 / op1)` |
| `O195274 (F48818 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O195272 (F48818 / op1)` |
| `O201574 (F50393 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O201572 (F50393 / op1)` |
| `O207870 (F51967 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O207868 (F51967 / op1)` |
| `O214170 (F53542 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O214168 (F53542 / op1)` |
| `O220470 (F55117 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O220468 (F55117 / op1)` |
| `O226770 (F56692 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O226768 (F56692 / op1)` |
| `O233070 (F58267 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O233068 (F58267 / op1)` |
| `O239366 (F59841 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O239364 (F59841 / op1)` |
| `O245666 (F61416 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O245664 (F61416 / op1)` |
| `O251966 (F62991 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O251964 (F62991 / op1)` |
| `O258266 (F64566 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O258264 (F64566 / op1)` |
| `O264566 (F66141 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O264564 (F66141 / op1)` |
| `O270862 (F67715 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O270860 (F67715 / op1)` |
| `O277162 (F69290 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O277160 (F69290 / op1)` |
| `O283462 (F70865 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O283460 (F70865 / op1)` |
| `O289762 (F72440 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O289760 (F72440 / op1)` |
| `O296062 (F74015 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O296060 (F74015 / op1)` |
| `O302358 (F75589 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O302356 (F75589 / op1)` |
| `O308658 (F77164 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O308656 (F77164 / op1)` |
| `O314958 (F78739 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O314956 (F78739 / op1)` |
| `O321258 (F80314 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O321256 (F80314 / op1)` |
| `O327554 (F81888 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O327552 (F81888 / op1)` |
| `O333854 (F83463 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O333852 (F83463 / op1)` |
| `O340154 (F85038 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O340152 (F85038 / op1)` |
| `O346454 (F86613 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O346452 (F86613 / op1)` |
| `O352754 (F88188 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O352752 (F88188 / op1)` |
| `O359050 (F89762 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O359048 (F89762 / op1)` |
| `O365350 (F91337 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O365348 (F91337 / op1)` |
| `O371650 (F92912 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O371648 (F92912 / op1)` |
| `O377950 (F94487 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O377948 (F94487 / op1)` |
| `O384250 (F96062 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O384248 (F96062 / op1)` |
| `O390546 (F97636 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O390544 (F97636 / op1)` |
| `O396846 (F99211 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O396844 (F99211 / op1)` |
| `O403146 (F100786 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O403144 (F100786 / op1)` |
| `O409446 (F102361 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O409444 (F102361 / op1)` |
| `O415742 (F103935 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O415740 (F103935 / op1)` |
| `O422042 (F105510 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O422040 (F105510 / op1)` |
| `O428342 (F107085 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O428340 (F107085 / op1)` |
| `O434642 (F108660 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O434640 (F108660 / op1)` |
| `O440942 (F110235 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O440940 (F110235 / op1)` |
| `O447238 (F111809 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O447236 (F111809 / op1)` |
| `O453538 (F113384 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O453536 (F113384 / op1)` |
| `O459838 (F114959 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O459836 (F114959 / op1)` |
| `O466138 (F116534 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O466136 (F116534 / op1)` |
| `O472438 (F118109 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O472436 (F118109 / op1)` |
| `O478734 (F119683 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O478732 (F119683 / op1)` |
| `O485034 (F121258 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O485032 (F121258 / op1)` |
| `O491334 (F122833 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O491332 (F122833 / op1)` |
| `O497634 (F124408 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O497632 (F124408 / op1)` |
| `O503930 (F125982 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O503928 (F125982 / op1)` |
| `O510230 (F127557 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O510228 (F127557 / op1)` |
| `O516530 (F129132 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O516528 (F129132 / op1)` |
| `O522830 (F130707 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O522828 (F130707 / op1)` |
| `O529130 (F132282 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O529128 (F132282 / op1)` |
| `O535426 (F133856 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O535424 (F133856 / op1)` |
| `O541726 (F135431 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O541724 (F135431 / op1)` |
| `O548026 (F137006 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O548024 (F137006 / op1)` |
| `O554326 (F138581 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O554324 (F138581 / op1)` |
| `O560626 (F140156 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O560624 (F140156 / op1)` |
| `O566922 (F141730 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O566920 (F141730 / op1)` |
| `O573222 (F143305 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O573220 (F143305 / op1)` |
| `O579522 (F144880 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O579520 (F144880 / op1)` |
| `O585822 (F146455 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O585820 (F146455 / op1)` |
| `O592122 (F148030 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O592120 (F148030 / op1)` |
| `O598418 (F149604 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O598416 (F149604 / op1)` |
| `O604718 (F151179 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O604716 (F151179 / op1)` |
| `O611018 (F152754 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O611016 (F152754 / op1)` |
| `O617318 (F154329 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O617316 (F154329 / op1)` |
| `O623614 (F155903 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O623612 (F155903 / op1)` |
| `O629914 (F157478 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O629912 (F157478 / op1)` |
| `O636214 (F159053 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O636212 (F159053 / op1)` |
| `O642514 (F160628 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O642512 (F160628 / op1)` |
| `O648814 (F162203 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O648812 (F162203 / op1)` |
| `O655110 (F163777 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O655108 (F163777 / op1)` |
| `O661410 (F165352 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O661408 (F165352 / op1)` |
| `O667710 (F166927 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O667708 (F166927 / op1)` |
| `O674010 (F168502 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O674008 (F168502 / op1)` |
| `O680310 (F170077 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O680308 (F170077 / op1)` |
| `O686606 (F171651 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O686604 (F171651 / op1)` |
| `O692906 (F173226 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O692904 (F173226 / op1)` |
| `O699206 (F174801 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O699204 (F174801 / op1)` |
| `O705506 (F176376 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O705504 (F176376 / op1)` |
| `O711802 (F177950 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O711800 (F177950 / op1)` |
| `O718102 (F179525 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O718100 (F179525 / op1)` |
| `O724402 (F181100 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O724400 (F181100 / op1)` |
| `O730702 (F182675 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O730700 (F182675 / op1)` |
| `O737002 (F184250 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O737000 (F184250 / op1)` |
| `O743298 (F185824 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O743296 (F185824 / op1)` |
| `O749598 (F187399 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O749596 (F187399 / op1)` |
| `O755898 (F188974 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O755896 (F188974 / op1)` |
| `O762198 (F190549 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O762196 (F190549 / op1)` |
| `O768498 (F192124 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O768496 (F192124 / op1)` |
| `O774798 (F193699 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O774796 (F193699 / op1)` |
| `O781098 (F195274 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O781096 (F195274 / op1)` |
| `O787398 (F196849 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O787396 (F196849 / op1)` |
| `O793698 (F198424 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O793696 (F198424 / op1)` |
| `O799998 (F199999 / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O799996 (F199999 / op1)` |

_Showing 128 evenly sampled rows out of 199999; model counts and test assertions cover the complete result._

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | O773111 | - | - | No typed atoms | - | - | - | - |
| C1574 | 0 | yes | F1574 | O773111 | - | - | No typed atoms | - | - | - | - |
| C3149 | 0 | yes | F3149 | O773111 | - | - | No typed atoms | - | - | - | - |
| C4724 | 0 | yes | F4724 | O773111 | - | - | No typed atoms | - | - | - | - |
| C6299 | 0 | yes | F6299 | O773111 | - | - | No typed atoms | - | - | - | - |
| C7873 | 0 | yes | F7873 | O773111 | - | - | No typed atoms | - | - | - | - |
| C9448 | 0 | yes | F9448 | O773111 | - | - | No typed atoms | - | - | - | - |
| C11023 | 0 | yes | F11023 | O773111 | - | - | No typed atoms | - | - | - | - |
| C12598 | 0 | yes | F12598 | O773111 | - | - | No typed atoms | - | - | - | - |
| C14173 | 0 | yes | F14173 | O773111 | - | - | No typed atoms | - | - | - | - |
| C15747 | 0 | yes | F15747 | O773111 | - | - | No typed atoms | - | - | - | - |
| C17322 | 0 | yes | F17322 | O773111 | - | - | No typed atoms | - | - | - | - |
| C18897 | 0 | yes | F18897 | O773111 | - | - | No typed atoms | - | - | - | - |
| C20472 | 0 | yes | F20472 | O773111 | - | - | No typed atoms | - | - | - | - |
| C22047 | 0 | yes | F22047 | O773111 | - | - | No typed atoms | - | - | - | - |
| C23621 | 0 | yes | F23621 | O773111 | - | - | No typed atoms | - | - | - | - |
| C25196 | 0 | yes | F25196 | O773111 | - | - | No typed atoms | - | - | - | - |
| C26771 | 0 | yes | F26771 | O773111 | - | - | No typed atoms | - | - | - | - |
| C28346 | 0 | yes | F28346 | O773111 | - | - | No typed atoms | - | - | - | - |
| C29920 | 0 | yes | F29920 | O773111 | - | - | No typed atoms | - | - | - | - |
| C31495 | 0 | yes | F31495 | O773111 | - | - | No typed atoms | - | - | - | - |
| C33070 | 0 | yes | F33070 | O773111 | - | - | No typed atoms | - | - | - | - |
| C34645 | 0 | yes | F34645 | O773111 | - | - | No typed atoms | - | - | - | - |
| C36220 | 0 | yes | F36220 | O773111 | - | - | No typed atoms | - | - | - | - |
| C37794 | 0 | yes | F37794 | O773111 | - | - | No typed atoms | - | - | - | - |
| C39369 | 0 | yes | F39369 | O773111 | - | - | No typed atoms | - | - | - | - |
| C40944 | 0 | yes | F40944 | O773111 | - | - | No typed atoms | - | - | - | - |
| C42519 | 0 | yes | F42519 | O773111 | - | - | No typed atoms | - | - | - | - |
| C44094 | 0 | yes | F44094 | O773111 | - | - | No typed atoms | - | - | - | - |
| C45668 | 0 | yes | F45668 | O773111 | - | - | No typed atoms | - | - | - | - |
| C47243 | 0 | yes | F47243 | O773111 | - | - | No typed atoms | - | - | - | - |
| C48818 | 0 | yes | F48818 | O773111 | - | - | No typed atoms | - | - | - | - |
| C50393 | 0 | yes | F50393 | O773111 | - | - | No typed atoms | - | - | - | - |
| C51967 | 0 | yes | F51967 | O773111 | - | - | No typed atoms | - | - | - | - |
| C53542 | 0 | yes | F53542 | O773111 | - | - | No typed atoms | - | - | - | - |
| C55117 | 0 | yes | F55117 | O773111 | - | - | No typed atoms | - | - | - | - |
| C56692 | 0 | yes | F56692 | O773111 | - | - | No typed atoms | - | - | - | - |
| C58267 | 0 | yes | F58267 | O773111 | - | - | No typed atoms | - | - | - | - |
| C59841 | 0 | yes | F59841 | O773111 | - | - | No typed atoms | - | - | - | - |
| C61416 | 0 | yes | F61416 | O773111 | - | - | No typed atoms | - | - | - | - |
| C62991 | 0 | yes | F62991 | O773111 | - | - | No typed atoms | - | - | - | - |
| C64566 | 0 | yes | F64566 | O773111 | - | - | No typed atoms | - | - | - | - |
| C66141 | 0 | yes | F66141 | O773111 | - | - | No typed atoms | - | - | - | - |
| C67715 | 0 | yes | F67715 | O773111 | - | - | No typed atoms | - | - | - | - |
| C69290 | 0 | yes | F69290 | O773111 | - | - | No typed atoms | - | - | - | - |
| C70865 | 0 | yes | F70865 | O773111 | - | - | No typed atoms | - | - | - | - |
| C72440 | 0 | yes | F72440 | O773111 | - | - | No typed atoms | - | - | - | - |
| C74015 | 0 | yes | F74015 | O773111 | - | - | No typed atoms | - | - | - | - |
| C75589 | 0 | yes | F75589 | O773111 | - | - | No typed atoms | - | - | - | - |
| C77164 | 0 | yes | F77164 | O773111 | - | - | No typed atoms | - | - | - | - |
| C78739 | 0 | yes | F78739 | O773111 | - | - | No typed atoms | - | - | - | - |
| C80314 | 0 | yes | F80314 | O773111 | - | - | No typed atoms | - | - | - | - |
| C81888 | 0 | yes | F81888 | O773111 | - | - | No typed atoms | - | - | - | - |
| C83463 | 0 | yes | F83463 | O773111 | - | - | No typed atoms | - | - | - | - |
| C85038 | 0 | yes | F85038 | O773111 | - | - | No typed atoms | - | - | - | - |
| C86613 | 0 | yes | F86613 | O773111 | - | - | No typed atoms | - | - | - | - |
| C88188 | 0 | yes | F88188 | O773111 | - | - | No typed atoms | - | - | - | - |
| C89762 | 0 | yes | F89762 | O773111 | - | - | No typed atoms | - | - | - | - |
| C91337 | 0 | yes | F91337 | O773111 | - | - | No typed atoms | - | - | - | - |
| C92912 | 0 | yes | F92912 | O773111 | - | - | No typed atoms | - | - | - | - |
| C94487 | 0 | yes | F94487 | O773111 | - | - | No typed atoms | - | - | - | - |
| C96062 | 0 | yes | F96062 | O773111 | - | - | No typed atoms | - | - | - | - |
| C97636 | 0 | yes | F97636 | O773111 | - | - | No typed atoms | - | - | - | - |
| C99211 | 0 | yes | F99211 | O773111 | - | - | No typed atoms | - | - | - | - |
| C100786 | 0 | yes | F100786 | O773111 | - | - | No typed atoms | - | - | - | - |
| C102361 | 0 | yes | F102361 | O773111 | - | - | No typed atoms | - | - | - | - |
| C103935 | 0 | yes | F103935 | O773111 | - | - | No typed atoms | - | - | - | - |
| C105510 | 0 | yes | F105510 | O773111 | - | - | No typed atoms | - | - | - | - |
| C107085 | 0 | yes | F107085 | O773111 | - | - | No typed atoms | - | - | - | - |
| C108660 | 0 | yes | F108660 | O773111 | - | - | No typed atoms | - | - | - | - |
| C110235 | 0 | yes | F110235 | O773111 | - | - | No typed atoms | - | - | - | - |
| C111809 | 0 | yes | F111809 | O773111 | - | - | No typed atoms | - | - | - | - |
| C113384 | 0 | yes | F113384 | O773111 | - | - | No typed atoms | - | - | - | - |
| C114959 | 0 | yes | F114959 | O773111 | - | - | No typed atoms | - | - | - | - |
| C116534 | 0 | yes | F116534 | O773111 | - | - | No typed atoms | - | - | - | - |
| C118109 | 0 | yes | F118109 | O773111 | - | - | No typed atoms | - | - | - | - |
| C119683 | 0 | yes | F119683 | O773111 | - | - | No typed atoms | - | - | - | - |
| C121258 | 0 | yes | F121258 | O773111 | - | - | No typed atoms | - | - | - | - |
| C122833 | 0 | yes | F122833 | O773111 | - | - | No typed atoms | - | - | - | - |
| C124408 | 0 | yes | F124408 | O773111 | - | - | No typed atoms | - | - | - | - |
| C125982 | 0 | yes | F125982 | O773111 | - | - | No typed atoms | - | - | - | - |
| C127557 | 0 | yes | F127557 | O773111 | - | - | No typed atoms | - | - | - | - |
| C129132 | 0 | yes | F129132 | O773111 | - | - | No typed atoms | - | - | - | - |
| C130707 | 0 | yes | F130707 | O773111 | - | - | No typed atoms | - | - | - | - |
| C132282 | 0 | yes | F132282 | O773111 | - | - | No typed atoms | - | - | - | - |
| C133856 | 0 | yes | F133856 | O773111 | - | - | No typed atoms | - | - | - | - |
| C135431 | 0 | yes | F135431 | O773111 | - | - | No typed atoms | - | - | - | - |
| C137006 | 0 | yes | F137006 | O773111 | - | - | No typed atoms | - | - | - | - |
| C138581 | 0 | yes | F138581 | O773111 | - | - | No typed atoms | - | - | - | - |
| C140156 | 0 | yes | F140156 | O773111 | - | - | No typed atoms | - | - | - | - |
| C141730 | 0 | yes | F141730 | O773111 | - | - | No typed atoms | - | - | - | - |
| C143305 | 0 | yes | F143305 | O773111 | - | - | No typed atoms | - | - | - | - |
| C144880 | 0 | yes | F144880 | O773111 | - | - | No typed atoms | - | - | - | - |
| C146455 | 0 | yes | F146455 | O773111 | - | - | No typed atoms | - | - | - | - |
| C148030 | 0 | yes | F148030 | O773111 | - | - | No typed atoms | - | - | - | - |
| C149604 | 0 | yes | F149604 | O773111 | - | - | No typed atoms | - | - | - | - |
| C151179 | 0 | yes | F151179 | O773111 | - | - | No typed atoms | - | - | - | - |
| C152754 | 0 | yes | F152754 | O773111 | - | - | No typed atoms | - | - | - | - |
| C154329 | 0 | yes | F154329 | O773111 | - | - | No typed atoms | - | - | - | - |
| C155903 | 0 | yes | F155903 | O773111 | - | - | No typed atoms | - | - | - | - |
| C157478 | 0 | yes | F157478 | O773111 | - | - | No typed atoms | - | - | - | - |
| C159053 | 0 | yes | F159053 | O773111 | - | - | No typed atoms | - | - | - | - |
| C160628 | 0 | yes | F160628 | O773111 | - | - | No typed atoms | - | - | - | - |
| C162203 | 0 | yes | F162203 | O773111 | - | - | No typed atoms | - | - | - | - |
| C163777 | 0 | yes | F163777 | O773111 | - | - | No typed atoms | - | - | - | - |
| C165352 | 0 | yes | F165352 | O773111 | - | - | No typed atoms | - | - | - | - |
| C166927 | 0 | yes | F166927 | O773111 | - | - | No typed atoms | - | - | - | - |
| C168502 | 0 | yes | F168502 | O773111 | - | - | No typed atoms | - | - | - | - |
| C170077 | 0 | yes | F170077 | O773111 | - | - | No typed atoms | - | - | - | - |
| C171651 | 0 | yes | F171651 | O773111 | - | - | No typed atoms | - | - | - | - |
| C173226 | 0 | yes | F173226 | O773111 | - | - | No typed atoms | - | - | - | - |
| C174801 | 0 | yes | F174801 | O773111 | - | - | No typed atoms | - | - | - | - |
| C176376 | 0 | yes | F176376 | O773111 | - | - | No typed atoms | - | - | - | - |
| C177950 | 0 | yes | F177950 | O773111 | - | - | No typed atoms | - | - | - | - |
| C179525 | 0 | yes | F179525 | O773111 | - | - | No typed atoms | - | - | - | - |
| C181100 | 0 | yes | F181100 | O773111 | - | - | No typed atoms | - | - | - | - |
| C182675 | 0 | yes | F182675 | O773111 | - | - | No typed atoms | - | - | - | - |
| C184250 | 0 | yes | F184250 | O773111 | - | - | No typed atoms | - | - | - | - |
| C185824 | 0 | yes | F185824 | O773111 | - | - | No typed atoms | - | - | - | - |
| C187399 | 0 | yes | F187399 | O773111 | - | - | No typed atoms | - | - | - | - |
| C188974 | 0 | yes | F188974 | O773111 | - | - | No typed atoms | - | - | - | - |
| C190549 | 0 | yes | F190549 | O773111 | - | - | No typed atoms | - | - | - | - |
| C192124 | 0 | yes | F192124 | O773111 | - | - | No typed atoms | - | - | - | - |
| C193698 | 0 | yes | F193699 | O773111 | - | - | No typed atoms | - | - | - | - |
| C195273 | 0 | yes | F195274 | O773111 | - | - | No typed atoms | - | - | - | - |
| C196848 | 0 | yes | F196849 | O773111 | - | - | No typed atoms | - | - | - | - |
| C198423 | 0 | yes | F198424 | O773111 | - | - | No typed atoms | - | - | - | - |
| C199998 | 0 | yes | F199999 | O773111 | - | - | No typed atoms | - | - | - | - |

_Showing 128 evenly sampled rows out of 199999; model counts and test assertions cover the complete result._

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O800000 | F0 | `register:0x8:8` |
| O801574 | F1574 | `register:0x8:8` |
| O803149 | F3149 | `register:0x8:8` |
| O804724 | F4724 | `register:0x8:8` |
| O806299 | F6299 | `register:0x8:8` |
| O807873 | F7873 | `register:0x8:8` |
| O809448 | F9448 | `register:0x8:8` |
| O811023 | F11023 | `register:0x8:8` |
| O812598 | F12598 | `register:0x8:8` |
| O814173 | F14173 | `register:0x8:8` |
| O815747 | F15747 | `register:0x8:8` |
| O817322 | F17322 | `register:0x8:8` |
| O818897 | F18897 | `register:0x8:8` |
| O820472 | F20472 | `register:0x8:8` |
| O822047 | F22047 | `register:0x8:8` |
| O823621 | F23621 | `register:0x8:8` |
| O825196 | F25196 | `register:0x8:8` |
| O826771 | F26771 | `register:0x8:8` |
| O828346 | F28346 | `register:0x8:8` |
| O829920 | F29920 | `register:0x8:8` |
| O831495 | F31495 | `register:0x8:8` |
| O833070 | F33070 | `register:0x8:8` |
| O834645 | F34645 | `register:0x8:8` |
| O836220 | F36220 | `register:0x8:8` |
| O837794 | F37794 | `register:0x8:8` |
| O839369 | F39369 | `register:0x8:8` |
| O840944 | F40944 | `register:0x8:8` |
| O842519 | F42519 | `register:0x8:8` |
| O844094 | F44094 | `register:0x8:8` |
| O845668 | F45668 | `register:0x8:8` |
| O847243 | F47243 | `register:0x8:8` |
| O848818 | F48818 | `register:0x8:8` |
| O850393 | F50393 | `register:0x8:8` |
| O851967 | F51967 | `register:0x8:8` |
| O853542 | F53542 | `register:0x8:8` |
| O855117 | F55117 | `register:0x8:8` |
| O856692 | F56692 | `register:0x8:8` |
| O858267 | F58267 | `register:0x8:8` |
| O859841 | F59841 | `register:0x8:8` |
| O861416 | F61416 | `register:0x8:8` |
| O862991 | F62991 | `register:0x8:8` |
| O864566 | F64566 | `register:0x8:8` |
| O866141 | F66141 | `register:0x8:8` |
| O867715 | F67715 | `register:0x8:8` |
| O869290 | F69290 | `register:0x8:8` |
| O870865 | F70865 | `register:0x8:8` |
| O872440 | F72440 | `register:0x8:8` |
| O874015 | F74015 | `register:0x8:8` |
| O875589 | F75589 | `register:0x8:8` |
| O877164 | F77164 | `register:0x8:8` |
| O878739 | F78739 | `register:0x8:8` |
| O880314 | F80314 | `register:0x8:8` |
| O881888 | F81888 | `register:0x8:8` |
| O883463 | F83463 | `register:0x8:8` |
| O885038 | F85038 | `register:0x8:8` |
| O886613 | F86613 | `register:0x8:8` |
| O888188 | F88188 | `register:0x8:8` |
| O889762 | F89762 | `register:0x8:8` |
| O891337 | F91337 | `register:0x8:8` |
| O892912 | F92912 | `register:0x8:8` |
| O894487 | F94487 | `register:0x8:8` |
| O896062 | F96062 | `register:0x8:8` |
| O897636 | F97636 | `register:0x8:8` |
| O899211 | F99211 | `register:0x8:8` |
| O900786 | F100786 | `register:0x8:8` |
| O902361 | F102361 | `register:0x8:8` |
| O903935 | F103935 | `register:0x8:8` |
| O905510 | F105510 | `register:0x8:8` |
| O907085 | F107085 | `register:0x8:8` |
| O908660 | F108660 | `register:0x8:8` |
| O910235 | F110235 | `register:0x8:8` |
| O911809 | F111809 | `register:0x8:8` |
| O913384 | F113384 | `register:0x8:8` |
| O914959 | F114959 | `register:0x8:8` |
| O916534 | F116534 | `register:0x8:8` |
| O918109 | F118109 | `register:0x8:8` |
| O919683 | F119683 | `register:0x8:8` |
| O921258 | F121258 | `register:0x8:8` |
| O922833 | F122833 | `register:0x8:8` |
| O924408 | F124408 | `register:0x8:8` |
| O925982 | F125982 | `register:0x8:8` |
| O927557 | F127557 | `register:0x8:8` |
| O929132 | F129132 | `register:0x8:8` |
| O930707 | F130707 | `register:0x8:8` |
| O932282 | F132282 | `register:0x8:8` |
| O933856 | F133856 | `register:0x8:8` |
| O935431 | F135431 | `register:0x8:8` |
| O937006 | F137006 | `register:0x8:8` |
| O938581 | F138581 | `register:0x8:8` |
| O940156 | F140156 | `register:0x8:8` |
| O941730 | F141730 | `register:0x8:8` |
| O943305 | F143305 | `register:0x8:8` |
| O944880 | F144880 | `register:0x8:8` |
| O946455 | F146455 | `register:0x8:8` |
| O948030 | F148030 | `register:0x8:8` |
| O949604 | F149604 | `register:0x8:8` |
| O951179 | F151179 | `register:0x8:8` |
| O952754 | F152754 | `register:0x8:8` |
| O954329 | F154329 | `register:0x8:8` |
| O955903 | F155903 | `register:0x8:8` |
| O957478 | F157478 | `register:0x8:8` |
| O959053 | F159053 | `register:0x8:8` |
| O960628 | F160628 | `register:0x8:8` |
| O962203 | F162203 | `register:0x8:8` |
| O963777 | F163777 | `register:0x8:8` |
| O965352 | F165352 | `register:0x8:8` |
| O966927 | F166927 | `register:0x8:8` |
| O968502 | F168502 | `register:0x8:8` |
| O970077 | F170077 | `register:0x8:8` |
| O971651 | F171651 | `register:0x8:8` |
| O973226 | F173226 | `register:0x8:8` |
| O974801 | F174801 | `register:0x8:8` |
| O976376 | F176376 | `register:0x8:8` |
| O977950 | F177950 | `register:0x8:8` |
| O979525 | F179525 | `register:0x8:8` |
| O981100 | F181100 | `register:0x8:8` |
| O982675 | F182675 | `register:0x8:8` |
| O984250 | F184250 | `register:0x8:8` |
| O985824 | F185824 | `register:0x8:8` |
| O987399 | F187399 | `register:0x8:8` |
| O988974 | F188974 | `register:0x8:8` |
| O990549 | F190549 | `register:0x8:8` |
| O992124 | F192124 | `register:0x8:8` |
| O993698 | F193699 | `register:0x8:8` |
| O995273 | F195274 | `register:0x8:8` |
| O996848 | F196849 | `register:0x8:8` |
| O998423 | F198424 | `register:0x8:8` |
| O999998 | F199999 | `register:0x8:8` |

_Showing 128 evenly sampled rows out of 199999; model counts and test assertions cover the complete result._
The diagram and following table show 128 evenly sampled relations out of 399999; all relations remain included in the manifest counts and assertions.

```mermaid
flowchart LR
  O773110["F193277 / V1"]
  O773111["F193277 / V2"]
  O801574["F1574 / implicit input register:0x8:8"]
  O803149["F3149 / implicit input register:0x8:8"]
  O804723["F4723 / implicit input register:0x8:8"]
  O806298["F6298 / implicit input register:0x8:8"]
  O807873["F7873 / implicit input register:0x8:8"]
  O809448["F9448 / implicit input register:0x8:8"]
  O811023["F11023 / implicit input register:0x8:8"]
  O812597["F12597 / implicit input register:0x8:8"]
  O814172["F14172 / implicit input register:0x8:8"]
  O815747["F15747 / implicit input register:0x8:8"]
  O817322["F17322 / implicit input register:0x8:8"]
  O818897["F18897 / implicit input register:0x8:8"]
  O820471["F20471 / implicit input register:0x8:8"]
  O822046["F22046 / implicit input register:0x8:8"]
  O823621["F23621 / implicit input register:0x8:8"]
  O825196["F25196 / implicit input register:0x8:8"]
  O826771["F26771 / implicit input register:0x8:8"]
  O828345["F28345 / implicit input register:0x8:8"]
  O829920["F29920 / implicit input register:0x8:8"]
  O831495["F31495 / implicit input register:0x8:8"]
  O833070["F33070 / implicit input register:0x8:8"]
  O834644["F34644 / implicit input register:0x8:8"]
  O836219["F36219 / implicit input register:0x8:8"]
  O837794["F37794 / implicit input register:0x8:8"]
  O839369["F39369 / implicit input register:0x8:8"]
  O840944["F40944 / implicit input register:0x8:8"]
  O842518["F42518 / implicit input register:0x8:8"]
  O844093["F44093 / implicit input register:0x8:8"]
  O845668["F45668 / implicit input register:0x8:8"]
  O847243["F47243 / implicit input register:0x8:8"]
  O848818["F48818 / implicit input register:0x8:8"]
  O850392["F50392 / implicit input register:0x8:8"]
  O851967["F51967 / implicit input register:0x8:8"]
  O853542["F53542 / implicit input register:0x8:8"]
  O855117["F55117 / implicit input register:0x8:8"]
  O856692["F56692 / implicit input register:0x8:8"]
  O858266["F58266 / implicit input register:0x8:8"]
  O859841["F59841 / implicit input register:0x8:8"]
  O861416["F61416 / implicit input register:0x8:8"]
  O862991["F62991 / implicit input register:0x8:8"]
  O864566["F64566 / implicit input register:0x8:8"]
  O866140["F66140 / implicit input register:0x8:8"]
  O867715["F67715 / implicit input register:0x8:8"]
  O869290["F69290 / implicit input register:0x8:8"]
  O870865["F70865 / implicit input register:0x8:8"]
  O872440["F72440 / implicit input register:0x8:8"]
  O874014["F74014 / implicit input register:0x8:8"]
  O875589["F75589 / implicit input register:0x8:8"]
  O877164["F77164 / implicit input register:0x8:8"]
  O878739["F78739 / implicit input register:0x8:8"]
  O880314["F80314 / implicit input register:0x8:8"]
  O881888["F81888 / implicit input register:0x8:8"]
  O883463["F83463 / implicit input register:0x8:8"]
  O885038["F85038 / implicit input register:0x8:8"]
  O886613["F86613 / implicit input register:0x8:8"]
  O888188["F88188 / implicit input register:0x8:8"]
  O889762["F89762 / implicit input register:0x8:8"]
  O891337["F91337 / implicit input register:0x8:8"]
  O892912["F92912 / implicit input register:0x8:8"]
  O894487["F94487 / implicit input register:0x8:8"]
  O896062["F96062 / implicit input register:0x8:8"]
  O897636["F97636 / implicit input register:0x8:8"]
  O899211["F99211 / implicit input register:0x8:8"]
  O900786["F100786 / implicit input register:0x8:8"]
  O902361["F102361 / implicit input register:0x8:8"]
  O903935["F103935 / implicit input register:0x8:8"]
  O905510["F105510 / implicit input register:0x8:8"]
  O907085["F107085 / implicit input register:0x8:8"]
  O908660["F108660 / implicit input register:0x8:8"]
  O910235["F110235 / implicit input register:0x8:8"]
  O911809["F111809 / implicit input register:0x8:8"]
  O913384["F113384 / implicit input register:0x8:8"]
  O914959["F114959 / implicit input register:0x8:8"]
  O916534["F116534 / implicit input register:0x8:8"]
  O918109["F118109 / implicit input register:0x8:8"]
  O919683["F119683 / implicit input register:0x8:8"]
  O921258["F121258 / implicit input register:0x8:8"]
  O922833["F122833 / implicit input register:0x8:8"]
  O924408["F124408 / implicit input register:0x8:8"]
  O925983["F125983 / implicit input register:0x8:8"]
  O927557["F127557 / implicit input register:0x8:8"]
  O929132["F129132 / implicit input register:0x8:8"]
  O930707["F130707 / implicit input register:0x8:8"]
  O932282["F132282 / implicit input register:0x8:8"]
  O933857["F133857 / implicit input register:0x8:8"]
  O935431["F135431 / implicit input register:0x8:8"]
  O937006["F137006 / implicit input register:0x8:8"]
  O938581["F138581 / implicit input register:0x8:8"]
  O940156["F140156 / implicit input register:0x8:8"]
  O941731["F141731 / implicit input register:0x8:8"]
  O943305["F143305 / implicit input register:0x8:8"]
  O944880["F144880 / implicit input register:0x8:8"]
  O946455["F146455 / implicit input register:0x8:8"]
  O948030["F148030 / implicit input register:0x8:8"]
  O949605["F149605 / implicit input register:0x8:8"]
  O951179["F151179 / implicit input register:0x8:8"]
  O952754["F152754 / implicit input register:0x8:8"]
  O954329["F154329 / implicit input register:0x8:8"]
  O955904["F155904 / implicit input register:0x8:8"]
  O957479["F157479 / implicit input register:0x8:8"]
  O959053["F159053 / implicit input register:0x8:8"]
  O960628["F160628 / implicit input register:0x8:8"]
  O962203["F162203 / implicit input register:0x8:8"]
  O963778["F163778 / implicit input register:0x8:8"]
  O965353["F165353 / implicit input register:0x8:8"]
  O966927["F166927 / implicit input register:0x8:8"]
  O968502["F168502 / implicit input register:0x8:8"]
  O970077["F170077 / implicit input register:0x8:8"]
  O971652["F171652 / implicit input register:0x8:8"]
  O973226["F173226 / implicit input register:0x8:8"]
  O974801["F174801 / implicit input register:0x8:8"]
  O976376["F176376 / implicit input register:0x8:8"]
  O977951["F177951 / implicit input register:0x8:8"]
  O979526["F179526 / implicit input register:0x8:8"]
  O981100["F181100 / implicit input register:0x8:8"]
  O982675["F182675 / implicit input register:0x8:8"]
  O984250["F184250 / implicit input register:0x8:8"]
  O985825["F185825 / implicit input register:0x8:8"]
  O987400["F187400 / implicit input register:0x8:8"]
  O988974["F188974 / implicit input register:0x8:8"]
  O990549["F190549 / implicit input register:0x8:8"]
  O992124["F192124 / implicit input register:0x8:8"]
  O993699["F193700 / implicit input register:0x8:8"]
  O995274["F195275 / implicit input register:0x8:8"]
  O996848["F196849 / implicit input register:0x8:8"]
  O998423["F198424 / implicit input register:0x8:8"]
  O999998["F199999 / implicit input register:0x8:8"]
  O773111 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O773108| O773110
  O801574 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1574 / boundary O6296| O773111
  O803149 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3149 / boundary O12596| O773111
  O804723 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4723 / boundary O18892| O773111
  O806298 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6298 / boundary O25192| O773111
  O807873 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7873 / boundary O31492| O773111
  O809448 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9448 / boundary O37792| O773111
  O811023 -.->|call argument / call argument transfer / 0..64 to 0..64 / c11023 / boundary O44092| O773111
  O812597 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c12597 / boundary O50388| O773111
  O814172 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c14172 / boundary O56688| O773111
  O815747 -.->|call argument / call argument transfer / 0..64 to 0..64 / c15747 / boundary O62988| O773111
  O817322 -.->|call argument / call argument transfer / 0..64 to 0..64 / c17322 / boundary O69288| O773111
  O818897 -.->|call argument / call argument transfer / 0..64 to 0..64 / c18897 / boundary O75588| O773111
  O820471 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c20471 / boundary O81884| O773111
  O822046 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c22046 / boundary O88184| O773111
  O823621 -.->|call argument / call argument transfer / 0..64 to 0..64 / c23621 / boundary O94484| O773111
  O825196 -.->|call argument / call argument transfer / 0..64 to 0..64 / c25196 / boundary O100784| O773111
  O826771 -.->|call argument / call argument transfer / 0..64 to 0..64 / c26771 / boundary O107084| O773111
  O828345 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c28345 / boundary O113380| O773111
  O829920 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c29920 / boundary O119680| O773111
  O831495 -.->|call argument / call argument transfer / 0..64 to 0..64 / c31495 / boundary O125980| O773111
  O833070 -.->|call argument / call argument transfer / 0..64 to 0..64 / c33070 / boundary O132280| O773111
  O834644 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c34644 / boundary O138576| O773111
  O836219 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c36219 / boundary O144876| O773111
  O837794 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c37794 / boundary O151176| O773111
  O839369 -.->|call argument / call argument transfer / 0..64 to 0..64 / c39369 / boundary O157476| O773111
  O840944 -.->|call argument / call argument transfer / 0..64 to 0..64 / c40944 / boundary O163776| O773111
  O842518 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c42518 / boundary O170072| O773111
  O844093 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c44093 / boundary O176372| O773111
  O845668 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c45668 / boundary O182672| O773111
  O847243 -.->|call argument / call argument transfer / 0..64 to 0..64 / c47243 / boundary O188972| O773111
  O848818 -.->|call argument / call argument transfer / 0..64 to 0..64 / c48818 / boundary O195272| O773111
  O850392 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c50392 / boundary O201568| O773111
  O851967 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c51967 / boundary O207868| O773111
  O853542 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c53542 / boundary O214168| O773111
  O855117 -.->|call argument / call argument transfer / 0..64 to 0..64 / c55117 / boundary O220468| O773111
  O856692 -.->|call argument / call argument transfer / 0..64 to 0..64 / c56692 / boundary O226768| O773111
  O858266 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c58266 / boundary O233064| O773111
  O859841 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c59841 / boundary O239364| O773111
  O861416 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c61416 / boundary O245664| O773111
  O862991 -.->|call argument / call argument transfer / 0..64 to 0..64 / c62991 / boundary O251964| O773111
  O864566 -.->|call argument / call argument transfer / 0..64 to 0..64 / c64566 / boundary O258264| O773111
  O866140 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c66140 / boundary O264560| O773111
  O867715 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c67715 / boundary O270860| O773111
  O869290 -.->|call argument / call argument transfer / 0..64 to 0..64 / c69290 / boundary O277160| O773111
  O870865 -.->|call argument / call argument transfer / 0..64 to 0..64 / c70865 / boundary O283460| O773111
  O872440 -.->|call argument / call argument transfer / 0..64 to 0..64 / c72440 / boundary O289760| O773111
  O874014 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c74014 / boundary O296056| O773111
  O875589 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c75589 / boundary O302356| O773111
  O877164 -.->|call argument / call argument transfer / 0..64 to 0..64 / c77164 / boundary O308656| O773111
  O878739 -.->|call argument / call argument transfer / 0..64 to 0..64 / c78739 / boundary O314956| O773111
  O880314 -.->|call argument / call argument transfer / 0..64 to 0..64 / c80314 / boundary O321256| O773111
  O881888 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c81888 / boundary O327552| O773111
  O883463 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c83463 / boundary O333852| O773111
  O885038 -.->|call argument / call argument transfer / 0..64 to 0..64 / c85038 / boundary O340152| O773111
  O886613 -.->|call argument / call argument transfer / 0..64 to 0..64 / c86613 / boundary O346452| O773111
  O888188 -.->|call argument / call argument transfer / 0..64 to 0..64 / c88188 / boundary O352752| O773111
  O889762 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c89762 / boundary O359048| O773111
  O891337 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c91337 / boundary O365348| O773111
  O892912 -.->|call argument / call argument transfer / 0..64 to 0..64 / c92912 / boundary O371648| O773111
  O894487 -.->|call argument / call argument transfer / 0..64 to 0..64 / c94487 / boundary O377948| O773111
  O896062 -.->|call argument / call argument transfer / 0..64 to 0..64 / c96062 / boundary O384248| O773111
  O897636 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c97636 / boundary O390544| O773111
  O899211 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c99211 / boundary O396844| O773111
  O900786 -.->|call argument / call argument transfer / 0..64 to 0..64 / c100786 / boundary O403144| O773111
  O902361 -.->|call argument / call argument transfer / 0..64 to 0..64 / c102361 / boundary O409444| O773111
  O903935 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c103935 / boundary O415740| O773111
  O905510 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c105510 / boundary O422040| O773111
  O907085 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c107085 / boundary O428340| O773111
  O908660 -.->|call argument / call argument transfer / 0..64 to 0..64 / c108660 / boundary O434640| O773111
  O910235 -.->|call argument / call argument transfer / 0..64 to 0..64 / c110235 / boundary O440940| O773111
  O911809 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c111809 / boundary O447236| O773111
  O913384 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c113384 / boundary O453536| O773111
  O914959 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c114959 / boundary O459836| O773111
  O916534 -.->|call argument / call argument transfer / 0..64 to 0..64 / c116534 / boundary O466136| O773111
  O918109 -.->|call argument / call argument transfer / 0..64 to 0..64 / c118109 / boundary O472436| O773111
  O919683 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c119683 / boundary O478732| O773111
  O921258 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c121258 / boundary O485032| O773111
  O922833 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c122833 / boundary O491332| O773111
  O924408 -.->|call argument / call argument transfer / 0..64 to 0..64 / c124408 / boundary O497632| O773111
  O925983 -.->|call argument / call argument transfer / 0..64 to 0..64 / c125983 / boundary O503932| O773111
  O927557 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c127557 / boundary O510228| O773111
  O929132 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c129132 / boundary O516528| O773111
  O930707 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c130707 / boundary O522828| O773111
  O932282 -.->|call argument / call argument transfer / 0..64 to 0..64 / c132282 / boundary O529128| O773111
  O933857 -.->|call argument / call argument transfer / 0..64 to 0..64 / c133857 / boundary O535428| O773111
  O935431 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c135431 / boundary O541724| O773111
  O937006 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c137006 / boundary O548024| O773111
  O938581 -.->|call argument / call argument transfer / 0..64 to 0..64 / c138581 / boundary O554324| O773111
  O940156 -.->|call argument / call argument transfer / 0..64 to 0..64 / c140156 / boundary O560624| O773111
  O941731 -.->|call argument / call argument transfer / 0..64 to 0..64 / c141731 / boundary O566924| O773111
  O943305 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c143305 / boundary O573220| O773111
  O944880 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c144880 / boundary O579520| O773111
  O946455 -.->|call argument / call argument transfer / 0..64 to 0..64 / c146455 / boundary O585820| O773111
  O948030 -.->|call argument / call argument transfer / 0..64 to 0..64 / c148030 / boundary O592120| O773111
  O949605 -.->|call argument / call argument transfer / 0..64 to 0..64 / c149605 / boundary O598420| O773111
  O951179 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c151179 / boundary O604716| O773111
  O952754 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c152754 / boundary O611016| O773111
  O954329 -.->|call argument / call argument transfer / 0..64 to 0..64 / c154329 / boundary O617316| O773111
  O955904 -.->|call argument / call argument transfer / 0..64 to 0..64 / c155904 / boundary O623616| O773111
  O957479 -.->|call argument / call argument transfer / 0..64 to 0..64 / c157479 / boundary O629916| O773111
  O959053 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c159053 / boundary O636212| O773111
  O960628 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c160628 / boundary O642512| O773111
  O962203 -.->|call argument / call argument transfer / 0..64 to 0..64 / c162203 / boundary O648812| O773111
  O963778 -.->|call argument / call argument transfer / 0..64 to 0..64 / c163778 / boundary O655112| O773111
  O965353 -.->|call argument / call argument transfer / 0..64 to 0..64 / c165353 / boundary O661412| O773111
  O966927 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c166927 / boundary O667708| O773111
  O968502 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c168502 / boundary O674008| O773111
  O970077 -.->|call argument / call argument transfer / 0..64 to 0..64 / c170077 / boundary O680308| O773111
  O971652 -.->|call argument / call argument transfer / 0..64 to 0..64 / c171652 / boundary O686608| O773111
  O973226 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c173226 / boundary O692904| O773111
  O974801 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c174801 / boundary O699204| O773111
  O976376 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c176376 / boundary O705504| O773111
  O977951 -.->|call argument / call argument transfer / 0..64 to 0..64 / c177951 / boundary O711804| O773111
  O979526 -.->|call argument / call argument transfer / 0..64 to 0..64 / c179526 / boundary O718104| O773111
  O981100 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c181100 / boundary O724400| O773111
  O982675 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c182675 / boundary O730700| O773111
  O984250 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c184250 / boundary O737000| O773111
  O985825 -.->|call argument / call argument transfer / 0..64 to 0..64 / c185825 / boundary O743300| O773111
  O987400 -.->|call argument / call argument transfer / 0..64 to 0..64 / c187400 / boundary O749600| O773111
  O988974 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c188974 / boundary O755896| O773111
  O990549 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c190549 / boundary O762196| O773111
  O992124 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c192124 / boundary O768496| O773111
  O993699 -.->|call argument / call argument transfer / 0..64 to 0..64 / c193699 / boundary O774800| O773111
  O995274 -.->|call argument / call argument transfer / 0..64 to 0..64 / c195274 / boundary O781100| O773111
  O996848 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c196848 / boundary O787396| O773111
  O998423 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c198423 / boundary O793696| O773111
  O999998 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c199998 / boundary O799996| O773111
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | exact identity | O773111 | [0,64) | O773110 | [0,64) | - | `true` | must | 773108 |
| call argument | call argument transfer | O801574 | [0,64) | O773111 | [0,64) | 1574 | `true` | may | 6296 |
| call argument | call argument transfer | O803149 | [0,64) | O773111 | [0,64) | 3149 | `true` | may | 12596 |
| exact bits | call argument transfer | O804723 | [0,64) | O773111 | [0,64) | 4723 | `true` | may | 18892 |
| exact bits | call argument transfer | O806298 | [0,64) | O773111 | [0,64) | 6298 | `true` | may | 25192 |
| call argument | call argument transfer | O807873 | [0,64) | O773111 | [0,64) | 7873 | `true` | may | 31492 |
| call argument | call argument transfer | O809448 | [0,64) | O773111 | [0,64) | 9448 | `true` | may | 37792 |
| call argument | call argument transfer | O811023 | [0,64) | O773111 | [0,64) | 11023 | `true` | may | 44092 |
| exact bits | call argument transfer | O812597 | [0,64) | O773111 | [0,64) | 12597 | `true` | may | 50388 |
| exact bits | call argument transfer | O814172 | [0,64) | O773111 | [0,64) | 14172 | `true` | may | 56688 |
| call argument | call argument transfer | O815747 | [0,64) | O773111 | [0,64) | 15747 | `true` | may | 62988 |
| call argument | call argument transfer | O817322 | [0,64) | O773111 | [0,64) | 17322 | `true` | may | 69288 |
| call argument | call argument transfer | O818897 | [0,64) | O773111 | [0,64) | 18897 | `true` | may | 75588 |
| exact bits | call argument transfer | O820471 | [0,64) | O773111 | [0,64) | 20471 | `true` | may | 81884 |
| exact bits | call argument transfer | O822046 | [0,64) | O773111 | [0,64) | 22046 | `true` | may | 88184 |
| call argument | call argument transfer | O823621 | [0,64) | O773111 | [0,64) | 23621 | `true` | may | 94484 |
| call argument | call argument transfer | O825196 | [0,64) | O773111 | [0,64) | 25196 | `true` | may | 100784 |
| call argument | call argument transfer | O826771 | [0,64) | O773111 | [0,64) | 26771 | `true` | may | 107084 |
| exact bits | call argument transfer | O828345 | [0,64) | O773111 | [0,64) | 28345 | `true` | may | 113380 |
| exact bits | call argument transfer | O829920 | [0,64) | O773111 | [0,64) | 29920 | `true` | may | 119680 |
| call argument | call argument transfer | O831495 | [0,64) | O773111 | [0,64) | 31495 | `true` | may | 125980 |
| call argument | call argument transfer | O833070 | [0,64) | O773111 | [0,64) | 33070 | `true` | may | 132280 |
| exact bits | call argument transfer | O834644 | [0,64) | O773111 | [0,64) | 34644 | `true` | may | 138576 |
| exact bits | call argument transfer | O836219 | [0,64) | O773111 | [0,64) | 36219 | `true` | may | 144876 |
| exact bits | call argument transfer | O837794 | [0,64) | O773111 | [0,64) | 37794 | `true` | may | 151176 |
| call argument | call argument transfer | O839369 | [0,64) | O773111 | [0,64) | 39369 | `true` | may | 157476 |
| call argument | call argument transfer | O840944 | [0,64) | O773111 | [0,64) | 40944 | `true` | may | 163776 |
| exact bits | call argument transfer | O842518 | [0,64) | O773111 | [0,64) | 42518 | `true` | may | 170072 |
| exact bits | call argument transfer | O844093 | [0,64) | O773111 | [0,64) | 44093 | `true` | may | 176372 |
| exact bits | call argument transfer | O845668 | [0,64) | O773111 | [0,64) | 45668 | `true` | may | 182672 |
| call argument | call argument transfer | O847243 | [0,64) | O773111 | [0,64) | 47243 | `true` | may | 188972 |
| call argument | call argument transfer | O848818 | [0,64) | O773111 | [0,64) | 48818 | `true` | may | 195272 |
| exact bits | call argument transfer | O850392 | [0,64) | O773111 | [0,64) | 50392 | `true` | may | 201568 |
| exact bits | call argument transfer | O851967 | [0,64) | O773111 | [0,64) | 51967 | `true` | may | 207868 |
| exact bits | call argument transfer | O853542 | [0,64) | O773111 | [0,64) | 53542 | `true` | may | 214168 |
| call argument | call argument transfer | O855117 | [0,64) | O773111 | [0,64) | 55117 | `true` | may | 220468 |
| call argument | call argument transfer | O856692 | [0,64) | O773111 | [0,64) | 56692 | `true` | may | 226768 |
| exact bits | call argument transfer | O858266 | [0,64) | O773111 | [0,64) | 58266 | `true` | may | 233064 |
| exact bits | call argument transfer | O859841 | [0,64) | O773111 | [0,64) | 59841 | `true` | may | 239364 |
| exact bits | call argument transfer | O861416 | [0,64) | O773111 | [0,64) | 61416 | `true` | may | 245664 |
| call argument | call argument transfer | O862991 | [0,64) | O773111 | [0,64) | 62991 | `true` | may | 251964 |
| call argument | call argument transfer | O864566 | [0,64) | O773111 | [0,64) | 64566 | `true` | may | 258264 |
| exact bits | call argument transfer | O866140 | [0,64) | O773111 | [0,64) | 66140 | `true` | may | 264560 |
| exact bits | call argument transfer | O867715 | [0,64) | O773111 | [0,64) | 67715 | `true` | may | 270860 |
| call argument | call argument transfer | O869290 | [0,64) | O773111 | [0,64) | 69290 | `true` | may | 277160 |
| call argument | call argument transfer | O870865 | [0,64) | O773111 | [0,64) | 70865 | `true` | may | 283460 |
| call argument | call argument transfer | O872440 | [0,64) | O773111 | [0,64) | 72440 | `true` | may | 289760 |
| exact bits | call argument transfer | O874014 | [0,64) | O773111 | [0,64) | 74014 | `true` | may | 296056 |
| exact bits | call argument transfer | O875589 | [0,64) | O773111 | [0,64) | 75589 | `true` | may | 302356 |
| call argument | call argument transfer | O877164 | [0,64) | O773111 | [0,64) | 77164 | `true` | may | 308656 |
| call argument | call argument transfer | O878739 | [0,64) | O773111 | [0,64) | 78739 | `true` | may | 314956 |
| call argument | call argument transfer | O880314 | [0,64) | O773111 | [0,64) | 80314 | `true` | may | 321256 |
| exact bits | call argument transfer | O881888 | [0,64) | O773111 | [0,64) | 81888 | `true` | may | 327552 |
| exact bits | call argument transfer | O883463 | [0,64) | O773111 | [0,64) | 83463 | `true` | may | 333852 |
| call argument | call argument transfer | O885038 | [0,64) | O773111 | [0,64) | 85038 | `true` | may | 340152 |
| call argument | call argument transfer | O886613 | [0,64) | O773111 | [0,64) | 86613 | `true` | may | 346452 |
| call argument | call argument transfer | O888188 | [0,64) | O773111 | [0,64) | 88188 | `true` | may | 352752 |
| exact bits | call argument transfer | O889762 | [0,64) | O773111 | [0,64) | 89762 | `true` | may | 359048 |
| exact bits | call argument transfer | O891337 | [0,64) | O773111 | [0,64) | 91337 | `true` | may | 365348 |
| call argument | call argument transfer | O892912 | [0,64) | O773111 | [0,64) | 92912 | `true` | may | 371648 |
| call argument | call argument transfer | O894487 | [0,64) | O773111 | [0,64) | 94487 | `true` | may | 377948 |
| call argument | call argument transfer | O896062 | [0,64) | O773111 | [0,64) | 96062 | `true` | may | 384248 |
| exact bits | call argument transfer | O897636 | [0,64) | O773111 | [0,64) | 97636 | `true` | may | 390544 |
| exact bits | call argument transfer | O899211 | [0,64) | O773111 | [0,64) | 99211 | `true` | may | 396844 |
| call argument | call argument transfer | O900786 | [0,64) | O773111 | [0,64) | 100786 | `true` | may | 403144 |
| call argument | call argument transfer | O902361 | [0,64) | O773111 | [0,64) | 102361 | `true` | may | 409444 |
| exact bits | call argument transfer | O903935 | [0,64) | O773111 | [0,64) | 103935 | `true` | may | 415740 |
| exact bits | call argument transfer | O905510 | [0,64) | O773111 | [0,64) | 105510 | `true` | may | 422040 |
| exact bits | call argument transfer | O907085 | [0,64) | O773111 | [0,64) | 107085 | `true` | may | 428340 |
| call argument | call argument transfer | O908660 | [0,64) | O773111 | [0,64) | 108660 | `true` | may | 434640 |
| call argument | call argument transfer | O910235 | [0,64) | O773111 | [0,64) | 110235 | `true` | may | 440940 |
| exact bits | call argument transfer | O911809 | [0,64) | O773111 | [0,64) | 111809 | `true` | may | 447236 |
| exact bits | call argument transfer | O913384 | [0,64) | O773111 | [0,64) | 113384 | `true` | may | 453536 |
| exact bits | call argument transfer | O914959 | [0,64) | O773111 | [0,64) | 114959 | `true` | may | 459836 |
| call argument | call argument transfer | O916534 | [0,64) | O773111 | [0,64) | 116534 | `true` | may | 466136 |
| call argument | call argument transfer | O918109 | [0,64) | O773111 | [0,64) | 118109 | `true` | may | 472436 |
| exact bits | call argument transfer | O919683 | [0,64) | O773111 | [0,64) | 119683 | `true` | may | 478732 |
| exact bits | call argument transfer | O921258 | [0,64) | O773111 | [0,64) | 121258 | `true` | may | 485032 |
| exact bits | call argument transfer | O922833 | [0,64) | O773111 | [0,64) | 122833 | `true` | may | 491332 |
| call argument | call argument transfer | O924408 | [0,64) | O773111 | [0,64) | 124408 | `true` | may | 497632 |
| call argument | call argument transfer | O925983 | [0,64) | O773111 | [0,64) | 125983 | `true` | may | 503932 |
| exact bits | call argument transfer | O927557 | [0,64) | O773111 | [0,64) | 127557 | `true` | may | 510228 |
| exact bits | call argument transfer | O929132 | [0,64) | O773111 | [0,64) | 129132 | `true` | may | 516528 |
| exact bits | call argument transfer | O930707 | [0,64) | O773111 | [0,64) | 130707 | `true` | may | 522828 |
| call argument | call argument transfer | O932282 | [0,64) | O773111 | [0,64) | 132282 | `true` | may | 529128 |
| call argument | call argument transfer | O933857 | [0,64) | O773111 | [0,64) | 133857 | `true` | may | 535428 |
| exact bits | call argument transfer | O935431 | [0,64) | O773111 | [0,64) | 135431 | `true` | may | 541724 |
| exact bits | call argument transfer | O937006 | [0,64) | O773111 | [0,64) | 137006 | `true` | may | 548024 |
| call argument | call argument transfer | O938581 | [0,64) | O773111 | [0,64) | 138581 | `true` | may | 554324 |
| call argument | call argument transfer | O940156 | [0,64) | O773111 | [0,64) | 140156 | `true` | may | 560624 |
| call argument | call argument transfer | O941731 | [0,64) | O773111 | [0,64) | 141731 | `true` | may | 566924 |
| exact bits | call argument transfer | O943305 | [0,64) | O773111 | [0,64) | 143305 | `true` | may | 573220 |
| exact bits | call argument transfer | O944880 | [0,64) | O773111 | [0,64) | 144880 | `true` | may | 579520 |
| call argument | call argument transfer | O946455 | [0,64) | O773111 | [0,64) | 146455 | `true` | may | 585820 |
| call argument | call argument transfer | O948030 | [0,64) | O773111 | [0,64) | 148030 | `true` | may | 592120 |
| call argument | call argument transfer | O949605 | [0,64) | O773111 | [0,64) | 149605 | `true` | may | 598420 |
| exact bits | call argument transfer | O951179 | [0,64) | O773111 | [0,64) | 151179 | `true` | may | 604716 |
| exact bits | call argument transfer | O952754 | [0,64) | O773111 | [0,64) | 152754 | `true` | may | 611016 |
| call argument | call argument transfer | O954329 | [0,64) | O773111 | [0,64) | 154329 | `true` | may | 617316 |
| call argument | call argument transfer | O955904 | [0,64) | O773111 | [0,64) | 155904 | `true` | may | 623616 |
| call argument | call argument transfer | O957479 | [0,64) | O773111 | [0,64) | 157479 | `true` | may | 629916 |
| exact bits | call argument transfer | O959053 | [0,64) | O773111 | [0,64) | 159053 | `true` | may | 636212 |
| exact bits | call argument transfer | O960628 | [0,64) | O773111 | [0,64) | 160628 | `true` | may | 642512 |
| call argument | call argument transfer | O962203 | [0,64) | O773111 | [0,64) | 162203 | `true` | may | 648812 |
| call argument | call argument transfer | O963778 | [0,64) | O773111 | [0,64) | 163778 | `true` | may | 655112 |
| call argument | call argument transfer | O965353 | [0,64) | O773111 | [0,64) | 165353 | `true` | may | 661412 |
| exact bits | call argument transfer | O966927 | [0,64) | O773111 | [0,64) | 166927 | `true` | may | 667708 |
| exact bits | call argument transfer | O968502 | [0,64) | O773111 | [0,64) | 168502 | `true` | may | 674008 |
| call argument | call argument transfer | O970077 | [0,64) | O773111 | [0,64) | 170077 | `true` | may | 680308 |
| call argument | call argument transfer | O971652 | [0,64) | O773111 | [0,64) | 171652 | `true` | may | 686608 |
| exact bits | call argument transfer | O973226 | [0,64) | O773111 | [0,64) | 173226 | `true` | may | 692904 |
| exact bits | call argument transfer | O974801 | [0,64) | O773111 | [0,64) | 174801 | `true` | may | 699204 |
| exact bits | call argument transfer | O976376 | [0,64) | O773111 | [0,64) | 176376 | `true` | may | 705504 |
| call argument | call argument transfer | O977951 | [0,64) | O773111 | [0,64) | 177951 | `true` | may | 711804 |
| call argument | call argument transfer | O979526 | [0,64) | O773111 | [0,64) | 179526 | `true` | may | 718104 |
| exact bits | call argument transfer | O981100 | [0,64) | O773111 | [0,64) | 181100 | `true` | may | 724400 |
| exact bits | call argument transfer | O982675 | [0,64) | O773111 | [0,64) | 182675 | `true` | may | 730700 |
| exact bits | call argument transfer | O984250 | [0,64) | O773111 | [0,64) | 184250 | `true` | may | 737000 |
| call argument | call argument transfer | O985825 | [0,64) | O773111 | [0,64) | 185825 | `true` | may | 743300 |
| call argument | call argument transfer | O987400 | [0,64) | O773111 | [0,64) | 187400 | `true` | may | 749600 |
| exact bits | call argument transfer | O988974 | [0,64) | O773111 | [0,64) | 188974 | `true` | may | 755896 |
| exact bits | call argument transfer | O990549 | [0,64) | O773111 | [0,64) | 190549 | `true` | may | 762196 |
| exact bits | call argument transfer | O992124 | [0,64) | O773111 | [0,64) | 192124 | `true` | may | 768496 |
| call argument | call argument transfer | O993699 | [0,64) | O773111 | [0,64) | 193699 | `true` | may | 774800 |
| call argument | call argument transfer | O995274 | [0,64) | O773111 | [0,64) | 195274 | `true` | may | 781100 |
| exact bits | call argument transfer | O996848 | [0,64) | O773111 | [0,64) | 196848 | `true` | may | 787396 |
| exact bits | call argument transfer | O998423 | [0,64) | O773111 | [0,64) | 198423 | `true` | may | 793696 |
| exact bits | call argument transfer | O999998 | [0,64) | O773111 | [0,64) | 199998 | `true` | may | 799996 |

## Independent machine oracle

### MUST

- Exactly 200,000 function graphs are scanned in one model generation.
- The 199,999 direct calls each retain a caller-to-handler RCX argument relation.
- Invocation context remains callsite-specific across the shared handler's full fan-in.
- No caller or handler performs a LOAD or STORE, so the fixture emits no field observation.

### MAY

- No candidate projection expected.

### MUST NOT

- The 199,999 call boundaries collapse into one shared invocation context.
- Functions are counted without publishing their Low P-code operations and call records.

## Unresolved frontiers

No unresolved frontiers were returned.
